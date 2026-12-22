#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <deque>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace assist::core {
class BaseLocalTask;
}

namespace assist::core::helper {

/**
 * AdvancedTimer
 * -------------
 * Thread-aware profiler designed around reproducible captures rather than GUI
 * refreshes. The hot-path API remains compatible with the historical
 * stepBegin()/stepEnd()/valSet() interface.
 *
 * Important design points:
 *  - capture boundaries are decided by the profiler, never by the GUI;
 *  - captures only close when no measured timer remains open;
 *  - a capture can measure the whole thread or only one timer subtree;
 *  - a capture can end after a duration or after N calls to a trigger timer;
 *  - statistics (inclusive/self time, min/max/mean/stddev, rates, values) are
 *    computed in the core and exposed as immutable Snapshots;
 *  - the GUI, Python bindings, exporters, tests, ... can consume the exact
 *    same Snapshot API;
 *  - legacy double-buffer access is kept for source compatibility, but new
 *    code should use snapshots.
 */
class AdvancedTimer {
public:
    using Clock = std::chrono::steady_clock;
    using Time_t = Clock::time_point;
    using WallClock = std::chrono::system_clock;

    static inline Time_t getTime() {
        return Clock::now();
    }

    enum RecordType {
        TIMER,
        VALSET
    };

    /** Legacy/raw record. Extra fields are intentionally additive. */
    struct Record {
        Time_t start_time{};
        Time_t end_time{};
        double data = 0.0;
        const char * label = nullptr;
        unsigned level = 0;
        RecordType type = TIMER;
        bool valid = false;

        // New metadata. Existing users can ignore these fields.
        std::string path;
        std::string parent_path;
        double self_ms = 0.0;
    };

    /**
     * Reference returned by stepBegin().
     * buffer_id fixes the historical bug where a swap between begin/end made
     * stepEnd() address the new buffer instead of the buffer owning the begin.
     */
    struct RecordRef {
        unsigned id = std::numeric_limits<unsigned>::max();
        unsigned buffer_id = std::numeric_limits<unsigned>::max();
        std::uint64_t sequence = 0;
        std::thread::id owner{};

        RecordRef() = default;
        explicit RecordRef(unsigned i) : id(i) {}

        bool valid() const {
            return sequence != 0 &&
                   (id != std::numeric_limits<unsigned>::max() || isSuppressed());
        }

        bool isSuppressed() const {
            return id == std::numeric_limits<unsigned>::max() &&
                   sequence == std::numeric_limits<std::uint64_t>::max();
        }

        void invalidate() {
            id = std::numeric_limits<unsigned>::max();
            buffer_id = std::numeric_limits<unsigned>::max();
            sequence = 0;
            owner = std::thread::id{};
        }
    };

    enum class CaptureScope {
        WholeThread,
        TimerSubtree
    };

    enum class WindowMode {
        Duration,
        TriggerCalls
    };

    struct CaptureConfig {
        bool enabled = true;

        // What contributes to statistics.
        CaptureScope scope = CaptureScope::WholeThread;
        std::string scope_timer;

        // What closes one reproducible capture.
        WindowMode window = WindowMode::Duration;
        double duration_ms = 1000.0;
        std::string trigger_timer;
        std::uint64_t trigger_calls = 100;

        // Number of immutable completed captures retained per thread.
        unsigned history_capacity = 120;

        // Raw event retention for Timeline. Statistics are never truncated.
        bool keep_timeline = true;
        std::size_t max_timeline_records = 200000;

        // Optional human-readable description exported with the run.
        std::string run_label;

        // Relative to the captured root: 0 records only that timer, 1 also
        // records its direct children, -1 records every depth. Unlike a
        // display filter, omitted descendants incur no timestamp, raw record,
        // timeline event, or device synchronization at scope end.
        int max_recording_depth = -1;
    };

    struct RunningMoments {
        std::uint64_t count = 0;
        double min = 0.0;
        double max = 0.0;
        double mean = 0.0;
        double m2 = 0.0;

        void add(double x) {
            if (count == 0) {
                min = max = mean = x;
                m2 = 0.0;
                count = 1;
                return;
            }

            min = std::min(min, x);
            max = std::max(max, x);
            ++count;
            const double delta = x - mean;
            mean += delta / static_cast<double>(count);
            const double delta2 = x - mean;
            m2 += delta * delta2;
        }

        double variance() const {
            return count > 1 ? m2 / static_cast<double>(count - 1) : 0.0;
        }

        double stddev() const {
            return std::sqrt(std::max(0.0, variance()));
        }
    };

    struct TimerStats {
        std::string label;
        std::string path;
        std::string parent_path; // parent inside the captured hierarchy
        unsigned level = 0;      // relative level inside the capture

        std::uint64_t calls = 0;

        double total_ms = 0.0;      // inclusive
        double self_total_ms = 0.0; // inclusive - measured children

        double mean_ms = 0.0;
        double min_ms = 0.0;
        double max_ms = 0.0;
        double stddev_ms = 0.0;

        double self_mean_ms = 0.0;
        double self_min_ms = 0.0;
        double self_max_ms = 0.0;
        double self_stddev_ms = 0.0;

        double calls_per_second = 0.0;
        double percent_parent = 0.0;
        double percent_scope = 0.0;
    };

    struct ValueStats {
        std::string label;
        std::string path;
        std::string parent_timer_path;
        unsigned level = 0;

        std::uint64_t samples = 0;
        double last = 0.0;
        double mean = 0.0;
        double min = 0.0;
        double max = 0.0;
        double stddev = 0.0;
        double samples_per_second = 0.0;
    };

    struct TimelineRecord {
        // The canonical chronological event list: timers and instantaneous samples.
        // Existing aggregate statistics are derived compatibility views.
        enum class Kind { Timer = 0, Value = 1 };
        Kind kind = Kind::Timer;
        double value = 0.0;

        // One concrete event inside a completed capture.
        // event_id/parent_event_id describe the instance hierarchy, whereas
        // path/parent_path describe the aggregate timer hierarchy.
        std::uint64_t event_id = 0;
        std::uint64_t parent_event_id = 0;
        std::string label;
        std::string path;
        std::string parent_path;
        unsigned level = 0;
        double start_ms = 0.0;
        double end_ms = 0.0;
        double self_ms = 0.0;
        // Identity only: viewers must resolve this against live tasks before use.
        const BaseLocalTask* task = nullptr;
    };

    struct CaptureInfo {
        std::uint64_t index = 0;
        std::string thread_name;
        std::thread::id thread_id{};
        CaptureConfig config;

        WallClock::time_point created_at{};
        // Wall-clock anchor for ordering events from different live threads.
        WallClock::time_point started_at{};

        // Time from the first capture boundary to the final one. With a
        // TimerSubtree scope this can contain gaps between measured calls.
        double wall_ms = 0.0;

        // Sum of non-overlapping captured root timers. This is the scientifically
        // meaningful "measured work" for the chosen scope.
        double scope_ms = 0.0;
        double outside_scope_ms = 0.0;
        double coverage_percent = 0.0;

        std::uint64_t trigger_calls = 0;
        double trigger_hz = 0.0;

        bool timeline_truncated = false;
    };

    struct Snapshot {
        CaptureInfo capture;
        std::vector<TimerStats> timers;
        std::vector<ValueStats> values;
        std::vector<TimelineRecord> timeline;
    };

    using SnapshotPtr = std::shared_ptr<const Snapshot>;

    struct ThreadStatus {
        bool recording_enabled = true;
        bool capture_started = false;
        bool waiting_for_boundary = true;
        std::uint64_t trigger_calls = 0;
        double elapsed_ms = 0.0;
        std::uint64_t completed_captures = 0;
    };

    struct ThreadInfo {
        std::thread::id id{};
        std::string name;
        CaptureConfig config;
        ThreadStatus status;
        bool has_snapshot = false;
    };

private:
    struct TimerAccumulator {
        std::string label;
        std::string path;
        std::string parent_path;
        unsigned level = 0;
        double total_ms = 0.0;
        double self_total_ms = 0.0;
        RunningMoments inclusive;
        RunningMoments self;
    };

    struct ValueAccumulator {
        std::string label;
        std::string path;
        std::string parent_timer_path;
        unsigned level = 0;
        double last = 0.0;
        RunningMoments values;
    };

    struct ActiveFrame {
        std::uint64_t sequence = 0;
        RecordRef legacy_ref;
        const char * label_ptr = nullptr;
        const BaseLocalTask* task = nullptr;
        std::string label;
        std::string full_path;
        Time_t start{};
        double captured_child_ms = 0.0;
        bool included = false;
        bool capture_root = false;
        bool trigger_match = false;
        unsigned capture_level = 0;
        std::string capture_parent_path;
    };

public:
    class TimerRecord {
        friend class AdvancedTimer;

    public:
        TimerRecord() {
            m_activated.store(true, std::memory_order_relaxed);
            m_idwork = 0;
            m_start_period[0] = getTime();
            m_start_period[1] = m_start_period[0];
            m_level[0] = 0;
            m_level[1] = 0;

            std::stringstream ss;
            ss << std::this_thread::get_id();
            m_name = ss.str();
            m_compress = []() {};

            storeConfig(std::make_shared<const CaptureConfig>());
        }

