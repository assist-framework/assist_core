#include <assist/core/helper/BackTrace.h>

#include <algorithm>
#include <array>
#include <csignal>
#include <cstdlib>
#include <cxxabi.h>
#include <execinfo.h>
#include <iostream>
#include <string>

namespace assist::core::helper {

std::vector<std::string> BackTrace::getTrace(size_t maxEntries) {
    std::vector<std::string> trace;
    if (!maxEntries) return trace;
    std::array<void*, 128> frames{};
    const int count = ::backtrace(frames.data(),
        static_cast<int>(std::min(maxEntries, frames.size())));
    char** names = ::backtrace_symbols(frames.data(), count);
    if (!names) return trace;
    for (int i = 0; i < count; ++i)
        trace.emplace_back(names[i] ? names[i] : "<unknown>");
    std::free(names);
    return trace;
}

std::string BackTrace::SigDescription(int sig) {
    switch (sig) {
    case SIGABRT: return "SIGABRT: abort or assertion";
    case SIGFPE: return "SIGFPE: arithmetic exception";
    case SIGILL: return "SIGILL: illegal instruction";
    case SIGINT: return "SIGINT: interruption";
    case SIGSEGV: return "SIGSEGV: invalid memory access";
    case SIGTERM: return "SIGTERM: termination request";
    default: return "Unknown signal";
    }
}

void BackTrace::dump(size_t maxEntries) {
    auto trace = getTrace(maxEntries);
    for (std::size_t i = 1; i < trace.size(); ++i)
        std::cerr << "  " << trace[i] << '\n';
}

void BackTrace::sig(int sig) {
    std::cerr << "\n########## SIG " << sig << " - "
              << SigDescription(sig) << " ##########\n";
    dump();
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}

void BackTrace::autodump() {
    std::signal(SIGABRT, sig);
    std::signal(SIGSEGV, sig);
    std::signal(SIGILL, sig);
    std::signal(SIGFPE, sig);
    std::signal(SIGINT, sig);
    std::signal(SIGTERM, sig);
}

namespace {
const bool installHandler = [] {
    BackTrace::autodump();
    return true;
}();
}
} // namespace assist::core::helper
