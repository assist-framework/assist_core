#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core::helper {

std::atomic<bool> & AdvancedTimer::globalActivated() {
    static std::atomic<bool> activated{false};
    return activated;
}

std::atomic<AdvancedTimer::SyncCallback> & AdvancedTimer::syncCallback() {
    static std::atomic<SyncCallback> callback{nullptr};
    return callback;
}

AdvancedTimer::SyncCallback AdvancedTimer::setSyncCallback(SyncCallback callback) {
    return syncCallback().exchange(callback, std::memory_order_acq_rel);
}

bool AdvancedTimer::clearSyncCallback(SyncCallback callback) {
    return syncCallback().compare_exchange_strong(callback, nullptr,
                                                   std::memory_order_acq_rel);
}

std::unordered_map<std::thread::id, AdvancedTimer::TimerRecord> & AdvancedTimer::recordsMap() {
    static std::unordered_map<std::thread::id, TimerRecord> records;
    return records;
}

std::mutex & AdvancedTimer::registryMutex() {
    static std::mutex mutex;
    return mutex;
}

std::mutex & AdvancedTimer::printMutex() {
    static std::mutex mutex;
    return mutex;
}

AdvancedTimer::TimerRecord & AdvancedTimer::currentThreadRecord() {
    thread_local TimerRecord * record = &getRecords(std::this_thread::get_id());
    return *record;
}

}
