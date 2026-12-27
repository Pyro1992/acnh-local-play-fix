#!/usr/bin/env python3
"""Local play fix for the main NSO of Animal Crossing: New Horizons - Switch 2 Edition 3.0.3.

Usage: patch.py <main> <patched main>        (compressed files need: pip install lz4)
"""
import hashlib, struct, sys

BUILD_ID = "66053ddda16a4631bbdbda7286ba7d72"
PATCHES = {  # text offset: (original, patched)
    0x1DDBFE0: (0x52800189, 0x52800109),  # mov w9, #12 -> #8              default lobby size and search limit
    0x788D98: (0xF2C0018A, 0xF2C0010A),   # movk x10, #12, lsl #32 -> #8   network setup: maximum players
}

def patch(data):
    d = bytearray(data)
    if d[:4] != b"NSO0":
        sys.exit("This is not an NSO file.")
    if d[0x40:0x50].hex() != BUILD_ID:
        sys.exit("Wrong game version: this fix is only for the Switch 2 Edition 3.0.3.")
    flags, (offset, _, size) = struct.unpack_from("<I", d, 0xC)[0], struct.unpack_from("<III", d, 0x10)
    if flags & 1:  # unpack all three segments, so that nothing has to be compressed again
        import lz4.block
        body, position = bytearray(), 0x1000
        head = bytearray(d[:0x100]) + bytes(0xF00)
        for i in range(3):
            o, _, n = struct.unpack_from("<III", d, 0x10 + 16 * i)
            packed = struct.unpack_from("<I", d, 0x60 + 4 * i)[0]
            raw = lz4.block.decompress(bytes(d[o:o + packed]), uncompressed_size=n) if flags >> i & 1 else d[o:o + n]
            struct.pack_into("<I", head, 0x10 + 16 * i, position + len(body))
            struct.pack_into("<I", head, 0x60 + 4 * i, n)
            body += raw + bytes(-len(raw) % 0x1000)
        struct.pack_into("<I", head, 0xC, flags & ~7)
        d, offset = head + body, 0x1000
    for address, (old, new) in PATCHES.items():
        found = struct.unpack_from("<I", d, offset + address)[0]
        if found not in (old, new):
            sys.exit(f"Unexpected code at {address:#x}: {found:#010x}")
        struct.pack_into("<I", d, offset + address, new)
    d[0xA0:0xC0] = hashlib.sha256(d[offset:offset + size]).digest()
    return bytes(d)

if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], "rb") as f:
        result = patch(f.read())
    with open(sys.argv[2], "wb") as f:
        f.write(result)
    print("Done, md5", hashlib.md5(result).hexdigest())
