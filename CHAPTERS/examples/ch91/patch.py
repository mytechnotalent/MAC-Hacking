#!/usr/bin/env python3
# Patch the constructor: year = 2000 -> 2026 (mov w8, #0x7ea).
import sys

SITE = 0x62C          # file offset of 0x10000062c, inside Car::Car()
OLD = bytes.fromhex("08fa8052")   # mov w8, #0x7d0
NEW = bytes.fromhex("48fd8052")   # mov w8, #0x7ea

data = bytearray(open("constructors", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("constructors-patched", "wb").write(data)
print("patched 0x10000062c: 5280fa08 -> 5280fd48 (2000 -> 2026)")
