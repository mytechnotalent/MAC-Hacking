#!/usr/bin/env python3
# Patch Flyer::fly()'s string literal: "Flying" -> "Diving".
import sys

SITE = 0x1239         # file offset of 0x100001239 (__cstring)
OLD = b"Flying"
NEW = b"Diving"

data = bytearray(open("multiple", "rb").read())
if data[SITE:SITE + 6] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 6].hex())
data[SITE:SITE + 6] = NEW
open("multiple-patched", "wb").write(data)
print('patched 0x100001239: "Flying" -> "Diving"')
