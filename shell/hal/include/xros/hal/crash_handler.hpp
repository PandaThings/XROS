// XROS Crash Handler — Phase 5 / Phase 7
// Aquesa XROS — Spatial Operating System
//
// Installs POSIX signal handlers for SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS.
// On a fatal signal the handler:
//   1. Writes a structured crash record to /var/log/xros/crash/
//   2. Prints a brief human-readable synopsis to stderr
//   3. Re-raises the signal so the OS can generate a core dump if enabled
//
// Call install() once at program startup (before any other subsystem init).

#pragma once
#include <string>
#include <functional>

namespace xros {
namespace hal {

/// Optional callback invoked synchronously inside the signal handler.
/// IMPORTANT: must be async-signal-safe (no malloc, no mutexes, only
/// async-safe functions such as write/fsync).
using CrashCallback = std::function<void(int signum, const std::string& logPath)>;

class CrashHandler {
public:
    /// Install signal handlers. Call once at startup.
    /// @param logDir  Directory in which crash logs are written.
    ///                Defaults to /var/log/xros/crash. Created if absent.
    /// @param cb      Optional async-safe callback (see note above).
    static void install(const std::string& logDir = "/var/log/xros/crash",
                        CrashCallback cb = nullptr);

    /// Uninstall handlers and restore default signal disposition.
    static void uninstall();

    /// Returns the path of the most recent crash log, or "" if none.
    static std::string lastCrashLogPath();

    /// Returns true if a crash log was written since the process started.
    static bool hasCrashed();
};

} // namespace hal
} // namespace xros