        TimerRecord(const TimerRecord &) = delete;
        TimerRecord & operator=(const TimerRecord &) = delete;

        /**
         * Legacy double-buffer rotation. If a timed scope is open, the rotation
         * is deferred until the stack becomes empty. New GUI code should never
         * need this function.
         */
        inline void swap() const {
            if (!m_stack.empty()) {
                m_pending_legacy_swap = true;
                return;
            }
            performLegacySwap();
        }

        inline bool isActivated() const {
            return m_activated.load(std::memory_order_relaxed);
        }

        inline void activate() const {
            m_activated.store(true, std::memory_order_relaxed);
        }

        inline void desactivate() const {
            m_activated.store(false, std::memory_order_relaxed);
        }

        inline unsigned getIdWork() const { return m_idwork; }
        inline unsigned getNotIdWork() const { return m_idwork ? 0u : 1u; }

        inline const std::vector<Record> & getRecords(unsigned id) const {
            return m_records[id < 2 ? id : 0];
        }

        inline std::vector<Record> & getRecords(unsigned id) {
            return m_records[id < 2 ? id : 0];
        }

        inline const Time_t & getStartPeriod(unsigned id) const {
            return m_start_period[id < 2 ? id : 0];
        }

        // Legacy API. Prefer AdvancedTimer::getThreadInfos() for cross-thread UI.
        const std::string & getName() const { return m_name; }

        void setName(const char * n) const {
            std::lock_guard<std::mutex> lock(m_publish_mutex);
            m_name = n ? n : "";
        }

        inline void compress() { m_compress(); }

        inline void setCompressCallback(std::function<void()> f) {
            m_compress = f ? std::move(f) : std::function<void()>([]() {});
        }

        CaptureConfig getConfig() const {
            const auto cfg = loadConfig();
            return cfg ? *cfg : CaptureConfig{};
        }

        void configure(const CaptureConfig & config, bool restart_capture = true) {
            storeConfig(std::make_shared<const CaptureConfig>(sanitizeConfig(config)));
            if (restart_capture)
                m_reset_requested.store(true, std::memory_order_release);
        }

        void requestCaptureRestart() {
            m_reset_requested.store(true, std::memory_order_release);
        }

        ThreadStatus getStatus() const {
            ThreadStatus status;
            status.recording_enabled = isActivated();
            status.capture_started = m_status_capture_started.load(std::memory_order_relaxed);
            status.waiting_for_boundary = !status.capture_started;
            status.trigger_calls = m_status_trigger_calls.load(std::memory_order_relaxed);
            status.elapsed_ms = m_status_elapsed_ms.load(std::memory_order_relaxed);
            status.completed_captures = m_status_completed.load(std::memory_order_relaxed);
            return status;
        }

        SnapshotPtr latestSnapshot() const {
            std::lock_guard<std::mutex> lock(m_publish_mutex);
            return m_latest_snapshot;
        }

        std::vector<SnapshotPtr> history() const {
            std::lock_guard<std::mutex> lock(m_publish_mutex);
            return std::vector<SnapshotPtr>(m_history.begin(), m_history.end());
        }

        void clearHistory() {
            std::lock_guard<std::mutex> lock(m_publish_mutex);
            m_history.clear();
            m_latest_snapshot.reset();
        }

        /** 0: off, 1: at most once per interval, 2: every completed capture. */
        void setStepPrintLevel(unsigned level, double interval_seconds) {
            if (!std::isfinite(interval_seconds) || interval_seconds <= 0.0)
                interval_seconds = 1.0;
            m_step_print_interval_ms.store(interval_seconds * 1000.0,
                                           std::memory_order_relaxed);
            m_step_print_level.store(std::min(level, 2u), std::memory_order_release);
            m_step_print_generation.fetch_add(1, std::memory_order_release);
        }

        unsigned getStepPrintLevel() const {
            return m_step_print_level.load(std::memory_order_acquire);
        }

    private:
        using ConfigPtr = std::shared_ptr<const CaptureConfig>;

        ConfigPtr loadConfig() const {
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
            return m_config.load(std::memory_order_acquire);
#else
            return std::atomic_load_explicit(&m_config, std::memory_order_acquire);
#endif
        }

        void storeConfig(ConfigPtr config) {
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
            m_config.store(std::move(config), std::memory_order_release);
#else
            std::atomic_store_explicit(&m_config, std::move(config), std::memory_order_release);
#endif
        }

        static CaptureConfig sanitizeConfig(CaptureConfig config) {
            if (!std::isfinite(config.duration_ms) || config.duration_ms <= 0.0)
                config.duration_ms = 1.0;
            if (config.trigger_calls == 0)
                config.trigger_calls = 1;
            if (config.history_capacity == 0)
                config.history_capacity = 1;
            if (config.max_timeline_records == 0)
                config.max_timeline_records = 1;
            if (config.max_recording_depth < -1)
                config.max_recording_depth = -1;
            return config;
        }

        bool shouldSuppressBegin() const {
            if (m_suppressed_depth != 0)
                return true;
            if (!m_capture_started || m_active_config.max_recording_depth < 0)
                return false;

            // A path-selected trigger can be nested below the recording limit.
            // Its full path is unavailable once an ancestor is omitted, so
            // retain the normal recorder for this uncommon configuration.
            if (m_active_config.window == WindowMode::TriggerCalls &&
                m_active_config.trigger_timer.find('/') != std::string::npos &&
                m_active_config.trigger_timer != m_active_config.scope_timer)
                return false;

            const auto limit = static_cast<unsigned>(m_active_config.max_recording_depth);
            if (m_active_config.scope == CaptureScope::WholeThread)
                return m_stack.size() > limit;
            return !m_stack.empty() && m_stack.back().included &&
                   m_stack.back().capture_level >= limit;
        }

        RecordRef beginSuppressed(const char * name) {
            ++m_suppressed_depth;
            RecordRef ref;
            ref.owner = std::this_thread::get_id();
            ref.sequence = std::numeric_limits<std::uint64_t>::max();
            // buffer_id is otherwise unused on an omitted scope. Still count
            // a named trigger so limiting depth cannot stall a call window.
            if (m_active_config.window == WindowMode::TriggerCalls &&
                !m_active_config.trigger_timer.empty() && name &&
                m_active_config.trigger_timer == name)
                ref.buffer_id = 0;
            return ref;
        }

        void endSuppressed(RecordRef & ref) {
            if (m_suppressed_depth != 0)
                --m_suppressed_depth;
            if (ref.buffer_id == 0 && m_capture_started) {
                ++m_capture_trigger_calls;
                m_status_trigger_calls.store(m_capture_trigger_calls,
                                             std::memory_order_relaxed);
                if (m_capture_trigger_calls >= m_active_config.trigger_calls)
                    m_finalize_requested = true;
            }
            ref.invalidate();
        }

        void applyPendingReset() {
            if (!m_reset_requested.exchange(false, std::memory_order_acq_rel))
                return;

            resetCaptureState();

            // Any scope already open belongs to the previous configuration.
            // It may still end safely, but it must never leak into the new run.
            for (auto & frame : m_stack) {
                frame.included = false;
                frame.capture_root = false;
                frame.trigger_match = false;
                frame.captured_child_ms = 0.0;
                frame.capture_parent_path.clear();
                frame.capture_level = 0;
            }
        }

        RecordRef beginTime(const char * name, const BaseLocalTask* task = nullptr) {
            applyPendingReset();
            if (shouldSuppressBegin())
                return beginSuppressed(name);
            return beginTimeAt(name, getTime(), task);
        }

        RecordRef beginTimeAt(const char * name, const Time_t & now,
                              const BaseLocalTask* task = nullptr) {
            applyPendingReset();

            if (shouldSuppressBegin())
                return beginSuppressed(name);

            RecordRef ref;
            ref.owner = std::this_thread::get_id();
            ref.sequence = ++m_sequence;
            ref.buffer_id = m_idwork;

            const char * safe_name = name ? name : "<unnamed>";

            // Keep the historical raw record API working.
            ref.id = static_cast<unsigned>(m_records[m_idwork].size());
            m_records[m_idwork].emplace_back();
            Record & legacy = m_records[m_idwork].back();
            legacy.label = safe_name;
            legacy.level = static_cast<unsigned>(m_stack.size());
            legacy.type = TIMER;
            legacy.valid = false;
            legacy.start_time = now;
            legacy.end_time = now;
            legacy.path = makeFullPath(safe_name);
            legacy.parent_path = m_stack.empty() ? std::string() : m_stack.back().full_path;
            m_level[m_idwork] = static_cast<int>(m_stack.size() + 1);

            ActiveFrame frame;
            frame.sequence = ref.sequence;
            frame.legacy_ref = ref;
            frame.label_ptr = safe_name;
            frame.task = task;
            frame.label = safe_name;
            frame.full_path = legacy.path;
            frame.start = now;

            const auto cfg_ptr = loadConfig();
            const CaptureConfig cfg = cfg_ptr ? *cfg_ptr : CaptureConfig{};

            const bool scope_match = matchesSelector(cfg.scope_timer, frame.label, frame.full_path);
            const bool trigger_match = matchesTrigger(cfg, frame.label, frame.full_path, m_stack.empty());
            frame.trigger_match = trigger_match;

            if (cfg.enabled && isActivated()) {
                maybeStartCapture(cfg, frame, scope_match, trigger_match, now);

                if (m_capture_started) {
                    const bool parent_included = !m_stack.empty() && m_stack.back().included;

                    if (m_active_config.scope == CaptureScope::WholeThread) {
                        frame.included = true;
                    }
                    else {
                        frame.included = parent_included ||
                                         matchesSelector(m_active_config.scope_timer,
                                                         frame.label,
                                                         frame.full_path);
                    }

                    if (frame.included) {
                        frame.capture_root = !parent_included;
                        frame.capture_level = parent_included
                                                  ? m_stack.back().capture_level + 1u
                                                  : 0u;
                        frame.capture_parent_path = parent_included
                                                        ? m_stack.back().full_path
                                                        : std::string();
                    }
                }
            }

            m_stack.push_back(std::move(frame));
            updateLiveStatus(now);
            return ref;
        }

