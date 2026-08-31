// xrpkg — XROS Application Packaging Tool
// Aquesa XROS — Spatial Operating System
//
// Command-line tool for creating, inspecting, installing and uninstalling
// .xrapp application packages.
//
// Usage:
//   xrpkg create  <src_dir>  <output.xrapp>  [--sign <key.pem>]
//   xrpkg inspect <pkg.xrapp>
//   xrpkg install <pkg.xrapp>  [--dest /opt/xros/apps]
//   xrpkg uninstall <bundle_id>
//   xrpkg list
//   xrpkg version
//
// .xrapp package format (tar+gzip archive):
//   manifest.json       — Required. Application metadata.
//   bin/<executable>    — Application binary (ARM64 ELF).
//   ui/*.rml            — RmlUi layouts.
//   ui/*.rcss           — RmlUi stylesheets.
//   assets/             — Images, fonts, data files.
//   SIGNATURE           — Ed25519 signature (base64, optional for dev builds).
//
// manifest.json schema:
//   {
//     "bundle_id":   "com.vendor.app",
//     "name":        "My Spatial App",
//     "version":     "1.0.0",
//     "sdk_version": "1.0",
//     "xros_min":    "1.0",
//     "permissions": ["CAMERA", "AUDIO", "NETWORK"],
//     "entry":       "bin/myapp"
//   }

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <cstdlib>

namespace fs = std::filesystem;

// ─── Colour helpers ────────────────────────────────────────────────────────
static const char* RESET = "\033[0m";
static const char* BOLD  = "\033[1m";
static const char* GREEN = "\033[32m";
static const char* CYAN  = "\033[36m";
static const char* RED   = "\033[31m";
static const char* YELL  = "\033[33m";

static void ok   (const std::string& m) { std::cout << GREEN << "✓ " << RESET << m << "\n"; }
static void info (const std::string& m) { std::cout << CYAN  << "→ " << RESET << m << "\n"; }
static void warn (const std::string& m) { std::cout << YELL  << "⚠ " << RESET << m << "\n"; }
static void err  (const std::string& m) { std::cerr << RED   << "✗ " << RESET << m << "\n"; }

// ─── Version ───────────────────────────────────────────────────────────────
static void printVersion() {
    std::cout << BOLD << "xrpkg" << RESET << " — XROS Application Packaging Tool\n";
    std::cout << "XROS SDK v1.0  |  .xrapp format v1\n";
    std::cout << "© Aquesa Inc.\n";
}

// ─── Help ──────────────────────────────────────────────────────────────────
static void printHelp() {
    printVersion();
    std::cout << "\n" << BOLD << "Usage:" << RESET << "\n";
    std::cout << "  xrpkg create   <src_dir>  <output.xrapp>     Pack a directory into a .xrapp\n";
    std::cout << "  xrpkg inspect  <pkg.xrapp>                   Show package manifest\n";
    std::cout << "  xrpkg install  <pkg.xrapp> [--dest <dir>]    Install package\n";
    std::cout << "  xrpkg uninstall <bundle_id>                  Remove installed package\n";
    std::cout << "  xrpkg list                                    List installed packages\n";
    std::cout << "  xrpkg version                                 Show tool version\n";
    std::cout << "\n" << BOLD << "Examples:" << RESET << "\n";
    std::cout << "  xrpkg create ./MyApp ./MyApp.xrapp\n";
    std::cout << "  xrpkg inspect MyApp.xrapp\n";
    std::cout << "  xrpkg install MyApp.xrapp --dest /opt/xros/apps\n";
    std::cout << "  xrpkg uninstall com.vendor.myapp\n";
}

// ─── create ────────────────────────────────────────────────────────────────
static int cmdCreate(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        err("Usage: xrpkg create <src_dir> <output.xrapp>");
        return 1;
    }
    const std::string srcDir    = args[0];
    const std::string outputPkg = args[1];

    // Validate source directory
    if (!fs::is_directory(srcDir)) {
        err("Source directory not found: " + srcDir);
        return 1;
    }

    // Check manifest exists
    const std::string manifestPath = srcDir + "/manifest.json";
    if (!fs::exists(manifestPath)) {
        err("manifest.json not found in source directory.");
        std::cout << "\nRequired manifest.json schema:\n"
                  << "{\n"
                  << "  \"bundle_id\":   \"com.vendor.app\",\n"
                  << "  \"name\":        \"My Spatial App\",\n"
                  << "  \"version\":     \"1.0.0\",\n"
                  << "  \"sdk_version\": \"1.0\",\n"
                  << "  \"xros_min\":    \"1.0\",\n"
                  << "  \"permissions\": [\"CAMERA\"],\n"
                  << "  \"entry\":       \"bin/myapp\"\n"
                  << "}\n";
        return 1;
    }

    info("Packing: " + srcDir + " → " + outputPkg);

    // Use system tar to create gzip archive
    std::string cmd = "tar -czf \"" + outputPkg + "\" -C \"" +
                      srcDir + "\" . 2>&1";
    int ret = system(cmd.c_str()); // NOLINT
    if (ret != 0) {
        err("Failed to create archive. Is 'tar' installed?");
        return 1;
    }

    // Report size
    std::error_code ec;
    auto sz = fs::file_size(outputPkg, ec);
    ok("Package created: " + outputPkg +
       (ec ? "" : " (" + std::to_string(sz / 1024) + " KB)"));
    return 0;
}

