"""Bound stack along all direct call chains in the AVR LTO probe.

GCC AVR .su frames include the two-byte return address. Direct tail jumps
are charged as calls (conservative). Recursive parser/validator calls are
bounded by the verified source recursion limit plus the leaf frame.
Indirect calls to externally supplied I/O are outside the buffer-only
contract; internal string-iteration callbacks are included explicitly.
Unknown indirect calls/assembly stack changes fail rather than guessing.
"""
import bisect
import collections
import pathlib
import re
import sys

depth = int(sys.argv[1])
frames = collections.defaultdict(list)
for path in sys.argv[3:]:
    for line in pathlib.Path(path).read_text().splitlines():
        location, size, kind = line.split("\t")
        if kind != "static":
            raise SystemExit("Non-static stack frame: " + line)
        name = location.split(":")[-1]
        frames[name.split(".")[0]].append(int(size))

functions = {}
starts = {}
current = None
for line in pathlib.Path(sys.argv[2]).read_text().splitlines():
    header = re.fullmatch(r"([0-9a-f]+) <([^>]+)>:", line)
    if header:
        current = header[2]
        functions[current] = []
        starts[int(header[1], 16)] = current
    elif current and (ins := re.match(
        r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2}\s+)+\s*(\w+)\s*(.*)", line
    )):
        functions[current].append((int(ins[1], 16), ins[2], ins[3]))

addresses = sorted(starts)

def base(name):
    return name.split(".")[0]

# These functions' indirect sites select caller-owned reader callbacks only
# when the external-source flag is set. The probe is buffer-backed.
external_sites = {
    "can_read_bytes", "advance_bytes", "read_bytes_unchecked", "get_string_chunk",
    "iterate_string_chunks", "append_to_buffer",
}
callbacks = ("iterate_noop", "iterate_memcmp", "iterate_memcpy", "memcpy")

def outgoing(name):
    result = set()
    for address, op, args in functions[name]:
        if op in ("call", "rcall", "jmp", "rjmp"):
            match = re.search(r"0x([0-9a-f]+)\s+<", args)
            if not match:
                raise ValueError(f"Unresolved transfer: {name}: {address:x}: {op} {args}")
            dest = int(match[1], 16)
            target = starts[addresses[bisect.bisect_right(addresses, dest) - 1]]
            if target != name or dest in starts and op in ("call", "rcall"):
                result.add(target)
        elif op in ("icall", "eicall", "ijmp", "eijmp"):
            if name == "__tablejump2__":
                continue  # jump table stays inside its caller, no stack allocation
            if base(name) not in external_sites:
                raise ValueError(f"Unclassified indirect transfer in {name}: {address:x}")
            if base(name) == "iterate_string_chunks":
                # Includes internal string data/no-op/compare callbacks.
                result.update(n for n in functions if base(n) in callbacks)
    return result

def frame(name):
    if base(name) in frames:
        return max(frames[base(name)])
    # Linked assembly helpers do not have .su files. Accept only routines
    # that cannot allocate a frame: no pushes, calls-to-next, or SP writes.
    for address, op, args in functions[name]:
        if op == "push" or (op in ("out", "sts") and
                            re.match(r"(0x3[de]|0x005[de])\b", args)):
            raise ValueError(f"Unaccounted assembly stack use in {name}: {address:x}")
        if op == "rcall" and re.match(r"\.\+0\b", args):
            raise ValueError(f"Unaccounted assembly allocation in {name}")
    return 2  # conservative return-address charge, including for tail jumps

def bound(name, active):
    count = active.count(name)
    if count:
        if base(name) not in ("advance_recursive", "validate_value"):
            raise ValueError("Unexpected recursion: " + " -> ".join(active + [name]))
        if count >= depth + 1:
            return None
    local = frame(name)
    best = (0, [])
    for callee in sorted(outgoing(name)):
        child = bound(callee, active + [name])
        if child is not None and child[0] > best[0]:
            best = child
    return local + best[0], [name] + best[1]

for root in sorted(n for n in functions if n.startswith("probe_")):
    size, chain = bound(root, [])
    print(f"  {root:25s} {size:4d} bytes  {' -> '.join(base(n) for n in chain)}")
