#!/usr/bin/env python3
"""Gör skärmsläckarens inställningsfil "Tornet vakt prefs" som MacBinary, för prov innan panelen finns.

Formatet är VaktPrefs i src/mac/skarmslackare/vaktprefs.h (resursen 'TvPr' 128, version 1, big endian utan utfyllnad).

    tools/vaktprefs.py ut.bin [--vanta 300] [--horn 0,0,0,0] [--dimning 0] [--dimniva 30] [--undantag TVOD,...]

Hörnen är uppe vänster, uppe höger, nere vänster, nere höger: 0 = inget, 1 = starta nu, 2 = aldrig.
Skicka filen till Macen med: ssh -F ~/code/system9ssh/ssh_config utm 'cd "HD:System Folder:Preferences" && unbin - "Tornet vakt prefs"' < ut.bin
"""
import argparse
import struct


def crc16(d):
    c = 0
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) & 0xFFFF if c & 0x8000 else (c << 1) & 0xFFFF
    return c


def resursgren(typ, rid, data):
    """En resursgren med en enda resurs."""
    rdata = struct.pack('>I', len(data)) + data
    typlista = struct.pack('>H', 0) + typ + struct.pack('>HH', 0, 2 + 8)
    referens = struct.pack('>hhI', rid, -1, 0) + struct.pack('>I', 0)
    karta_kropp = typlista + referens
    karta = bytes(16) + struct.pack('>IHH', 0, 0, 0) + struct.pack('>HH', 28, 28 + len(karta_kropp)) + karta_kropp
    data_off, karta_off = 256, 256 + len(rdata)
    huvud = struct.pack('>IIII', data_off, karta_off, len(rdata), len(karta))
    karta = huvud + karta[16:]
    return huvud + bytes(256 - 16) + rdata + karta


def macbinary(namn, typ, skapare, rsrc):
    h = bytearray(128)
    nm = namn.encode('mac_roman')
    h[1] = len(nm)
    h[2:2 + len(nm)] = nm
    h[65:69] = typ
    h[69:73] = skapare
    h[87:91] = struct.pack('>I', len(rsrc))
    h[122] = h[123] = 129
    h[124:126] = struct.pack('>H', crc16(bytes(h[:124])))
    return bytes(h) + rsrc + bytes((-len(rsrc)) % 128)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('ut')
    a.add_argument('--vanta', type=int, default=300)
    a.add_argument('--horn', default='0,0,0,0')
    a.add_argument('--dimning', type=int, default=0)
    a.add_argument('--dimniva', type=int, default=30)
    a.add_argument('--undantag', default='TVOD')
    g = a.parse_args()
    horn = [int(x) for x in g.horn.split(',')]
    und = [x.encode('mac_roman') for x in g.undantag.split(',') if x][:8]
    if len(horn) != 4 or any(len(x) != 4 for x in und):
        a.error('fyra hörn, och skapare med fyra tecken')
    data = struct.pack('>hhl4Bhhhh', 1, 0, g.vanta, *horn, g.dimning, g.dimniva, len(und), 0)
    data += b''.join(und) + bytes(4 * (8 - len(und)))
    assert len(data) == 52
    open(g.ut, 'wb').write(macbinary('Tornet vakt prefs', b'pref', b'TrnP', resursgren(b'TvPr', 128, data)))


if __name__ == '__main__':
    main()
