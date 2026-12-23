#!/usr/bin/env bash
# Does the web page's engine make the same takes as the plugin's?  tools/manual/parity.sh   (needs node, and the Reference target built)
cd "$(dirname "$0")/../.." || exit 1
D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT; R="$(find build -name Reference -type f -perm +111 | head -1)"; "$R" "$D" || exit 1
pids=(); for k in 0 1 2 3 4 5; do node tools/manual/parity.mjs "$D" $k & pids+=($!); done
bad=0; for p in "${pids[@]}"; do wait "$p" || bad=1; done; [[ $bad == 0 ]] && echo "All good" || echo "They differ"; exit $bad
