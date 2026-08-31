// XROS Crash Handler Implementation
// Aquesa XROS — Spatial Operating System

#include "xros/hal/crash_handler.hpp"

#include <csignal>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <execinfo.h>   // backtrace / backtrace_symbols_fd

#include <atomic>
#include <string>

namespace xros {
namespace hal {

namespace {

// ─── Internal state ────────────────────────────────────────────────────────
static char         s_logDir[512]       = "/var/log/xros/crash";
static char         s_lastLogPath[600]  = "";
static std::atomic<bool> s_crashed{false};
static CrashCallback     s_callback;

// ─── Async-safe helpers ────────────────────────────────────────────────────
// Write a C-string to a file descriptor (async-signal-safe).
static void safePuts(int fd, const char* msg) {
    while (*msg) {
        ssize_t n = write(fd, msg, strlen(msg));
        if (n <= 0) break;
        msg += n;
    }
}

static void safeInt(int fd, long value) {
    char buf[32];
    int  len = 0;
    if (value < 0) { write(fd, "-", 1); value = -value; }
    if (value == 0) { write(fd, "0", 1); return; }
    while (value > 0) { buf[len++] = '0' + (value % 10); value /= 10; }
    // reverse
    for (int i = 0, j = len - 1; i < j; ++i, --j) { char t = buf[i]; buf[i] = buf[j]; buf[j] = t; }
    write(fd, buf, (size_t)len);
}

// ─── Signal handler ────────────────────────────────────────────────────────
static void signalHandler(int signum) {
    s_crashed.store(true);

    // --- Build log file path ---
    time_t now = time(nullptr);
    struct tm* tm_info = gmtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tm_info);

    char logPath[600];
    snprintf(logPath, sizeof(logPath), "%s/crash_%s_sig%d.log",
             s_logDir, timestamp, signum);
    strncpy(s_lastLogPath, logPath, sizeof(s_lastLogPath) - 1);

    // --- Open log file ---
    int fd = open(logPath, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    bool hasFile = (fd >= 0);

    // --- Write crash record ---
    for (int pass = 0; pass < 2; ++pass) {
        int out = (pass == 0 && hasFile) ? fd : STDERR_FILENO;

        safePuts(out, "=== XROS CRASH REPORT ===\n");
        safePuts(out, "Signal : ");
        safePuts(out, strsignal(signum)); safePuts(out, " (");
        safeInt (out, signum); safePuts(out, ")\n");
        safePuts(out, "Time   : "); safePuts(out, timestamp); safePuts(out, " UTC\n");
        safePuts(out, "PID    : "); safeInt(out, getpid());   safePuts(out, "\n");
        safePuts(out, "Log    : "); safePuts(out, logPath);   safePuts(out, "\n");
        safePuts(out, "\n--- Stack Trace ---\n");

        // backtrace_symbols_fd is async-signal-safe
        void* frames[64];
        int   nframes = backtrace(frames, 64);
        backtrace_symbols_fd(frames, nframes, out);

        safePuts(out, "\n=========================\n");
    }

    if (hasFile) { fsync(fd); close(fd); }

    // --- Invoke user callback (must be async-signal-safe) ---
    if (s_callback) {
        s_callback(signum, std::string(logPath));
    }

    // --- Re-raise for core dump / OS default handling ---
    signal(signum, SIG_DFL);
    raise(signum);
}

} // anonymous namespace

// ─── Public API ────────────────────────────────────────────────────────────
void CrashHandler::install(const std::string& logDir, CrashCallback cb) {
    // Store config in async-signal-safe plain C arrays
    strncpy(s_logDir, logDir.c_str(), sizeof(s_logDir) - 1);
    s_callback = cb;

    // Create log directory (best effort — may fail in read-only rootfs)
    char mkdirCmd[600];
    snprintf(mkdirCmd, sizeof(mkdirCmd), "mkdir -p %s 2>/dev/null", s_logDir);
    system(mkdirCmd); // NOLINT(cert-env33-c) — startup only, not in handler

    struct sigaction sa{};
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESETHAND; // restore default after first crash

    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGFPE,  &sa, nullptr);
    sigaction(SIGILL,  &sa, nullptr);
    sigaction(SIGBUS,  &sa, nullptr);
}

void CrashHandler::uninstall() {
    struct sigaction sa{};
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGFPE,  &sa, nullptr);
    sigaction(SIGILL,  &sa, nullptr);
    sigaction(SIGBUS,  &sa, nullptr);
}

std::string CrashHandler::lastCrashLogPath() {
    return std::string(s_lastLogPath);
}

bool CrashHandler::hasCrashed() {
    return s_crashed.load();
}

} // namespace hal
} // namespace xros
