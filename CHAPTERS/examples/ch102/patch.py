#!/usr/bin/env python3
# Patch the static call in main: Animal::speak -> Dog::speak.
# Old: bl 0x100000fec (imm26 = 0x2b7)
# New: bl 0x100000ff8 (imm26 = 0x2ba)
import sys

SITE = 0x510          # file offset of 0x100000510
OLD = bytes.fromhex("b7020094")   # bl 0x100000fec
NEW = bytes.fromhex("ba020094")   # bl 0x100000ff8

data = bytearray(open("polymorphism", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("polymorphism-patched", "wb").write(data)
print("patched 0x100000510: bl 0x100000fec -> bl 0x100000ff8")
