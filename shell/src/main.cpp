#include "xros_shell.h"
#include <iostream>

int main(int argc, char** argv) {
    xros::ShellConfig cfg;
    cfg.windowWidth  = 1920;
    cfg.windowHeight = 1080;
    cfg.fullscreen   = true;
    cfg.verbose      = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--fullscreen") cfg.fullscreen = true;
    }

    std::cout << "Starting XROS Shell...\n";
    xros::XROSShell shell(cfg);
    
    return shell.run();
}