        void endTime(RecordRef & ref) {
            if (ref.isSuppressed()) {
                endSuppressed(ref);
                return;
            }
            endTimeAt(ref, getTime());
        }

        void endTimeAt(RecordRef & ref, const Time_t & now) {
            if (ref.isSuppressed()) {
                endSuppressed(ref);
                return;
            }
            if (!ref.valid())
                return;

            applyPendingReset();

            if (ref.buffer_id < 2 && ref.id < m_records[ref.buffer_id].size()) {
                Record & legacy = m_records[ref.buffer_id][ref.id];
                if (!legacy.valid) {
                    legacy.valid = true;
                    legacy.end_time = now;
                }
            }

            if (m_stack.empty()) {
                ref.invalidate();
                return;
            }

            // Timers are expected to be LIFO. If a client ends an older timer,
            // close only the matching frame and leave a detectable partial raw
            // trace rather than indexing an unrelated record.
            std::size_t frame_index = m_stack.size();
            for (std::size_t i = m_stack.size(); i > 0; --i) {
                if (m_stack[i - 1].sequence == ref.sequence) {
                    frame_index = i - 1;
                    break;
                }
            }

            if (frame_index == m_stack.size()) {
                ref.invalidate();
                return;
            }

            // Normal instrumentation is strictly nested. In the abnormal case,
            // frames above the requested one are kept open but do not contribute
            // child time to the frame being closed.
            ActiveFrame frame = m_stack[frame_index];
            m_stack.erase(m_stack.begin() + static_cast<std::ptrdiff_t>(frame_index));

            const double inclusive_ms = std::max(0.0, toMilliseconds(now - frame.start));
            const double self_ms = std::max(0.0, inclusive_ms - frame.captured_child_ms);

            if (ref.buffer_id < 2 && ref.id < m_records[ref.buffer_id].size())
                m_records[ref.buffer_id][ref.id].self_ms = self_ms;

            if (frame.included && m_capture_started) {
                accumulateTimer(frame, inclusive_ms, self_ms, now);

                // Parent may have shifted in the abnormal non-LIFO case; only
                // account child time when the actual captured parent is present.
                for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it) {
                    if (it->included && it->full_path == frame.capture_parent_path) {
                        it->captured_child_ms += inclusive_ms;
                        break;
                    }
                }

                if (frame.capture_root)
                    m_capture_scope_ms += inclusive_ms;
            }

            if (m_capture_started && frame.trigger_match) {
                ++m_capture_trigger_calls;
                m_status_trigger_calls.store(m_capture_trigger_calls, std::memory_order_relaxed);

                if (m_active_config.window == WindowMode::TriggerCalls &&
                    m_capture_trigger_calls >= m_active_config.trigger_calls) {
                    m_finalize_requested = true;
                }
            }

            if (m_capture_started &&
                m_active_config.window == WindowMode::Duration &&
                toMilliseconds(now - m_capture_start) >= m_active_config.duration_ms) {
                m_finalize_requested = true;
            }

            if (m_finalize_requested && !hasIncludedFrames())
                finalizeCapture(now);

            if (m_stack.empty()) {
                m_level[ref.buffer_id < 2 ? ref.buffer_id : m_idwork] = 0;
                if (m_pending_legacy_swap)
                    performLegacySwap();
            }

            updateLiveStatus(now);
            ref.invalidate();
        }

        void addValue(const char * name, double value) {
            if (m_suppressed_depth != 0)
                return;
            addValueAt(name, value, getTime());
        }

        void addValueAt(const char * name, double value, const Time_t & now) {
            applyPendingReset();

            if (m_suppressed_depth != 0)
                return;

            if (!m_capture_started || !isActivated())
                return;

            const ActiveFrame * parent = nullptr;
            for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it) {
                if (it->included) {
                    parent = &(*it);
                    break;
                }
            }

            // For a subtree capture, values outside the measured subtree are not
            // part of the capture. Whole-thread captures accept root values.
            if (!parent && m_active_config.scope == CaptureScope::TimerSubtree)
                return;
            if (m_active_config.max_recording_depth >= 0 && parent &&
                parent->capture_level >=
                    static_cast<unsigned>(m_active_config.max_recording_depth))
                return;

            const char * safe_name = name ? name : "<unnamed>";
            const std::string parent_path = parent ? parent->full_path : std::string();
            const std::string path = parent_path.empty()
                                         ? std::string(safe_name)
                                         : parent_path + "/@" + safe_name;

            // valSet and valSetAt are instant events in the same timeline as timers.
            // Replayed SOFA values retain their original (converted) timestamps.
            TimelineRecord event;
            event.event_id = ++m_timeline_event_sequence;
            event.kind = TimelineRecord::Kind::Value;
            event.value = value;
            event.label = safe_name;
            event.path = path;
            event.parent_path = parent_path;
            event.level = parent ? parent->capture_level + 1u : 0u;
            event.start_ms = event.end_ms = toMilliseconds(now - m_capture_start);
            m_timeline.push_back(std::move(event));

            // Keep VALSET visible through the historical raw-record API too.
            Record legacy;
            legacy.label = safe_name;
            legacy.level = static_cast<unsigned>(m_stack.size());
            legacy.type = VALSET;
            legacy.valid = true;
            legacy.start_time = now;
            legacy.end_time = now;
            legacy.data = value;
            legacy.path = path;
            legacy.parent_path = parent_path;
            m_records[m_idwork].push_back(std::move(legacy));
        }

        std::string makeFullPath(const char * name) const {
            if (m_stack.empty())
                return std::string(name ? name : "<unnamed>");
            return m_stack.back().full_path + "/" + (name ? name : "<unnamed>");
        }

        static bool matchesSelector(const std::string & selector,
                                    const std::string & label,
                                    const std::string & path) {
            if (selector.empty())
                return false;
            return selector == label || selector == path;
        }

        static bool matchesTrigger(const CaptureConfig & cfg,
                                   const std::string & label,
                                   const std::string & path,
                                   bool is_top_level) {
            if (cfg.window != WindowMode::TriggerCalls)
                return false;

            std::string selector = cfg.trigger_timer;
            if (selector.empty() && cfg.scope == CaptureScope::TimerSubtree)
                selector = cfg.scope_timer;

            // Empty selector in whole-thread mode means "count top-level calls".
            if (selector.empty())
                return is_top_level;

            return matchesSelector(selector, label, path);
        }

        void maybeStartCapture(const CaptureConfig & cfg,
                               const ActiveFrame & /*frame*/,
                               bool scope_match,
                               bool trigger_match,
                               const Time_t & now) {
            if (m_capture_started)
                return;

            bool start = false;

            if (cfg.window == WindowMode::TriggerCalls) {
                start = trigger_match;
            }
            else if (cfg.scope == CaptureScope::TimerSubtree) {
                start = scope_match;
            }
            else {
                // Whole-thread duration captures always start on a clean
                // top-level boundary, never half-way through an existing call.
                start = m_stack.empty();
            }

            if (start)
                startCapture(cfg, now);
        }

        void startCapture(const CaptureConfig & config, const Time_t & start) {
            m_active_config = sanitizeConfig(config);
            m_capture_started = true;
            m_finalize_requested = false;
            m_capture_start = start;
            m_capture_wall_start = WallClock::now();
            m_capture_last_event = start;
            m_capture_trigger_calls = 0;
            m_capture_scope_ms = 0.0;
            m_timer_accumulators.clear();
            m_value_accumulators.clear();
            m_timeline.clear();
            m_timeline_event_sequence = 0;

            m_status_capture_started.store(true, std::memory_order_relaxed);
            m_status_trigger_calls.store(0, std::memory_order_relaxed);
            m_status_elapsed_ms.store(0.0, std::memory_order_relaxed);
        }

        void resetCaptureState() {
            m_capture_started = false;
            m_finalize_requested = false;
            m_capture_trigger_calls = 0;
            m_capture_scope_ms = 0.0;
            m_timer_accumulators.clear();
            m_value_accumulators.clear();
            m_timeline.clear();
            m_timeline_event_sequence = 0;

            m_status_capture_started.store(false, std::memory_order_relaxed);
            m_status_trigger_calls.store(0, std::memory_order_relaxed);
            m_status_elapsed_ms.store(0.0, std::memory_order_relaxed);
        }

