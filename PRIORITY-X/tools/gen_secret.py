#!/usr/bin/env python3
"""Print a random 16-byte key formatted for px_crypto.h (PX_SECRET)."""
import secrets
b = secrets.token_bytes(16)
print("static const uint8_t PX_SECRET[16] = {")
print("  " + ", ".join("0x%02X" % x for x in b[:8]) + ",")
print("  " + ", ".join("0x%02X" % x for x in b[8:]))
print("};")
