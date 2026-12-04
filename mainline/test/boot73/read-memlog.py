#!/usr/bin/env python3
"""Reads the log the mainline test boot left in RAM (boot73/init): three copies of
"TETRISLOG <length>\\n<log>", 1 MiB apart, as dumped by the vendor kernel through memlog.ko
(size=0x300000). Bits flip while the phone resets, so each byte is a bitwise majority vote.
    read-memlog.py <dump> [out]"""
import sys

COPY = 0x100000
d = open(sys.argv[1], "rb").read()
c = [d[i * COPY:(i + 1) * COPY] for i in range(3)]
v = bytes((a & b) | (a & e) | (b & e) for a, b, e in zip(*c))
if not v.startswith(b"TETRISLOG "):
    sys.exit(f"no log: {v[:16]!r}")
n = int(v[10:18])
text = v[19:19 + n].decode("utf-8", "replace")
out = sys.argv[2] if len(sys.argv) > 2 else None
if out:
    open(out, "w").write(text)
else:
    sys.stdout.write(text)
