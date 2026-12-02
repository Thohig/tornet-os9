#!/usr/bin/env python3
"""Gör en Disk Copy 4.2-avbild (.dsk) av en rå HFS-diskett på 1440 kB.

    python3 tools/diskcopy42.py rå.dsk Tornet.dsk [skivnamn]

Disk Copy 6.3 i Mac OS 9 monterar bara sina egna format (NDIF och Disk Copy 4.2),
inte en rå HFS-skiva. Disk Copy 4.2 är den råa disketten med ett huvud på 84 byte:
namnet (Pascal-sträng, 64 byte), datastorlek, taggstorlek, kontrollsummor för data
och taggar, diskettformat (3 = 1440 kB MFM), formatbyte (0x22 = Mac, mer än 400 kB)
och 0x0100. Taggar finns inte på 1440 kB-disketter.
"""
import struct
import sys

STORLEK_1440 = 1440 * 1024


def kontrollsumma(data):
    summa = 0
    for (ord_,) in struct.iter_unpack('>H', data):
        summa = (summa + ord_) & 0xFFFFFFFF
        summa = (summa >> 1) | ((summa & 1) << 31)
    return summa


def avbild(data, namn):
    if len(data) != STORLEK_1440:
        sys.exit("skivan är %d byte, inte 1440 kB" % len(data))
    namn = namn.encode('mac_roman')[:63]
    huvud = struct.pack('>64sIIIIBBH', bytes((len(namn),)) + namn, len(data), 0,
                        kontrollsumma(data), 0, 3, 0x22, 0x0100)
    return huvud + data


def las(sokvag):
    """Kontrollerar en Disk Copy 4.2-avbild och ger tillbaka den råa skivan."""
    with open(sokvag, 'rb') as fil:
        allt = fil.read()
    dlen, tlen, dsum = struct.unpack('>III', allt[64:76])
    data = allt[84:84 + dlen]
    if allt[83] != 0 or allt[82] != 1 or len(data) != dlen or kontrollsumma(data) != dsum or tlen != 0:
        sys.exit("%s: inte en riktig Disk Copy 4.2-avbild" % sokvag)
    return data


if __name__ == '__main__':
    if len(sys.argv) not in (3, 4):
        sys.exit("användning: diskcopy42.py rå.dsk ut.dsk [skivnamn]")
    with open(sys.argv[1], 'rb') as fil:
        ra = fil.read()
    with open(sys.argv[2], 'wb') as fil:
        fil.write(avbild(ra, sys.argv[3] if len(sys.argv) == 4 else 'Tornet'))
