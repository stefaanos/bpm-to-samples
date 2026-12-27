#!/bin/sh
# Tapped in the Mode menu. MPC keeps running. Everything is logged to log.txt next to this file.
D=$(cd "$(dirname "$0")" && pwd)
DATA=${BPM_DATA:-/data}; B=$DATA/bpm-samples.bin; P=${BPM_DIR:-/run/openmpc-page}
LOG=${2:-$D/log.txt}
( : >>"$LOG" ) 2>/dev/null || LOG=$DATA/bpm-samples-log.txt     # read-only drive
say() { echo "[$(date '+%H:%M:%S') run.sh] $*" >>"$LOG"; sync; }
case "${1:-}" in
app)  say "service started, running the app"; exec "$B" >>"$LOG" 2>&1 ;;
post) say "service ended: result=$SERVICE_RESULT code=$EXIT_CODE status=$EXIT_STATUS"
      rm -f "$P/open" "$P/frame.png"
      [ -e "$P/input.sock.pm" ] && mv -f "$P/input.sock.pm" "$P/input.sock"
      sync ;;
*)  echo "=== $(date) ===" >"$LOG"
    A=armv7; [ "$(uname -m)" = aarch64 ] && A=aarch64
    say "from $D, $(uname -m), user $(id -u)"
    say "cgroup: $(tail -n1 /proc/self/cgroup 2>&1)"
    say "page dir: $(ls "$P" 2>&1 | tr '\n' ' ')"
    say "swap pid: $(cat "$P/swap" 2>&1), acvs pid: $(systemctl show -p MainPID --value acvs 2>&1)"
    { cp "$D/bin/$A/bpm-samples" "$B.new" && chmod 755 "$B.new" && mv "$B.new" "$B"; } >>"$LOG" 2>&1 || { say "STOP: copy to $DATA failed"; exit 1; }
    systemctl is-active -q bpm-samples && { say "STOP: already open"; exit 0; }
    systemctl reset-failed bpm-samples 2>/dev/null
    # its own service: MPC cannot take it down when this launcher script ends
    systemd-run --unit=bpm-samples --collect --quiet \
        --property=ExecStopPost="/bin/sh '$D/run.sh' post '$LOG'" /bin/sh "$D/run.sh" app "$LOG" >>"$LOG" 2>&1
    say "systemd-run exit code $?" ;;
esac