        bool hasIncludedFrames() const {
            for (const auto & frame : m_stack) {
                if (frame.included)
                    return true;
            }
            return false;
        }

        void accumulateTimer(const ActiveFrame & frame,
                             double inclusive_ms,
                             double self_ms,
                             const Time_t & end) {
            TimerAccumulator & acc = m_timer_accumulators[frame.full_path];
            if (acc.inclusive.count == 0) {
                acc.label = frame.label;
                acc.path = frame.full_path;
                acc.parent_path = frame.capture_parent_path;
                acc.level = frame.capture_level;
            }

            acc.total_ms += inclusive_ms;
            acc.self_total_ms += self_ms;
            acc.inclusive.add(inclusive_ms);
            acc.self.add(self_ms);
            m_capture_last_event = end;

            // Keep one concrete invocation for hierarchy reconciliation.  This
            // is intentionally independent from GUI timeline retention: external
            // profilers such as SOFA can report parent timers after native ASSIST
            // child timers have already completed, so aggregate parentage cannot
            // be made scientifically correct from the live stack alone.
            TimelineRecord event;
            event.event_id = ++m_timeline_event_sequence;
            event.label = frame.label;
            event.path = frame.full_path;
            event.parent_path = frame.capture_parent_path;
            event.level = frame.capture_level;
            event.start_ms = toMilliseconds(frame.start - m_capture_start);
            event.end_ms = toMilliseconds(end - m_capture_start);
            event.self_ms = self_ms;
            event.task = frame.task;
            m_timeline.push_back(std::move(event));
        }

        static bool intervalContains(const TimelineRecord & parent,
                                     const TimelineRecord & child,
                                     unsigned parent_original_level,
                                     unsigned child_original_level) {
            constexpr double eps = 1e-6;
            if (parent.start_ms > child.start_ms + eps ||
                parent.end_ms + eps < child.end_ms)
                return false;

            const bool same_interval =
                std::abs(parent.start_ms - child.start_ms) <= eps &&
                std::abs(parent.end_ms - child.end_ms) <= eps;

            // Equal intervals are common for wrapper timers. Preserve the live
            // nesting order in that ambiguous case instead of arbitrarily making
            // one sibling the parent of another.
            if (same_interval && parent_original_level >= child_original_level)
                return false;
            return true;
        }

        static double unionDuration(std::vector<std::pair<double, double>> intervals) {
            if (intervals.empty())
                return 0.0;
            std::sort(intervals.begin(), intervals.end(),
                      [](const auto & a, const auto & b) {
                          if (a.first != b.first) return a.first < b.first;
                          return a.second < b.second;
                      });
            double total = 0.0;
            double begin = intervals.front().first;
            double end = intervals.front().second;
            for (std::size_t i = 1; i < intervals.size(); ++i) {
                if (intervals[i].first <= end) {
                    end = std::max(end, intervals[i].second);
                }
                else {
                    total += std::max(0.0, end - begin);
                    begin = intervals[i].first;
                    end = intervals[i].second;
                }
            }
            total += std::max(0.0, end - begin);
            return total;
        }

        /**
         * Rebuild the concrete call hierarchy from timestamps before publishing
         * a capture.  This is essential for adapters that replay an external
         * profiler after the measured operation (SOFA): a native ASSIST timer can
         * have executed inside a SOFA timer that is only reported afterwards.
         * Timestamp containment restores that logical parent/child relationship.
         */
        void reconcileTimelineHierarchy() {
            if (m_timeline.empty())
                return;

            const std::size_t n = m_timeline.size();
            std::vector<unsigned> original_level(n);
            std::vector<std::size_t> order(n);
            for (std::size_t i = 0; i < n; ++i) {
                original_level[i] = m_timeline[i].level;
                order[i] = i;
                if (m_timeline[i].end_ms < m_timeline[i].start_ms)
                    std::swap(m_timeline[i].start_ms, m_timeline[i].end_ms);
            }

            std::stable_sort(order.begin(), order.end(), [&](std::size_t ia, std::size_t ib) {
                const auto & a = m_timeline[ia];
                const auto & b = m_timeline[ib];
                if (a.start_ms != b.start_ms) return a.start_ms < b.start_ms;
                if (a.end_ms != b.end_ms) return a.end_ms > b.end_ms; // outer first
                if (original_level[ia] != original_level[ib])
                    return original_level[ia] < original_level[ib];
                return a.event_id < b.event_id;
            });

            std::vector<std::size_t> stack;
            stack.reserve(64);
            for (const std::size_t idx : order) {
                while (!stack.empty() &&
                       !intervalContains(m_timeline[stack.back()], m_timeline[idx],
                                         original_level[stack.back()], original_level[idx])) {
                    stack.pop_back();
                }

                auto & event = m_timeline[idx];
                if (stack.empty()) {
                    event.parent_event_id = 0;
                    event.parent_path.clear();
                    event.level = 0;
                    event.path = event.label;
                }
                else {
                    const auto & parent = m_timeline[stack.back()];
                    event.parent_event_id = parent.event_id;
                    event.parent_path = parent.path;
                    event.level = parent.level + 1u;
                    event.path = parent.path + "/" + event.label;
                }
                // A value cannot be the parent of a timer or another sample.
                if (event.kind == TimelineRecord::Kind::Timer)
                    stack.push_back(idx);
            }

            // Recompute self time from the union of direct-child intervals. This
            // avoids negative self time even if two instrumentation sources partly
            // overlap or report the same operation at different abstraction levels.
            std::unordered_map<std::uint64_t, std::vector<std::pair<double, double>>> child_intervals;
            child_intervals.reserve(n);
            for (const auto & event : m_timeline) {
                if (event.parent_event_id != 0)
                    child_intervals[event.parent_event_id].push_back({event.start_ms, event.end_ms});
            }
            for (auto & event : m_timeline) {
                const double duration = std::max(0.0, event.end_ms - event.start_ms);
                double child_union = 0.0;
                auto found = child_intervals.find(event.event_id);
                if (found != child_intervals.end()) {
                    std::vector<std::pair<double, double>> clipped;
                    clipped.reserve(found->second.size());
                    for (const auto & iv : found->second) {
                        clipped.push_back({std::max(event.start_ms, iv.first),
                                           std::min(event.end_ms, iv.second)});
                    }
                    child_union = unionDuration(std::move(clipped));
                }
                event.self_ms = std::max(0.0, duration - child_union);
            }

            // Rebuild aggregate timer statistics from the reconciled concrete
            // events, so Timers/Distribution/History and the timeline all use the
            // same hierarchy.
            m_timer_accumulators.clear();
            for (const auto & event : m_timeline) {
                if (event.kind != TimelineRecord::Kind::Timer)
                    continue;
                const double duration = std::max(0.0, event.end_ms - event.start_ms);
                TimerAccumulator & acc = m_timer_accumulators[event.path];
                if (acc.inclusive.count == 0) {
                    acc.label = event.label;
                    acc.path = event.path;
                    acc.parent_path = event.parent_path;
                    acc.level = event.level;
                }
                acc.total_ms += duration;
                acc.self_total_ms += event.self_ms;
                acc.inclusive.add(duration);
                acc.self.add(event.self_ms);
            }

            // Derived value statistics use the canonical event list. SOFA's
            // delayed replay may insert samples older than native values.
            m_value_accumulators.clear();
            std::vector<const TimelineRecord *> samples;
            samples.reserve(m_timeline.size());
            for (const auto & event : m_timeline)
                if (event.kind == TimelineRecord::Kind::Value)
                    samples.push_back(&event);
            std::stable_sort(samples.begin(), samples.end(),
                             [](const TimelineRecord * a, const TimelineRecord * b) {
                                 if (a->start_ms != b->start_ms)
                                     return a->start_ms < b->start_ms;
                                 return a->event_id < b->event_id;
                             });
            for (const TimelineRecord * sample : samples) {
                ValueAccumulator & acc = m_value_accumulators[sample->path];
                if (acc.values.count == 0) {
                    acc.label = sample->label;
                    acc.path = sample->path;
                    acc.parent_timer_path = sample->parent_path;
                    acc.level = sample->level;
                }
                acc.last = sample->value;
                acc.values.add(sample->value);
            }

            // Public timeline is in timestamp order, not replay/finish order.
            std::stable_sort(m_timeline.begin(), m_timeline.end(),
                             [](const TimelineRecord & a, const TimelineRecord & b) {
                                 if (a.start_ms != b.start_ms)
                                     return a.start_ms < b.start_ms;
                                 if (a.end_ms != b.end_ms)
                                     return a.end_ms > b.end_ms;
                                 return a.event_id < b.event_id;
                             });

            // Scope time is the union of all concrete roots, not the sum of
            // possibly overlapping roots.
            std::vector<std::pair<double, double>> roots;
            for (const auto & event : m_timeline) {
                if (event.kind == TimelineRecord::Kind::Timer &&
                    event.parent_event_id == 0)
                    roots.push_back({event.start_ms, event.end_ms});
            }
            m_capture_scope_ms = unionDuration(std::move(roots));
        }

