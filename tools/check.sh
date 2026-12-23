#!/usr/bin/env bash
# Runs every test at once, each part on its own core:  tools/check.sh [build folder]
cd "$(dirname "$0")/.." || exit 1
B="${1:-build}"; TIMEFORMAT="        (%R s)"; OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT; bad=0; pids=(); names=()
start() { local name="$1"; shift; "$@" > "$OUT/$name" 2>&1 & pids+=($!); names+=("$name"); }
for part in rooms takes tuned walking bouncing live instep; do start "$part" "$B/EngineTests" "$part"; done
for i in 0 1 2 3 4 5 6 7; do start "presets$i" "$B/EngineTests" presets $i 8; done
start processor "$B/ProcessorTests"
for i in "${!pids[@]}"; do wait "${pids[$i]}" || { bad=1; echo "FAILED: ${names[$i]}"; }; cat "$OUT/${names[$i]}"; done
"$B/EngineTests" realtime || bad=1   # by itself, because it measures time
exit $bad
