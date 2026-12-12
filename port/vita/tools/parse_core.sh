#!/usr/bin/env bash
# Reads a Vita crash dump (ux0:data/psp2core-*.psp2dmp) against the matching build and prints every
# thread: its state, registers and a best-guess call stack with function names.
#   port/vita/tools/parse_core.sh <dump> [elf]            (elf defaults to port/build/vita/darkchronicle)
#   port/vita/tools/parse_core.sh --stacks <dump> [elf]   rough call stacks for every thread (core_stacks.py)
# The elf must be the build that produced the dump. Uses xyzz/vita-parse-core, fetched into external/
# (gitignored) with its own Python environment.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
tool="$root/external/vita-parse-core"
if [ ! -f "$tool/main.py" ]; then
    git clone -q https://github.com/xyzz/vita-parse-core "$tool"
    git -C "$tool" checkout -q 644b5f0
fi
# It needs pyelftools 0.29 or older (later versions dropped a module it imports): its own venv.
venv="$root/external/parse-core-venv"
if [ ! -x "$venv/bin/python" ]; then
    python3 -m venv "$venv"
    "$venv/bin/pip" install -q 'pyelftools==0.29'
fi
# Upstream is Python 2 in places; make its helpers work on Python 3 (idempotent).
sed -i "s/string.letters/string.ascii_letters/; s/xrange(/range(/" "$tool/util.py"
if grep -q "out += buf\[off\]" "$tool/util.py"; then
    python3 - "$tool/util.py" <<'PY'
import pathlib, sys
p = pathlib.Path(sys.argv[1]); s = p.read_text()
s = s.replace("""    out = ""
    while off < len(buf) and buf[off] != '\\0':
        out += buf[off]
        off += 1
    return out""", """    end = off
    while end < len(buf) and buf[end] not in (0, '\\0'):
        end += 1
    out = buf[off:end]
    return out.decode("latin-1") if isinstance(out, (bytes, bytearray)) else out""")
p.write_text(s)
PY
fi
export PATH="${VITASDK:-$HOME/vitasdk}/bin:$PATH"
if [ "$1" = "--stacks" ]; then
    shift
    exec "$venv/bin/python" "$here/core_stacks.py" "$tool" "$1" "${2:-$root/port/build/vita/darkchronicle}"
fi
"$venv/bin/python" "$tool/main.py" "$1" "${2:-$root/port/build/vita/darkchronicle}"