        void finalizeCapture(const Time_t & end) {
            if (!m_capture_started)
                return;

            reconcileTimelineHierarchy();

            auto snapshot = std::make_shared<Snapshot>();
            snapshot->capture.index = ++m_capture_index;
            snapshot->capture.thread_id = std::this_thread::get_id();
            {
                std::lock_guard<std::mutex> lock(m_publish_mutex);
                snapshot->capture.thread_name = m_name;
            }
            snapshot->capture.config = m_active_config;
            snapshot->capture.created_at = WallClock::now();
            snapshot->capture.started_at = m_capture_wall_start;
            snapshot->capture.wall_ms = std::max(0.0, toMilliseconds(end - m_capture_start));
            snapshot->capture.scope_ms = std::max(0.0, m_capture_scope_ms);
            snapshot->capture.outside_scope_ms =
                std::max(0.0, snapshot->capture.wall_ms - snapshot->capture.scope_ms);
            snapshot->capture.coverage_percent = snapshot->capture.wall_ms > 0.0
                                                     ? 100.0 * snapshot->capture.scope_ms / snapshot->capture.wall_ms
                                                     : 0.0;
            snapshot->capture.trigger_calls = m_capture_trigger_calls;
            snapshot->capture.trigger_hz = snapshot->capture.wall_ms > 0.0
                                               ? 1000.0 * static_cast<double>(m_capture_trigger_calls) /
                                                     snapshot->capture.wall_ms
                                               : 0.0;
            snapshot->capture.timeline_truncated =
                m_active_config.keep_timeline &&
                m_timeline.size() > m_active_config.max_timeline_records;

            snapshot->timers.reserve(m_timer_accumulators.size());
            for (const auto & item : m_timer_accumulators) {
                const TimerAccumulator & acc = item.second;
                TimerStats stat;
                stat.label = acc.label;
                stat.path = acc.path;
                stat.parent_path = acc.parent_path;
                stat.level = acc.level;
                stat.calls = acc.inclusive.count;
                stat.total_ms = acc.total_ms;
                stat.self_total_ms = acc.self_total_ms;
                stat.mean_ms = acc.inclusive.mean;
                stat.min_ms = acc.inclusive.count ? acc.inclusive.min : 0.0;
                stat.max_ms = acc.inclusive.count ? acc.inclusive.max : 0.0;
                stat.stddev_ms = acc.inclusive.stddev();
                stat.self_mean_ms = acc.self.mean;
                stat.self_min_ms = acc.self.count ? acc.self.min : 0.0;
                stat.self_max_ms = acc.self.count ? acc.self.max : 0.0;
                stat.self_stddev_ms = acc.self.stddev();
                stat.calls_per_second = snapshot->capture.wall_ms > 0.0
                                            ? 1000.0 * static_cast<double>(stat.calls) /
                                                  snapshot->capture.wall_ms
                                            : 0.0;
                stat.percent_scope = snapshot->capture.scope_ms > 0.0
                                         ? 100.0 * stat.total_ms / snapshot->capture.scope_ms
                                         : 0.0;
                snapshot->timers.push_back(std::move(stat));
            }

            // Parent percentages are computed from the immutable aggregate.
            std::unordered_map<std::string, double> totals;
            totals.reserve(snapshot->timers.size());
            for (const auto & stat : snapshot->timers)
                totals[stat.path] = stat.total_ms;

            for (auto & stat : snapshot->timers) {
                double parent_total = snapshot->capture.scope_ms;
                auto parent = totals.find(stat.parent_path);
                if (parent != totals.end())
                    parent_total = parent->second;
                stat.percent_parent = parent_total > 0.0
                                          ? 100.0 * stat.total_ms / parent_total
                                          : 0.0;
            }

            snapshot->values.reserve(m_value_accumulators.size());
            for (const auto & item : m_value_accumulators) {
                const ValueAccumulator & acc = item.second;
                ValueStats stat;
                stat.label = acc.label;
                stat.path = acc.path;
                stat.parent_timer_path = acc.parent_timer_path;
                stat.level = acc.level;
                stat.samples = acc.values.count;
                stat.last = acc.last;
                stat.mean = acc.values.mean;
                stat.min = acc.values.count ? acc.values.min : 0.0;
                stat.max = acc.values.count ? acc.values.max : 0.0;
                stat.stddev = acc.values.stddev();
                stat.samples_per_second = snapshot->capture.wall_ms > 0.0
                                              ? 1000.0 * static_cast<double>(stat.samples) /
                                                    snapshot->capture.wall_ms
                                              : 0.0;
                snapshot->values.push_back(std::move(stat));
            }

            std::sort(snapshot->timers.begin(), snapshot->timers.end(),
                      [](const TimerStats & a, const TimerStats & b) {
                          if (a.level != b.level) return a.level < b.level;
                          return a.path < b.path;
                      });
            std::sort(snapshot->values.begin(), snapshot->values.end(),
                      [](const ValueStats & a, const ValueStats & b) {
                          return a.path < b.path;
                      });
            if (m_active_config.keep_timeline) {
                const std::size_t retained = std::min(m_timeline.size(),
                                                      m_active_config.max_timeline_records);
                snapshot->timeline.assign(m_timeline.begin(),
                                          m_timeline.begin() + static_cast<std::ptrdiff_t>(retained));
            }

            publish(snapshot);
            printStepIfEnabled(*snapshot);
            resetCaptureState();
        }

        void printStepIfEnabled(const Snapshot & snapshot) {
            const unsigned level = m_step_print_level.load(std::memory_order_acquire);
            if (level == 0)
                return;

            const auto generation = m_step_print_generation.load(std::memory_order_acquire);
            if (generation != m_seen_step_print_generation) {
                m_seen_step_print_generation = generation;
                m_last_step_print = Time_t{};
            }

            const Time_t now = getTime();
            const double interval_ms = m_step_print_interval_ms.load(std::memory_order_relaxed);
            if (level == 1 && m_last_step_print != Time_t{} &&
                toMilliseconds(now - m_last_step_print) < interval_ms)
                return;
            m_last_step_print = now;

            // Formatting and I/O happen after the captured timer closed. A
            // single lock keeps output from different worker threads intact.
            const std::string report = AdvancedTimer::stepTreeToText(snapshot);
            std::lock_guard<std::mutex> lock(AdvancedTimer::printMutex());
            std::clog << report << std::flush;
        }

        void publish(const std::shared_ptr<Snapshot> & snapshot) {
            std::lock_guard<std::mutex> lock(m_publish_mutex);
            SnapshotPtr immutable = snapshot;
            m_latest_snapshot = immutable;
            m_history.push_back(immutable);

            const unsigned capacity =
                std::max(1u, snapshot->capture.config.history_capacity);
            while (m_history.size() > capacity)
                m_history.pop_front();

            m_status_completed.store(snapshot->capture.index,
                                     std::memory_order_relaxed);
        }

        void updateLiveStatus(const Time_t & now) {
            if (m_capture_started) {
                m_status_capture_started.store(true, std::memory_order_relaxed);
                m_status_elapsed_ms.store(
                    std::max(0.0, toMilliseconds(now - m_capture_start)),
                    std::memory_order_relaxed);
            }
            else {
                m_status_capture_started.store(false, std::memory_order_relaxed);
                m_status_elapsed_ms.store(0.0, std::memory_order_relaxed);
            }
        }

        void performLegacySwap() const {
            const unsigned id_new = m_idwork ? 0u : 1u;
            m_records[id_new].clear();
            m_start_period[id_new] = getTime();
            m_level[id_new] = 0;
            m_idwork = id_new;
            m_pending_legacy_swap = false;
        }

        static double toMilliseconds(const Clock::duration & duration) {
            return std::chrono::duration<double, std::milli>(duration).count();
        }

        // Historical names retained for compatibility with old helper code.
        inline RecordRef add_time(const char * name) { return beginTime(name); }
        inline void end_time(RecordRef & ref) { endTime(ref); }
        inline void add_val(const char * name, double v) { addValue(name, v); }

        inline void clear() const {
            m_records[0].clear();
            m_records[1].clear();
            m_start_period[0] = getTime();
            m_start_period[1] = m_start_period[0];
            m_level[0] = 0;
            m_level[1] = 0;
        }

        // Legacy/raw buffers.
        mutable Time_t m_start_period[2]{};
        mutable std::vector<Record> m_records[2];
        mutable int m_level[2]{0, 0};
        mutable unsigned m_idwork = 0;
        mutable bool m_pending_legacy_swap = false;

        mutable std::atomic<bool> m_activated{true};
        mutable std::string m_name;
        std::function<void()> m_compress;

        // Configuration is atomically replaced by the control/UI thread and
        // consumed by the worker thread.
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
        std::atomic<ConfigPtr> m_config;
#else
        ConfigPtr m_config;
#endif
        std::atomic<bool> m_reset_requested{false};

        // Worker-thread-only capture state.
        std::uint64_t m_sequence = 0;
        std::vector<ActiveFrame> m_stack;
        CaptureConfig m_active_config;
        bool m_capture_started = false;
        bool m_finalize_requested = false;
        Time_t m_capture_start{};
        WallClock::time_point m_capture_wall_start{};
        Time_t m_capture_last_event{};
        std::uint64_t m_capture_trigger_calls = 0;
        double m_capture_scope_ms = 0.0;
        std::uint64_t m_capture_index = 0;
        std::uint64_t m_timeline_event_sequence = 0;