// ─── inspect ───────────────────────────────────────────────────────────────
static int cmdInspect(const std::vector<std::string>& args) {
    if (args.empty()) { err("Usage: xrpkg inspect <pkg.xrapp>"); return 1; }
    const std::string pkg = args[0];

    if (!fs::exists(pkg)) { err("Package not found: " + pkg); return 1; }

    info("Inspecting: " + pkg);

    // Extract manifest.json to stdout
    std::string cmd = "tar -xOf \"" + pkg + "\" ./manifest.json 2>/dev/null || "
                      "tar -xOf \"" + pkg + "\" manifest.json 2>/dev/null";
    std::cout << "\n" << BOLD << "── manifest.json ─────────────────────────" << RESET << "\n";
    system(cmd.c_str()); // NOLINT

    // List contents
    std::cout << "\n" << BOLD << "── Package contents ──────────────────────" << RESET << "\n";
    std::string listCmd = "tar -tzf \"" + pkg + "\"";
    system(listCmd.c_str()); // NOLINT

    return 0;
}

// ─── install ───────────────────────────────────────────────────────────────
static int cmdInstall(const std::vector<std::string>& args) {
    if (args.empty()) { err("Usage: xrpkg install <pkg.xrapp> [--dest <dir>]"); return 1; }

    const std::string pkg = args[0];
    std::string destDir = "/opt/xros/apps";

    for (size_t i = 1; i + 1 < args.size(); ++i) {
        if (args[i] == "--dest") destDir = args[i + 1];
    }

    if (!fs::exists(pkg)) { err("Package not found: " + pkg); return 1; }

    info("Installing: " + pkg + " → " + destDir);

    // Create dest directory
    std::error_code ec;
    fs::create_directories(destDir, ec);

    // Extract
    std::string cmd = "tar -xzf \"" + pkg + "\" -C \"" + destDir + "\" 2>&1";
    int ret = system(cmd.c_str()); // NOLINT
    if (ret != 0) {
        err("Extraction failed. Try: sudo xrpkg install ...");
        return 1;
    }
    ok("Installed to: " + destDir);
    return 0;
}

// ─── uninstall ─────────────────────────────────────────────────────────────
static int cmdUninstall(const std::vector<std::string>& args) {
    if (args.empty()) { err("Usage: xrpkg uninstall <bundle_id>"); return 1; }
    const std::string bundleId = args[0];
    const std::string appDir   = "/opt/xros/apps/" + bundleId;

    if (!fs::is_directory(appDir)) {
        err("Application not found: " + appDir);
        return 1;
    }

    info("Removing: " + appDir);
    std::error_code ec;
    fs::remove_all(appDir, ec);
    if (ec) { err("Failed to remove: " + ec.message()); return 1; }
    ok("Uninstalled: " + bundleId);
    return 0;
}

// ─── list ──────────────────────────────────────────────────────────────────
static int cmdList(const std::vector<std::string>& /*args*/) {
    const std::string appsDir = "/opt/xros/apps";
    std::cout << BOLD << "Installed XROS Applications\n" << RESET;
    std::cout << "─────────────────────────────────────────\n";

    std::error_code ec;
    if (!fs::is_directory(appsDir, ec)) {
        warn("No apps directory found at " + appsDir);
        return 0;
    }

    bool found = false;
    for (const auto& entry : fs::directory_iterator(appsDir, ec)) {
        if (!entry.is_directory()) continue;
        std::string manifestPath = entry.path().string() + "/manifest.json";
        std::cout << CYAN << "  • " << RESET << entry.path().filename().string();
        if (fs::exists(manifestPath)) {
            std::cout << "  " << GREEN << "(manifest ✓)" << RESET;
        }
        std::cout << "\n";
        found = true;
    }

    if (!found) {
        std::cout << "  No applications installed.\n";
    }
    std::cout << "─────────────────────────────────────────\n";
    return 0;
}

// ─── main ──────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    if (argc < 2) { printHelp(); return 0; }

    std::string cmd = argv[1];
    std::vector<std::string> args;
    for (int i = 2; i < argc; ++i) args.emplace_back(argv[i]);

    if (cmd == "create")      return cmdCreate(args);
    if (cmd == "inspect")     return cmdInspect(args);
    if (cmd == "install")     return cmdInstall(args);
    if (cmd == "uninstall")   return cmdUninstall(args);
    if (cmd == "list")        return cmdList(args);
    if (cmd == "version")     { printVersion(); return 0; }
    if (cmd == "help" || cmd == "--help") { printHelp(); return 0; }

    err("Unknown command: " + cmd);
    printHelp();
    return 1;
}
