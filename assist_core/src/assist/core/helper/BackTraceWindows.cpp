#include <assist/core/helper/BackTrace.h>

#include <algorithm>
#include <array>
#include <csignal>
#include <iostream>
#include <mutex>
#include <sstream>

#include <windows.h>
#include <dbghelp.h>

// Windows-only implementation: keep Win32 types and headers out of BackTrace.h.
namespace assist::core::helper {

namespace {

std::mutex& symbolMutex()
{
    static std::mutex mutex;
    return mutex;
}

bool initializeSymbols()
{
    static std::once_flag once;
    static bool initialized = false;
    std::call_once(once, [] {
        initialized = SymInitialize(GetCurrentProcess(), nullptr, TRUE) != FALSE;
    });
    return initialized;
}

std::string symbolForAddress(void* address, bool symbolsAvailable)
{
    if (symbolsAvailable) {
        // DbgHelp is process-global and not thread-safe: callers hold symbolMutex.
        alignas(SYMBOL_INFO) std::array<unsigned char, sizeof(SYMBOL_INFO) + MAX_SYM_NAME> buffer{};
        auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer.data());
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = MAX_SYM_NAME;
        DWORD64 displacement = 0;
        if (SymFromAddr(GetCurrentProcess(), reinterpret_cast<DWORD64>(address),
                        &displacement, symbol)) {
            return symbol->Name;
        }
    }
    std::ostringstream stream;
    stream << address;
    return stream.str();
}

} // namespace

std::vector<std::string> BackTrace::getTrace(size_t maxEntries)
{
    std::vector<std::string> trace;
    if (maxEntries == 0) return trace;

    std::array<void*, 62> frames{};
    const USHORT count = CaptureStackBackTrace(
        0,
        static_cast<DWORD>(std::min(frames.size(), maxEntries)),
        frames.data(),
        nullptr
    );

    std::lock_guard<std::mutex> lock(symbolMutex());
    const bool haveSymbols = initializeSymbols();
    for (USHORT i = 0; i < count; ++i)
        trace.push_back(symbolForAddress(frames[i], haveSymbols));
    return trace;
}

std::string BackTrace::SigDescription(int sig)
{
    switch (sig) {
    case SIGABRT: return "SIGABRT: abort or assertion";
    case SIGFPE:  return "SIGFPE: arithmetic exception";
    case SIGILL:  return "SIGILL: illegal instruction";
    case SIGINT:  return "SIGINT: interruption";
    case SIGSEGV: return "SIGSEGV: invalid memory access";
    case SIGTERM: return "SIGTERM: termination request";
    default: return "Unknown signal";
    }
}

void BackTrace::dump(size_t maxEntries)
{
    const auto trace = getTrace(maxEntries);
    for (std::size_t i = 1; i < trace.size(); ++i)
        std::cerr << "  " << trace[i] << '\n';
}

void BackTrace::sig(int signum)
{
    std::cerr << "\n########## SIG " << signum << " - "
              << SigDescription(signum) << " ##########\n";
    dump(62);
    std::signal(signum, SIG_DFL);
    std::raise(signum);
}

void BackTrace::autodump()
{
    std::signal(SIGABRT, sig);
    std::signal(SIGFPE, sig);
    std::signal(SIGILL, sig);
    std::signal(SIGINT, sig);
    std::signal(SIGSEGV, sig);
    std::signal(SIGTERM, sig);
}

// Match the existing Linux constructor's registration without a GCC attribute.
namespace {
[[maybe_unused]] const bool handlerInstalledAtStartup = [] {
    BackTrace::autodump();
    return true;
}();
}

} // namespace assist::core::helper