        std::unordered_map<std::string, TimerAccumulator> m_timer_accumulators;
        std::unordered_map<std::string, ValueAccumulator> m_value_accumulators;
        std::vector<TimelineRecord> m_timeline;

        // Cross-thread published state. This mutex is touched only on completed
        // captures / UI queries, never on every timed operation.
        mutable std::mutex m_publish_mutex;
        SnapshotPtr m_latest_snapshot;
        std::deque<SnapshotPtr> m_history;

        std::atomic<bool> m_status_capture_started{false};
        std::atomic<std::uint64_t> m_status_trigger_calls{0};
        std::atomic<double> m_status_elapsed_ms{0.0};
        std::atomic<std::uint64_t> m_status_completed{0};

        // Printing is a view of immutable captures, not another timer stream.
        std::atomic<unsigned> m_step_print_level{0};
        std::atomic<double> m_step_print_interval_ms{1000.0};
        std::atomic<std::uint64_t> m_step_print_generation{0};
        std::uint64_t m_seen_step_print_generation = 0;
        Time_t m_last_step_print{};
        unsigned m_suppressed_depth = 0;
    };

public:
    static inline bool isActivatedTimer() {
        return globalActivated().load(std::memory_order_relaxed);
    }

    // Optional synchronization supplied by a device plugin. The core does not
    // know which device (if any) is present. Like SOFA's AdvancedTimer, a
    // recorded scope-end timestamp waits for outstanding device work.
    using SyncCallback = void (*)();
    static SyncCallback setSyncCallback(SyncCallback callback);
    static bool clearSyncCallback(SyncCallback callback);

private:
    static void synchronizeForTimestamp() {
        if (auto callback = syncCallback().load(std::memory_order_acquire))
            callback();
    }

