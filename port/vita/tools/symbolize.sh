#!/usr/bin/env bash
# Turns the [trace] lines in a Vita log into function names and source lines.
#   port/vita/tools/symbolize.sh docs/device-logs/log.txt [elf]
# The elf defaults to port/build/vita/darkchronicle, which must be the build that wrote the log.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
log="$1"
elf="${2:-$root/port/build/vita/darkchronicle}"
VITASDK="${VITASDK:-$HOME/vitasdk}"
anchor_link=$("$VITASDK/bin/arm-vita-eabi-nm" "$elf" | awk '$3 == "KzVitaLogBacktrace" {print $1}')
[ -n "$anchor_link" ] || { echo "KzVitaLogBacktrace not found in $elf" >&2; exit 1; }
grep '\[trace\]' "$log" | while IFS= read -r line; do
    echo "== ${line%%(anchor*}"
    anchor_run=$(sed -E 's/.*\(anchor (0x[0-9a-f]+)\).*/\1/' <<<"$line")
    shift_by=$(( anchor_run - 0x$anchor_link ))
    addrs=""
    for pc in $(sed -E 's/.*\):(.*)/\1/' <<<"$line"); do
        # A return address points after the call; step back one byte to land on it.
        addrs+=" $(printf '0x%x' $(( pc - shift_by - 1 )))"
    done
    "$VITASDK/bin/arm-vita-eabi-addr2line" -e "$elf" -f -C -i -p $addrs \
        | sed -E "s|$root/||; s/ at / — /" | sed 's/^/   /'
done
