#!/usr/bin/env bash
# =============================================================================
# XROS Stress Test Suite — Phase 6: Hardware Reliability
# Aquesa XROS — Spatial Operating System
#
# Runs a configurable-duration stress test across CPU, Memory, I/O, Service
# stability, and XROS subsystem health.
#
# Usage:
#   ./scripts/stress_test.sh [options]
#
# Options:
#   --duration <seconds>     Total test duration. Default: 3600 (1h)
#                            Use 86400 for 24h, 172800 for 48h, 259200 for 72h.
#   --interval <seconds>     Health-check polling interval. Default: 30
#   --log-dir  <dir>         Directory for test logs. Default: /tmp/xros-stress
#   --binary   <path>        Path to xros-shell binary to monitor. Optional.
#   --quick                  Quick smoke test: 60 seconds duration.
#   -h, --help               Show this help.
#
# Exit codes:
#   0  All tests passed — system is stable.
#   1  One or more stability failures detected.
# =============================================================================

set -euo pipefail

# ─── Defaults ─────────────────────────────────────────────────────────────
DURATION=3600
INTERVAL=30
LOG_DIR="/tmp/xros-stress"
XROS_BINARY=""
QUICK=false
FAIL_COUNT=0
START_TIME=$(date +%s)
TEST_ID="xros_stress_$(date +%Y%m%d_%H%M%S)"

# ─── Colours ──────────────────────────────────────────────────────────────
RED='\033[0;31m';  GREEN='\033[0;32m'; YELLOW='\033[1;33m'
CYAN='\033[0;36m'; BOLD='\033[1m';     RESET='\033[0m'

log()  { echo -e "${CYAN}[$(date '+%H:%M:%S')]${RESET} $*"; }
ok()   { echo -e "${GREEN}  ✓${RESET} $*"; }
warn() { echo -e "${YELLOW}  ⚠${RESET} $*"; }
fail() { echo -e "${RED}  ✗ FAIL:${RESET} $*"; FAIL_COUNT=$((FAIL_COUNT+1)); }

# ─── Arg parsing ──────────────────────────────────────────────────────────
while [[ $# -gt 0 ]]; do
    case "$1" in
        --duration)  DURATION="$2";    shift 2 ;;
        --interval)  INTERVAL="$2";    shift 2 ;;
        --log-dir)   LOG_DIR="$2";     shift 2 ;;
        --binary)    XROS_BINARY="$2"; shift 2 ;;
        --quick)     QUICK=true;       DURATION=60; INTERVAL=5; shift ;;
        -h|--help)
            sed -n '3,25p' "$0"
            exit 0 ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

mkdir -p "$LOG_DIR"
LOG_FILE="$LOG_DIR/${TEST_ID}.log"
RESULT_FILE="$LOG_DIR/${TEST_ID}_result.json"

exec > >(tee -a "$LOG_FILE") 2>&1

# ─── Banner ───────────────────────────────────────────────────────────────
echo ""
echo -e "${BOLD}╔══════════════════════════════════════════════╗${RESET}"
echo -e "${BOLD}║        XROS Stability Stress Test            ║${RESET}"
echo -e "${BOLD}║        Aquesa Spatial Operating System       ║${RESET}"
echo -e "${BOLD}╚══════════════════════════════════════════════╝${RESET}"
echo ""
log "Duration   : ${DURATION}s ($(( DURATION / 3600 ))h $(( (DURATION % 3600) / 60 ))m)"
log "Interval   : ${INTERVAL}s"
log "Log file   : ${LOG_FILE}"
log "Started at : $(date)"
echo ""

# ─── Prerequisite checks ──────────────────────────────────────────────────
log "=== PREREQUISITE CHECKS ==="

# Check available disk space (>= 500 MB)
DISK_FREE=$(df /tmp --output=avail | tail -1)
if [[ $DISK_FREE -lt 512000 ]]; then
    warn "Low disk space: ${DISK_FREE} KB available. Recommend >= 500 MB."
else
    ok "Disk space: $(( DISK_FREE / 1024 )) MB available"
fi

# Check CPU count
CPU_COUNT=$(nproc 2>/dev/null || echo 1)
ok "CPU cores: ${CPU_COUNT}"

# Check memory
MEM_MB=$(free -m | awk '/^Mem:/{print $2}')
ok "Total RAM: ${MEM_MB} MB"

# Check for stress tools
HAS_STRESS=false
if command -v stress-ng &>/dev/null; then
    HAS_STRESS=true; ok "stress-ng: available"
elif command -v stress &>/dev/null; then
    HAS_STRESS=true; ok "stress: available"
else
    warn "stress / stress-ng not found. CPU stress tests will use dd fallback."
fi
echo ""

# ─── Test functions ────────────────────────────────────────────────────────

check_cpu_temp() {
    local temp_raw
    temp_raw=$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null || echo "0")
    local temp_c=$(( temp_raw / 1000 ))
    if [[ $temp_c -ge 85 ]]; then
        fail "CPU temperature critical: ${temp_c}°C"
    elif [[ $temp_c -ge 75 ]]; then
        warn "CPU temperature high: ${temp_c}°C"
    else
        ok "CPU temperature: ${temp_c}°C"
    fi
}

check_memory() {
    local mem_avail
    mem_avail=$(free -m | awk '/^Mem:/{print $7}')
    if [[ $mem_avail -lt 100 ]]; then
        fail "Low available memory: ${mem_avail} MB"
    else
        ok "Available memory: ${mem_avail} MB"
    fi
}