public:

    static inline void activateTimer() {
        globalActivated().store(true, std::memory_order_release);
    }

    static inline void desactivateTimer() {
        globalActivated().store(false, std::memory_order_release);
    }

    static inline RecordRef stepBegin(const char * name, const BaseLocalTask* task = nullptr) {
        if (!isActivatedTimer())
            return RecordRef();

        TimerRecord & record = currentThreadRecord();
        if (!record.isActivated())
            return RecordRef();

        return record.beginTime(name, task);
    }

    static inline void stepEnd(RecordRef & ref) {
        // Important: do not test global activation here. A scope that began
        // while profiling was enabled must still close if the user disables the
        // profiler before stepEnd().
        if (ref.isSuppressed()) {
            if (ref.owner == std::this_thread::get_id())
                currentThreadRecord().end_time(ref);
            else
                getRecords(ref.owner).end_time(ref);
            return;
        }
        if (!ref.valid())
            return;

        synchronizeForTimestamp();
        TimerRecord & record = getRecords(ref.owner);
        record.endTime(ref);
    }

    // RAII timer scope for Assist tasks and solver phases. A native scope
    // is recorded on the executing thread and reconciled with SOFA's
    // timestamped events when the capture is finalized.
    class ScopedStep {
    public:
        explicit ScopedStep(const char * name) : m_ref(AdvancedTimer::stepBegin(name)) {}
        ~ScopedStep() { AdvancedTimer::stepEnd(m_ref); }
        ScopedStep(const ScopedStep &) = delete;
        ScopedStep & operator=(const ScopedStep &) = delete;
    private:
        RecordRef m_ref;
    };

    static inline void valSet(const char * name, double val) {
        if (!isActivatedTimer())
            return;

        TimerRecord & record = currentThreadRecord();
        if (record.isActivated())
            record.addValue(name, val);
    }

    /**
     * Timestamped variants intended for profiler adapters (SOFA, CUDA traces,
     * external instrumentation...). They feed the exact same capture/statistics
     * engine as the normal hot-path API, but let an adapter replay events with
     * their original timestamps after the instrumented operation has completed.
     */
    static inline RecordRef stepBeginAt(const char * name, const Time_t & time) {
        if (!isActivatedTimer())
            return RecordRef();

        TimerRecord & record = currentThreadRecord();
        if (!record.isActivated())
            return RecordRef();

        return record.beginTimeAt(name, time);
    }

    static inline void stepEndAt(RecordRef & ref, const Time_t & time) {
        if (ref.isSuppressed()) {
            if (ref.owner == std::this_thread::get_id())
                currentThreadRecord().end_time(ref);
            else
                getRecords(ref.owner).end_time(ref);
            return;
        }
        if (!ref.valid())
            return;

        TimerRecord & record = getRecords(ref.owner);
        record.endTimeAt(ref, time);
    }

    static inline void valSetAt(const char * name, double val, const Time_t & time) {
        if (!isActivatedTimer())
            return;

        TimerRecord & record = currentThreadRecord();
        if (record.isActivated())
            record.addValueAt(name, val, time);
    }

    /** Legacy registry API. Prefer getThreadInfos() in new code. */
    static inline const std::unordered_map<std::thread::id, TimerRecord> & getRecordsMap() {
        return recordsMap();
    }

    static inline TimerRecord & getRecords(const std::thread::id & id) {
        std::lock_guard<std::mutex> lock(registryMutex());
        auto result = recordsMap().try_emplace(id);
        return result.first->second;
    }

    static inline void setCurrentThreadName(const char * name) {
        currentThreadRecord().setName(name);
    }

    static std::vector<ThreadInfo> getThreadInfos() {
        std::vector<ThreadInfo> result;
        std::lock_guard<std::mutex> lock(registryMutex());
        result.reserve(recordsMap().size());

        for (auto & item : recordsMap()) {
            ThreadInfo info;
            info.id = item.first;
            {
                std::lock_guard<std::mutex> record_lock(item.second.m_publish_mutex);
                info.name = item.second.m_name;
                info.has_snapshot = static_cast<bool>(item.second.m_latest_snapshot);
            }
            info.config = item.second.getConfig();
            info.status = item.second.getStatus();
            result.push_back(std::move(info));
        }

        std::sort(result.begin(), result.end(),
                  [](const ThreadInfo & a, const ThreadInfo & b) {
                      return a.name < b.name;
                  });
        return result;
    }

    static CaptureConfig getCaptureConfig(const std::thread::id & id) {
        return getRecords(id).getConfig();
    }

    static void configureCapture(const std::thread::id & id,
                                 const CaptureConfig & config,
                                 bool restart_capture = true) {
        getRecords(id).configure(config, restart_capture);
    }

    static void restartCapture(const std::thread::id & id) {
        getRecords(id).requestCaptureRestart();
    }

    static void setThreadCaptureEnabled(const std::thread::id & id, bool enabled) {
        TimerRecord & record = getRecords(id);
        if (enabled) record.activate();
        else record.desactivate();
        record.requestCaptureRestart();
    }

    static ThreadStatus getThreadStatus(const std::thread::id & id) {
        return getRecords(id).getStatus();
    }

    static SnapshotPtr getLatestSnapshot(const std::thread::id & id) {
        return getRecords(id).latestSnapshot();
    }

    static std::vector<SnapshotPtr> getSnapshotHistory(const std::thread::id & id) {
        return getRecords(id).history();
    }

    static void clearSnapshotHistory(const std::thread::id & id) {
        getRecords(id).clearHistory();
    }

    /**
     * Print the canonical timeline when a capture closes in stepEnd(). For one
     * tree per simulation step, configure a one-call TriggerCalls capture on
     * the step timer ("Sofa" for SofaRoot) and retain its timeline.
     */
    static void setStepPrintLevel(const std::thread::id & id,
                                  unsigned level,
                                  double interval_seconds = 1.0) {
        getRecords(id).setStepPrintLevel(level, interval_seconds);
    }

    static unsigned getStepPrintLevel(const std::thread::id & id) {
        return getRecords(id).getStepPrintLevel();
    }

    static const TimerStats * findTimer(const Snapshot & snapshot,
                                       const std::string & path) {
        for (const auto & timer : snapshot.timers) {
            if (timer.path == path)
                return &timer;
        }
        return nullptr;
    }

    static const ValueStats * findValue(const Snapshot & snapshot,
                                       const std::string & path) {
        for (const auto & value : snapshot.values) {
            if (value.path == path)
                return &value;
        }
        return nullptr;
    }

    /** Human-readable call tree for one immutable capture. */
    static std::string stepTreeToText(const Snapshot & snapshot) {
        std::ostringstream out;
        out << std::fixed << std::setprecision(3);
        out << "[AdvancedTimer] capture " << snapshot.capture.index
            << " thread=" << std::quoted(snapshot.capture.thread_name)
            << " scope=" << snapshot.capture.scope_ms << " ms"
            << " wall=" << snapshot.capture.wall_ms << " ms\n";

        if (snapshot.timeline.empty() && !snapshot.timers.empty()) {
            out << "  (timeline unavailable; enable keep_timeline for the call tree)\n";
        }
        for (const TimelineRecord & event : snapshot.timeline) {
            out << std::string(static_cast<std::size_t>(event.level) * 2u, ' ')
                << "|- ";
            std::string label = event.label;
            std::replace(label.begin(), label.end(), '\n', ' ');
            std::replace(label.begin(), label.end(), '\r', ' ');
            if (event.kind == TimelineRecord::Kind::Value) {
                out << '@' << label << " = " << event.value
                    << " (at " << event.start_ms << " ms)\n";
            }
            else {
                out << label << ": "
                    << std::max(0.0, event.end_ms - event.start_ms)
                    << " ms (self " << event.self_ms
                    << " ms, start " << event.start_ms << " ms)\n";
            }
        }
        if (snapshot.capture.timeline_truncated)
            out << "  (timeline truncated; aggregate statistics remain complete)\n";
        return out.str();
    }

    /** Store an immutable AdvancedTimer capture for cross-process analysis.
     *  This only serializes a Snapshot: it never replays timers or simulation.
     *  The format is versioned and shared by Assist Test and ShowStats.
     */
    static bool writeSnapshotFile(const std::string& filename, const Snapshot& s) {
        std::ofstream out(filename, std::ios::trunc);
        if (!out) return false;
        out << std::setprecision(17) << "ASSIST_ADVANCED_TIMER_SNAPSHOT 2\n";
        const auto created=std::chrono::duration_cast<std::chrono::microseconds>(
            s.capture.created_at.time_since_epoch()).count();
        const auto& c=s.capture;
        out << "C " << c.index << ' ' << std::quoted(c.thread_name)
            << ' ' << created << ' ' << c.wall_ms << ' ' << c.scope_ms
            << ' ' << c.outside_scope_ms << ' ' << c.coverage_percent
            << ' ' << c.trigger_calls << ' ' << c.trigger_hz
            << ' ' << c.timeline_truncated << '\n';
        const auto& cfg=c.config;
        out << "G " << cfg.enabled << ' ' << static_cast<int>(cfg.scope)
            << ' ' << std::quoted(cfg.scope_timer) << ' '
            << static_cast<int>(cfg.window) << ' ' << cfg.duration_ms
            << ' ' << std::quoted(cfg.trigger_timer) << ' ' << cfg.trigger_calls
            << ' ' << cfg.history_capacity << ' ' << cfg.keep_timeline
            << ' ' << cfg.max_timeline_records << ' ' << std::quoted(cfg.run_label)
            << ' ' << cfg.max_recording_depth << '\n';
        for (const auto& t:s.timers) {
            out << "T " << std::quoted(t.label) << ' ' << std::quoted(t.path)
                << ' ' << std::quoted(t.parent_path) << ' ' << t.level << ' ' << t.calls
                << ' ' << t.total_ms << ' ' << t.self_total_ms << ' ' << t.mean_ms
                << ' ' << t.min_ms << ' ' << t.max_ms << ' ' << t.stddev_ms
                << ' ' << t.self_mean_ms << ' ' << t.self_min_ms << ' ' << t.self_max_ms
                << ' ' << t.self_stddev_ms << ' ' << t.calls_per_second
                << ' ' << t.percent_parent << ' ' << t.percent_scope << '\n';
        }
        for (const auto& v:s.values) {
            out << "V " << std::quoted(v.label) << ' ' << std::quoted(v.path)
                << ' ' << std::quoted(v.parent_timer_path) << ' ' << v.level
                << ' ' << v.samples << ' ' << v.last << ' ' << v.mean
                << ' ' << v.min << ' ' << v.max << ' ' << v.stddev
                << ' ' << v.samples_per_second << '\n';
        }
        for (const auto& t:s.timeline) {
            out << "E " << t.event_id << ' ' << t.parent_event_id
                << ' ' << std::quoted(t.label) << ' ' << std::quoted(t.path)
                << ' ' << std::quoted(t.parent_path) << ' ' << t.level
                << ' ' << t.start_ms << ' ' << t.end_ms << ' ' << t.self_ms
                 << ' ' << static_cast<int>(t.kind) << ' ' << t.value << '\n';
        }
        out << "END\n";
        out.flush();
        return out.good();
    }

    // A snapshot may legitimately contain non-finite solver diagnostic values.
    // Formatted istream extraction rejects "nan" and "inf" on some platforms,
    // even though writeSnapshotFile serializes those IEEE values.
    static bool readSnapshotReal(std::istream& input, double& value) {
        std::string token;
        if (!(input >> token)) return false;
        try {
            std::size_t consumed=0;
            value=std::stod(token,&consumed);
            return consumed==token.size();
        } catch (const std::exception&) {
            return false;
        }
    }

    static SnapshotPtr readSnapshotFile(const std::string& filename) {
        std::ifstream in(filename);
        if (!in) throw std::runtime_error("Cannot open AdvancedTimer capture: "+filename);
        std::string line;
        if (!std::getline(in,line))
            throw std::runtime_error("Unsupported AdvancedTimer capture format");
        const bool version2 = line == "ASSIST_ADVANCED_TIMER_SNAPSHOT 2";
        if (!version2 && line != "ASSIST_ADVANCED_TIMER_SNAPSHOT 1")
            throw std::runtime_error("Unsupported AdvancedTimer capture format");
        auto snapshot=std::make_shared<Snapshot>();
        bool has_capture=false,has_config=false,has_end=false;
        std::size_t records=0;
        while (std::getline(in,line)) {
            if (++records>500000 || line.size()>65536)
                throw std::runtime_error("AdvancedTimer capture exceeds safety limits");
            if (line=="END") { has_end=true; break; }
            if (line.empty()) continue;
            std::istringstream row(line);
            char kind=0;
            row >> kind;
            if (kind=='C') {
                if (has_capture) throw std::runtime_error("Duplicate capture metadata");
                std::int64_t created=0;
                auto& c=snapshot->capture;
                if (!(row >> c.index >> std::quoted(c.thread_name) >> created
                       >> c.wall_ms >> c.scope_ms >> c.outside_scope_ms
                       >> c.coverage_percent >> c.trigger_calls >> c.trigger_hz
                       >> c.timeline_truncated))
                    throw std::runtime_error("Malformed capture metadata");
                c.created_at=WallClock::time_point(std::chrono::microseconds(created));
                has_capture=true;
            } else if (kind=='G') {
                if (has_config) throw std::runtime_error("Duplicate capture configuration");
                int scope=0, window=0;
                auto& c=snapshot->capture.config;
                if (!(row >> c.enabled >> scope >> std::quoted(c.scope_timer)
                       >> window >> c.duration_ms >> std::quoted(c.trigger_timer)
                       >> c.trigger_calls >> c.history_capacity >> c.keep_timeline
                       >> c.max_timeline_records >> std::quoted(c.run_label)))
                    throw std::runtime_error("Malformed capture configuration");
                row >> std::ws;
                if (!row.eof() && !(row >> c.max_recording_depth))
                    throw std::runtime_error("Malformed capture recording depth");
                if (scope<0 || scope>1 || window<0 || window>1)
                    throw std::runtime_error("Invalid capture configuration");
                c.scope=static_cast<CaptureScope>(scope);
                c.window=static_cast<WindowMode>(window);
                has_config=true;
            } else if (kind=='T') {
                TimerStats t;
                if (!(row >> std::quoted(t.label) >> std::quoted(t.path)
                       >> std::quoted(t.parent_path) >> t.level >> t.calls
                       >> t.total_ms >> t.self_total_ms >> t.mean_ms >> t.min_ms
                       >> t.max_ms >> t.stddev_ms >> t.self_mean_ms
                       >> t.self_min_ms >> t.self_max_ms >> t.self_stddev_ms
                       >> t.calls_per_second >> t.percent_parent >> t.percent_scope))
                    throw std::runtime_error("Malformed timer record");
                snapshot->timers.push_back(std::move(t));
            } else if (kind=='V') {
                ValueStats v;
                if (!(row >> std::quoted(v.label) >> std::quoted(v.path)
                       >> std::quoted(v.parent_timer_path) >> v.level >> v.samples)
                    || !readSnapshotReal(row,v.last)
                    || !readSnapshotReal(row,v.mean)
                    || !readSnapshotReal(row,v.min)
                    || !readSnapshotReal(row,v.max)
                    || !readSnapshotReal(row,v.stddev)
                    || !readSnapshotReal(row,v.samples_per_second))
                    throw std::runtime_error("Malformed value record at line " +
                                             std::to_string(records));
                snapshot->values.push_back(std::move(v));
            } else if (kind=='E') {
                TimelineRecord t;
                if (!(row >> t.event_id >> t.parent_event_id >> std::quoted(t.label)
                       >> std::quoted(t.path) >> std::quoted(t.parent_path)
                       >> t.level >> t.start_ms >> t.end_ms >> t.self_ms))
                    throw std::runtime_error("Malformed timeline record");
                if (version2) {
                    int kind = -1;
                    if (!(row >> kind) || !readSnapshotReal(row,t.value) ||
                        kind < 0 || kind > 1)
                        throw std::runtime_error("Malformed timeline event kind/value");
                    t.kind = static_cast<TimelineRecord::Kind>(kind);
                }
                snapshot->timeline.push_back(std::move(t));
            } else {
                throw std::runtime_error("Unknown AdvancedTimer capture record");
            }
            row >> std::ws;
            if (!row.eof()) throw std::runtime_error("Unexpected trailing capture data");
        }
        if (!has_capture || !has_config || !has_end)
            throw std::runtime_error("Truncated AdvancedTimer capture");
        return snapshot;
    }

    /** Markdown suited both to humans and to copy/paste into a coding agent. */
    static std::string snapshotToMarkdown(const Snapshot & snapshot,
                                          const std::string & root_path = std::string()) {
        std::ostringstream out;
        out << std::fixed << std::setprecision(4);

        out << "### ASSIST profiler capture " << snapshot.capture.index << "\n\n";
        out << "- Date: " << formatWallTime(snapshot.capture.created_at) << "\n";
        out << "- Thread: `" << escapeMarkdown(snapshot.capture.thread_name) << "`\n";
        if (!snapshot.capture.config.run_label.empty())
            out << "- Label: " << escapeMarkdown(snapshot.capture.config.run_label) << "\n";
        out << "- Scope: " << scopeDescription(snapshot.capture.config) << "\n";
        out << "- Window: " << windowDescription(snapshot.capture.config) << "\n";
        out << "- Wall time: " << snapshot.capture.wall_ms << " ms\n";
        out << "- Measured scope: " << snapshot.capture.scope_ms << " ms\n";
        out << "- Outside measured scope: " << snapshot.capture.outside_scope_ms << " ms\n";
        out << "- Coverage: " << snapshot.capture.coverage_percent << " %\n";
        if (snapshot.capture.config.window == WindowMode::TriggerCalls) {
            out << "- Trigger calls: " << snapshot.capture.trigger_calls << "\n";
            out << "- Trigger rate: " << snapshot.capture.trigger_hz << " Hz\n";
        }
        if (snapshot.capture.timeline_truncated)
            out << "- Timeline: truncated (statistics are complete)\n";
        out << "\n";

        out << "| Timer | Calls | Total ms | Self ms | Mean ms | StdDev ms | Min ms | Max ms | Self mean ms | Hz | % parent | % scope |\n";
        out << "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|\n";

        std::vector<const TimerStats *> timers;
        for (const auto & timer : snapshot.timers) {
            if (root_path.empty() || isPathInside(timer.path, root_path))
                timers.push_back(&timer);
        }
        std::sort(timers.begin(), timers.end(),
                  [](const TimerStats * a, const TimerStats * b) {
                      return a->self_total_ms > b->self_total_ms;
                  });

        for (const TimerStats * timer : timers) {
            out << "| `" << escapeMarkdown(timer->path) << "`"
                << " | " << timer->calls
                << " | " << timer->total_ms
                << " | " << timer->self_total_ms
                << " | " << timer->mean_ms
                << " | " << timer->stddev_ms
                << " | " << timer->min_ms
                << " | " << timer->max_ms
                << " | " << timer->self_mean_ms
                << " | " << timer->calls_per_second
                << " | " << timer->percent_parent
                << " | " << timer->percent_scope
                << " |\n";
        }

        std::vector<const ValueStats *> values;
        for (const auto & value : snapshot.values) {
            if (root_path.empty() || isPathInside(value.parent_timer_path, root_path))
                values.push_back(&value);
        }

        if (!values.empty()) {
            out << "\n#### Recorded values\n\n";
            out << "| Value | Samples | Last | Mean | StdDev | Min | Max | Hz |\n";
            out << "|---|---:|---:|---:|---:|---:|---:|---:|\n";
            for (const ValueStats * value : values) {
                out << "| `" << escapeMarkdown(value->path) << "`"
                    << " | " << value->samples
                    << " | " << value->last
                    << " | " << value->mean
                    << " | " << value->stddev
                    << " | " << value->min
                    << " | " << value->max
                    << " | " << value->samples_per_second
                    << " |\n";
            }
        }

        return out.str();
    }

    /**
     * Append a run to a durable Markdown lab notebook. The summary table stays
     * at the top while detailed runs accumulate below it.
     */
    static bool appendMarkdownReport(const std::string & filename,
                                     const Snapshot & snapshot,
                                     std::string * error = nullptr) {
        static const std::string summary_begin = "<!-- ASSIST_SUMMARY_BEGIN -->";
        static const std::string summary_end   = "<!-- ASSIST_SUMMARY_END -->";
        static const std::string runs_begin    = "<!-- ASSIST_RUNS_BEGIN -->";
        static const std::string runs_end      = "<!-- ASSIST_RUNS_END -->";

        std::string previous;
        {
            std::ifstream input(filename);
            if (input) {
                std::ostringstream buffer;
                buffer << input.rdbuf();
                previous = buffer.str();
            }
        }

        const std::string summary_row = makeSummaryRow(snapshot);
        const std::string run = "\n## Run " + std::to_string(snapshot.capture.index) +
                                " — " + formatWallTime(snapshot.capture.created_at) + "\n\n" +
                                snapshotToMarkdown(snapshot) + "\n";

        std::string document;
        const auto sb = previous.find(summary_begin);
        const auto se = previous.find(summary_end);
        const auto rb = previous.find(runs_begin);
        const auto re = previous.rfind(runs_end);

        if (sb != std::string::npos && se != std::string::npos &&
            rb != std::string::npos && re != std::string::npos &&
            sb < se && rb < re) {
            document = previous;
            document.insert(se, summary_row);
            const auto new_re = document.rfind(runs_end);
            document.insert(new_re, run);
        }
        else {
            document = "# ASSIST profiler runs\n\n";
            document += "Reproducible timing captures generated by `AdvancedTimer`.\n\n";
            document += summary_begin + "\n";
            document += "| Run | Date | Thread | Label | Scope | Window | Wall ms | Scope ms | Coverage % | Trigger calls | Trigger Hz |\n";
            document += "|---:|---|---|---|---|---|---:|---:|---:|---:|---:|\n";
            document += summary_row;
            document += summary_end + "\n\n";
            document += runs_begin + "\n";
            if (!previous.empty()) {
                document += "## Previous file content\n\n";
                document += previous;
                if (document.back() != '\n') document += '\n';
            }
            document += run;
            document += runs_end + "\n";
        }

        std::ofstream output(filename, std::ios::trunc);
        if (!output) {
            if (error) *error = "Cannot open file for writing: " + filename;
            return false;
        }
        output << document;
        if (!output.good()) {
            if (error) *error = "Write failed: " + filename;
            return false;
        }
        return true;
    }

    static std::string formatWallTime(const WallClock::time_point & tp) {
        const std::time_t t = WallClock::to_time_t(tp);
        std::tm tm{};
#if defined(_WIN32)
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::ostringstream out;
        out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
        return out.str();
    }

