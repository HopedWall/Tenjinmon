#!/usr/bin/env python3
"""Disassembles functions of an XBE: xbedis.py <default.xbe> <address|name> [count] [--syms symbols.txt]

Addresses are image virtual addresses. A name is looked up in a "name = 0xaddr" file (XbSymbolDatabase CLI output or
the [symbols]/[data] tables of a config). Stops at the first ret when count is not given.
"""
import re
import struct
import sys

import capstone


class Xbe:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        u = lambda o: struct.unpack_from('<I', self.d, o)[0]
        self.base = u(0x104)
        self.sections = []
        n, sec = u(0x11C), u(0x120) - self.base
        for i in range(n):
            fl, va, vs, ra, rs, nm = struct.unpack_from('<IIIIII', self.d, sec + i * 0x38)
            name = self.d[nm - self.base:nm - self.base + 16].split(b'\0')[0].decode()
            self.sections.append((name, va, vs, ra, rs))

    def read(self, va, n):
        for name, sva, vs, ra, rs in self.sections:
            if sva <= va < sva + vs:
                off = va - sva
                b = self.d[ra + off:ra + min(off + n, rs)]
                return b + bytes(max(0, min(n, vs - off) - len(b)))
        return b''

    def u32(self, va):
        return struct.unpack('<I', self.read(va, 4))[0]


def load_syms(path):
    syms = {}
    for line in open(path, encoding='utf-8', errors='replace'):
        m = re.match(r'\s*(\S+)\s*=\s*(0x[0-9a-fA-F]+)', line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


def main():
    args = [a for a in sys.argv[1:]]
    syms = {}
    if '--syms' in args:
        i = args.index('--syms')
        for p in args[i + 1].split(','):
            syms.update(load_syms(p))
        del args[i:i + 2]
    x = Xbe(args[0])
    names = {v: k for k, v in syms.items()}
    target = args[1]
    va = int(target, 16) if re.match(r'^(0x)?[0-9a-fA-F]+$', target) else None
    if va is None:
        hits = [v for k, v in syms.items() if k == target or k.endswith('__' + target)]
        if not hits:
            sys.exit('unknown name ' + target)
        va = hits[0]
    count = int(args[2]) if len(args) > 2 else None
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = x.read(va, 0x4000 if count is None else count * 16)
    n = 0
    for ins in md.disasm(code, va):
        note = ''
        for m in re.findall(r'0x[0-9a-f]+', ins.op_str):
            v = int(m, 16)
            if v in names:
                note += ' ; ' + names[v]
        print(f'{ins.address:08x}  {ins.bytes.hex():24s} {ins.mnemonic} {ins.op_str}{note}')
        n += 1
        if count is None and ins.mnemonic in ('ret', 'retn'):
            break
        if count is not None and n >= count:
            break


if __name__ == '__main__':
    main()