check_load() {
    local load
    load=$(uptime | awk -F'load average:' '{print $2}' | awk -F',' '{print $1}' | xargs)
    ok "Load average: ${load}"
}

check_xros_binary() {
    if [[ -z "$XROS_BINARY" ]]; then return; fi
    if [[ ! -f "$XROS_BINARY" ]]; then
        fail "xros-shell binary not found: $XROS_BINARY"
    else
        ok "xros-shell binary present: $XROS_BINARY"
        local arch
        arch=$(file "$XROS_BINARY" | grep -o "ARM aarch64\|x86-64\|ELF 64-bit" | head -1)
        ok "Binary arch: ${arch}"
    fi
}

check_hal_devices() {
    log "--- HAL Device Check ---"
    # Display
    [[ -d /sys/class/drm ]] && ok "Display: DRM subsystem present" || warn "Display: No DRM sysfs"
    # Camera
    [[ -c /dev/video0 ]] && ok "Camera: /dev/video0 present" || warn "Camera: /dev/video0 not found"
    # Audio
    [[ -d /proc/asound ]] && ok "Audio: ALSA present" || warn "Audio: No ALSA sysfs"
    # Network
    local ifaces
    ifaces=$(ls /sys/class/net/ 2>/dev/null | tr '\n' ' ')
    ok "Network interfaces: ${ifaces}"
}

check_filesystem() {
    log "--- Filesystem Read/Write Test ---"
    local TEST_FILE="$LOG_DIR/fstest_$$"
    if dd if=/dev/urandom of="$TEST_FILE" bs=1M count=10 status=none 2>/dev/null; then
        ok "Write 10 MB: OK"
        rm -f "$TEST_FILE"
        ok "Delete: OK"
    else
        fail "Filesystem write test failed"
    fi
}

run_cpu_stress() {
    log "--- CPU Stress (${DURATION}s) ---"
    if $HAS_STRESS; then
        if command -v stress-ng &>/dev/null; then
            stress-ng --cpu "$CPU_COUNT" --timeout "${DURATION}s" \
                      --metrics-brief --log-file "$LOG_DIR/stress_ng_$$.log" &
        else
            stress --cpu "$CPU_COUNT" --timeout "${DURATION}s" &
        fi
        STRESS_PID=$!
        ok "Stress process PID: $STRESS_PID"
    else
        # Fallback: dd /dev/zero to /dev/null
        for i in $(seq 1 "$CPU_COUNT"); do
            dd if=/dev/zero of=/dev/null bs=1M count=$(( DURATION * 500 )) \
               status=none &>/dev/null &
        done
        ok "CPU load fallback (dd) started"
    fi
}

# ─── Main test loop ────────────────────────────────────────────────────────
log "=== STARTING STRESS LOOP ==="

# Initial device check (not part of loop)
check_xros_binary
check_hal_devices
check_filesystem

# Start CPU stress in background
STRESS_PID=""
run_cpu_stress

ITERATION=0
END_TIME=$(( START_TIME + DURATION ))

while [[ $(date +%s) -lt $END_TIME ]]; do
    ITERATION=$(( ITERATION + 1 ))
    ELAPSED=$(( $(date +%s) - START_TIME ))
    REMAINING=$(( END_TIME - $(date +%s) ))

    echo ""
    log "=== ITERATION ${ITERATION} | Elapsed: ${ELAPSED}s | Remaining: ${REMAINING}s ==="
    check_cpu_temp
    check_memory
    check_load

    sleep "$INTERVAL"
done

# ─── Cleanup ──────────────────────────────────────────────────────────────
if [[ -n "$STRESS_PID" ]]; then
    kill "$STRESS_PID" 2>/dev/null || true
fi

# Kill any remaining stress processes
pkill -f "stress-ng" 2>/dev/null || true
pkill -f "^stress "  2>/dev/null || true

END_EPOCH=$(date +%s)
TOTAL_ELAPSED=$(( END_EPOCH - START_TIME ))

echo ""
echo -e "${BOLD}╔══════════════════════════════════════════════╗${RESET}"
echo -e "${BOLD}║              XROS STRESS RESULTS             ║${RESET}"
echo -e "${BOLD}╚══════════════════════════════════════════════╝${RESET}"
log "Total elapsed   : ${TOTAL_ELAPSED}s"
log "Total iterations: ${ITERATION}"
log "Failures        : ${FAIL_COUNT}"

# ─── JSON result ──────────────────────────────────────────────────────────
cat > "$RESULT_FILE" << EOF
{
  "test_id":         "${TEST_ID}",
  "xros_version":    "1.0.0",
  "start_time":      "${START_TIME}",
  "end_time":        "${END_EPOCH}",
  "duration_s":      ${TOTAL_ELAPSED},
  "iterations":      ${ITERATION},
  "fail_count":      ${FAIL_COUNT},
  "log_file":        "${LOG_FILE}",
  "result":          "$([ $FAIL_COUNT -eq 0 ] && echo PASS || echo FAIL)"
}
EOF

if [[ $FAIL_COUNT -eq 0 ]]; then
    echo -e "\n${GREEN}${BOLD}  ✓ RESULT: PASS — System stable for ${TOTAL_ELAPSED}s${RESET}\n"
    exit 0
else
    echo -e "\n${RED}${BOLD}  ✗ RESULT: FAIL — ${FAIL_COUNT} failure(s) detected${RESET}\n"
    exit 1
fi
