#!/usr/bin/env python3
"""Sätter Finder-flaggan hasBundle i en MacBinary-fil från Retro68.

    python3 tools/bundleflagga.py build/Tornet.bin

Rez skriver Finder-flaggorna som noll, men utan hasBundle läser Finder
aldrig programmets BNDL, och då syns ingen egen ikon. Flaggan ligger i
huvudets byte 73 (den höga byten av fdFlags); därefter räknas huvudets
CRC (byte 124-125, MacBinary II) om. Skriptet kan köras flera gånger.
"""
import sys

HAS_BUNDLE = 0x20  # 0x2000 i fdFlags


def crc16(data):
    crc = 0
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else crc << 1
            crc &= 0xFFFF
    return crc


def main(sokvag):
    with open(sokvag, 'r+b') as fil:
        huvud = bytearray(fil.read(128))
        if len(huvud) < 128 or huvud[0] != 0 or crc16(huvud[:124]) != (huvud[124] << 8 | huvud[125]):
            sys.exit("%s: inte MacBinary II" % sokvag)
        huvud[73] |= HAS_BUNDLE
        crc = crc16(huvud[:124])
        huvud[124], huvud[125] = crc >> 8, crc & 0xFF
        fil.seek(0)
        fil.write(huvud)


if __name__ == '__main__':
    main(sys.argv[1])
