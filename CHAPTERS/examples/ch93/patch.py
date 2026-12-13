#!/usr/bin/env python3
# Patch the destructor's message: "Close " -> "Purge ".
import sys

SITE = 0x1253         # file offset of 0x100001253 (__cstring)
OLD = b"Close "       # 436c6f736520
NEW = b"Purge "       # 507572676520

data = bytearray(open("destructors", "rb").read())
if data[SITE:SITE + 6] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 6].hex())
data[SITE:SITE + 6] = NEW
open("destructors-patched", "wb").write(data)
print('patched 0x100001253: "Close " -> "Purge "')
