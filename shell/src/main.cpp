#include "xros_shell.h"
#include "xros/hal/crash_handler.hpp"
#include "xros/version.hpp"
#include <iostream>

int main(int argc, char** argv) {
    // ── Install crash handler (Phase 5) ─────────────────────────────────────
    // Must be the very first thing — before any other subsystem initialisation.
    xros::hal::CrashHandler::install("/var/log/xros/crash");

    // ── Version banner ──────────────────────────────────────────────────────
    std::cout << "\n╔══════════════════════════════════════════╗\n";
    std::cout <<   "║  " << xros::version::banner() << "\n";
    std::cout <<   "╚══════════════════════════════════════════╝\n\n";

    xros::ShellConfig cfg;
    cfg.windowWidth  = 1920;
    cfg.windowHeight = 1080;
    cfg.fullscreen   = true;
    cfg.verbose      = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--fullscreen") cfg.fullscreen = true;
        if (arg == "--windowed")   cfg.fullscreen = false;
        if (arg == "--debug")      cfg.verbose    = true;
    }

    std::cout << "Starting XROS Shell...\n";
    xros::XROSShell shell(cfg);

    return shell.run();
}
