#!/usr/bin/env python3
"""Gör en BinHex 4.0-fil (.hqx) av en MacBinary-fil.

    python3 tools/binhex.py build/Tornet.bin Tornet.hqx

BinHex är ren text och tål att skickas och laddas ner hur som helst, och
StuffIt Expander på Mac OS 9 packar upp den med typ, skapare, Finder-
flaggor och resursgren. Skriptet läser namnet, typen, skaparen, flaggorna
och båda grenarna ur MacBinary-huvudet, så att hasBundle (som
tools/bundleflagga.py sätter) följer med. Python 3 saknar numera modulen
binhex, och verktyget binhex i macOS går via filsystemet; det här skriptet
går att köra var som helst, även i ett Linux-bygge.
"""
import sys

ALFABET = b"!\"#$%&'()*+,-012345689@ABCDEFGHIJKLMNPQRSTUVXYZ[`abcdefhijklmpqr"
RAD = 64
RLE = 0x90
# flaggor som Finder sätter själv och som inte ska följa med till en annan Mac
FINDER_EGNA = 0x0100 | 0x0001  # hasBeenInited, isOnDesk


def crc16(data, crc=0):
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else crc << 1
            crc &= 0xFFFF
    return crc


def med_crc(data):
    crc = crc16(data)
    return data + bytes((crc >> 8, crc & 0xFF))


def las_macbinary(sokvag):
    with open(sokvag, 'rb') as fil:
        allt = fil.read()
    huvud = allt[:128]
    if len(huvud) < 128 or huvud[0] != 0 or crc16(huvud[:124]) != (huvud[124] << 8 | huvud[125]):
        sys.exit("%s: inte MacBinary II" % sokvag)
    namn = huvud[2:2 + huvud[1]]
    typ, skapare = huvud[65:69], huvud[69:73]
    flaggor = (huvud[73] << 8 | huvud[101]) & ~FINDER_EGNA
    dlen = int.from_bytes(huvud[83:87], 'big')
    rlen = int.from_bytes(huvud[87:91], 'big')
    extra = int.from_bytes(huvud[120:122], 'big')
    start = 128 + (extra + 127) // 128 * 128
    data = allt[start:start + dlen]
    rstart = start + (dlen + 127) // 128 * 128
    rsrc = allt[rstart:rstart + rlen]
    if len(data) != dlen or len(rsrc) != rlen:
        sys.exit("%s: grenarna är kortare än huvudet säger" % sokvag)
    return namn, typ, skapare, flaggor, data, rsrc


def rle90(data):
    ut = bytearray()
    i = 0
    while i < len(data):
        b = data[i]
        n = 1
        while i + n < len(data) and data[i + n] == b and n < 255:
            n += 1
        ut.append(b)
        if b == RLE:
            ut.append(0)
        if n >= 3:
            ut += bytes((RLE, n))
        else:
            n = 1
        i += n
    return bytes(ut)


def sexbitar(data):
    ut = bytearray()
    for i in range(0, len(data), 3):
        grupp = data[i:i + 3]
        tal = int.from_bytes(grupp + b'\0' * (3 - len(grupp)), 'big')
        for j in range(len(grupp) + 1):
            ut.append(ALFABET[(tal >> (18 - 6 * j)) & 0x3F])
    return bytes(ut)


def binhex(namn, typ, skapare, flaggor, data, rsrc):
    huvud = (bytes((len(namn),)) + namn + b'\0' + typ + skapare + flaggor.to_bytes(2, 'big')
             + len(data).to_bytes(4, 'big') + len(rsrc).to_bytes(4, 'big'))
    strom = med_crc(huvud) + med_crc(data) + med_crc(rsrc)
    tecken = b':' + sexbitar(rle90(strom)) + b':'
    rader = [tecken[i:i + RAD] for i in range(0, len(tecken), RAD)]
    return b'(This file must be converted with BinHex 4.0)\r\r' + b'\r'.join(rader) + b'\r'


def las_binhex(sokvag):
    """Avkodar en .hqx (för kontrollen i tools/paketera.sh); samma tupel som las_macbinary."""
    with open(sokvag, 'rb') as fil:
        text = fil.read()
    start = text.index(b'BinHex 4.0)')
    tecken = text[text.index(b':', start) + 1:text.rindex(b':')]
    tecken = bytes(t for t in tecken if t not in b'\r\n\t ')
    varde = {t: i for i, t in enumerate(ALFABET)}
    bitar = bytearray()
    for i in range(0, len(tecken), 4):
        grupp = tecken[i:i + 4]
        tal = 0
        for t in grupp:
            tal = tal << 6 | varde[t]
        tal <<= 6 * (4 - len(grupp))
        bitar += tal.to_bytes(3, 'big')[:len(grupp) - 1]
    strom = bytearray()
    i = 0
    while i < len(bitar):
        if bitar[i] == RLE:
            n = bitar[i + 1]
            if n == 0:
                strom.append(RLE)
            else:
                strom += bytes((strom[-1],)) * (n - 1)
            i += 2
        else:
            strom.append(bitar[i])
            i += 1

    def del_med_crc(pos, langd):
        bit = bytes(strom[pos:pos + langd + 2])
        if crc16(bit[:-2]) != (bit[-2] << 8 | bit[-1]):
            sys.exit("%s: fel CRC" % sokvag)
        return bit[:-2], pos + langd + 2

    nlen = strom[0]
    huvud, pos = del_med_crc(0, 1 + nlen + 1 + 4 + 4 + 2 + 4 + 4)
    namn = huvud[1:1 + nlen]
    h = huvud[2 + nlen:]
    dlen, rlen = int.from_bytes(h[10:14], 'big'), int.from_bytes(h[14:18], 'big')
    data, pos = del_med_crc(pos, dlen)
    rsrc, pos = del_med_crc(pos, rlen)
    return namn, h[0:4], h[4:8], int.from_bytes(h[8:10], 'big'), data, rsrc


def main(in_sokvag, ut_sokvag):
    with open(ut_sokvag, 'wb') as fil:
        fil.write(binhex(*las_macbinary(in_sokvag)))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit("användning: binhex.py fil.bin fil.hqx")
    main(sys.argv[1], sys.argv[2])
