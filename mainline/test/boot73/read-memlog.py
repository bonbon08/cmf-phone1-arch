#!/usr/bin/env python3
"""Reads the log the mainline test boot left in RAM, as dumped by the vendor kernel through
memlog.ko (size=0x400000):
  - the init's log (boot73/init): three copies of "TETRISLOG <length>\\n<log>", 1 MiB apart.
    Bits flip while the phone resets, so each byte is a bitwise majority vote.
  - the kernel's ramoops console in the 4th MiB (the shim points ramoops there): one copy,
    with the flipped bits, but there even when the kernel hung before the init.
    read-memlog.py <dump> [log out] [console out]"""
import struct
import sys

COPY = 0x100000
d = open(sys.argv[1], "rb").read()

if len(d) >= 4 * COPY and len(sys.argv) > 3:
    # struct persistent_ram_buffer: sig "DBGC", start, size, then the ring buffer
    r = d[3 * COPY:4 * COPY]
    sig, start, size = struct.unpack("<III", r[:12])
    data = r[12:]
    if sig != 0x43474244:
        print(f"ramoops: signature {sig:#x} (flipped bits?)", file=sys.stderr)
    if size > len(data) or start > len(data):   # flipped header: take what is not zero
        size, start = len(data.rstrip(b"\0")), len(data.rstrip(b"\0"))
    text = data[start:size] + data[:start] if size == len(data) else data[:size]
    open(sys.argv[3], "w").write(text.decode("utf-8", "replace"))

c = [d[i * COPY:(i + 1) * COPY] for i in range(3)]
v = bytes((a & b) | (a & e) | (b & e) for a, b, e in zip(*c))
if not v.startswith(b"TETRISLOG "):
    sys.exit(f"no init log: {v[:16]!r}")
n = int(v[10:18])
text = v[19:19 + n].decode("utf-8", "replace")
out = sys.argv[2] if len(sys.argv) > 2 else None
if out:
    open(out, "w").write(text)
else:
    sys.stdout.write(text)
