"""The machine of a Windows PE executable, for tools that must tell the 32-bit exe from the 64-bit
one (WIN64-003)."""
from pathlib import Path
import struct

I386 = 0x14C
AMD64 = 0x8664


def pe_machine(path):
    """PATH's PE machine field, or None when it is not a PE executable (a Linux build, say)."""
    with open(path, 'rb') as handle:
        header = handle.read(4096)
    if header[:2] != b'MZ' or len(header) < 0x40:
        return None
    pe = struct.unpack_from('<I', header, 0x3C)[0]
    if pe + 6 > len(header) or header[pe:pe+4] != b'PE\0\0':
        return None
    return struct.unpack_from('<H', header, pe+4)[0]
