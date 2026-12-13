#!/usr/bin/env python3
# Invert the guard: reject positive deposits, accept negative ones.
# tbz w8, #0x1f -> tbnz w8, #0x1f (flip bit 24).
import sys

SITE = 0x580          # file offset of 0x100000580
OLD = bytes.fromhex("6801f836")   # tbz  w8, #0x1f, 0x1000005ac
NEW = bytes.fromhex("6801f837")   # tbnz w8, #0x1f, 0x1000005ac

data = bytearray(open("encapsulation", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("encapsulation-patched", "wb").write(data)
print("patched 0x100000580: 36f80168 -> 37f80168 (tbz -> tbnz)")
