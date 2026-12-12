"""Rough call stacks for every thread in a Vita core dump (vita-parse-core only details a crashed one).

Scans each thread's stack for words that look like return addresses into the game's code (odd: Thumb)
and names them with addr2line, nearest first. Stale words can show up too: read it as candidates,
top to bottom = innermost to outermost. Run through: port/vita/tools/parse_core.sh --stacks <dump> [elf].
"""
import subprocess
import sys
sys.path.insert(0, sys.argv[1])  # the vita-parse-core checkout
from core import CoreParser
from elftools.elf.elffile import ELFFile
from util import u32

core = CoreParser(sys.argv[2])
elf_path = sys.argv[3]
with open(elf_path, "rb") as f:
    text = next(s for s in ELFFile(f).iter_segments() if s["p_type"] == "PT_LOAD" and s["p_flags"] & 1)
    link_base, text_size = text["p_vaddr"], text["p_memsz"]
game = next(m for m in core.modules if m.name.startswith("darkchronicle"))
run_base = game.segments[0].start


def names(addresses):
    if not addresses:
        return []
    out = subprocess.run(["arm-vita-eabi-addr2line", "-e", elf_path, "-f", "-C", "-p"] + [hex(a) for a in addresses],
                         capture_output=True, text=True).stdout.splitlines()
    root = elf_path.rsplit("/port/build/", 1)[0] + "/"
    return [line.replace(root, "") for line in out]


for thread in core.threads:
    state = "crashed" if thread.stop_reason else "waiting" if thread.status == 8 else f"status {thread.status}"
    print(f"=== {thread.name} ({state})")
    candidates = []
    for value in [thread.pc, thread.regs.gpr[14]]:
        candidates.append(value)
    sp = thread.regs.gpr[13]
    for i in range(int(sys.argv[4]) if len(sys.argv) > 4 else 8192):
        data = core.read_vaddr(sp + 4 * i, 4)
        if not data or len(data) < 4:
            break
        value = u32(data, 0)
        if value & 1:
            candidates.append(value)
    linked = []
    for value in candidates:
        offset = (value & ~1) - run_base
        if 0 <= offset < text_size:
            linked.append(link_base + offset - (1 if value & 1 else 0))
    for line in names(linked[:48]):
        if not line.startswith("??"):
            print("   ", line)
    print()