private:
    static std::atomic<bool> & globalActivated();
    static std::atomic<SyncCallback> & syncCallback();
    static std::unordered_map<std::thread::id, TimerRecord> & recordsMap();
    static std::mutex & registryMutex();
    static std::mutex & printMutex();
    static TimerRecord & currentThreadRecord();

    static bool isPathInside(const std::string & path, const std::string & root) {
        if (root.empty()) return true;
        if (path == root) return true;
        if (path.size() <= root.size()) return false;
        return path.compare(0, root.size(), root) == 0 && path[root.size()] == '/';
    }

    static std::string escapeMarkdown(std::string value) {
        std::string result;
        result.reserve(value.size());
        for (char c : value) {
            if (c == '|') result += "\\|";
            else if (c == '\n' || c == '\r') result += ' ';
            else result += c;
        }
        return result;
    }

    static std::string scopeDescription(const CaptureConfig & cfg) {
        if (cfg.scope == CaptureScope::WholeThread)
            return "whole thread";
        return std::string("timer subtree `") + escapeMarkdown(cfg.scope_timer) + "`";
    }

    static std::string windowDescription(const CaptureConfig & cfg) {
        std::ostringstream out;
        if (cfg.window == WindowMode::Duration) {
            out << cfg.duration_ms << " ms";
        }
        else {
            out << cfg.trigger_calls << " calls";
            const std::string trigger = !cfg.trigger_timer.empty()
                                            ? cfg.trigger_timer
                                            : cfg.scope_timer;
            if (!trigger.empty())
                out << " to `" << escapeMarkdown(trigger) << "`";
            else
                out << " to top-level timers";
        }
        return out.str();
    }

    static std::string makeSummaryRow(const Snapshot & snapshot) {
        std::ostringstream out;
        out << std::fixed << std::setprecision(3);
        out << "| " << snapshot.capture.index
            << " | " << formatWallTime(snapshot.capture.created_at)
            << " | " << escapeMarkdown(snapshot.capture.thread_name)
            << " | " << escapeMarkdown(snapshot.capture.config.run_label)
            << " | " << escapeMarkdown(scopeDescription(snapshot.capture.config))
            << " | " << escapeMarkdown(windowDescription(snapshot.capture.config))
            << " | " << snapshot.capture.wall_ms
            << " | " << snapshot.capture.scope_ms
            << " | " << snapshot.capture.coverage_percent
            << " | " << snapshot.capture.trigger_calls
            << " | " << snapshot.capture.trigger_hz
            << " |\n";
        return out.str();
    }
};

} // namespace assist::core::helper
