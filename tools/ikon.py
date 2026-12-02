#!/usr/bin/env python3
"""Ritar Tornets programikon och skriver den som Rez-resurser.

    python3 tools/ikon.py            skriver src/mac/ikon.r och docs/ikon.png

Ikonen är förslag A: tornet i trekvart, sett snett nedifrån, med JS-ikonens
mörkblå krön, röda antennlampa och schaktet med hisskorgen. Den ritas för
hand i tre storlekar (48, 32 och 16 punkter) med bara färger ur Mac OS:s
systempalett (clut 8), med ljuset från övre vänstra hörnet.

Resurser (id 128): ich#/ich4/ich8, ICN#/icl4/icl8, ics#/ics4/ics8.
Bara standardbiblioteket behövs.
"""
import os
import struct
import zlib

ROT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# ------------------------------------------------------------------ paletter
# Systempaletten clut 8: kuben utan svart (0-214), rampen i rött, grönt,
# blått och grått (215-254) och svart sist (255).
KUB = [0xFF, 0xCC, 0x99, 0x66, 0x33, 0x00]
RAMP = [0xEE, 0xDD, 0xBB, 0xAA, 0x88, 0x77, 0x55, 0x44, 0x22, 0x11]
CLUT8 = [(r, g, b) for r in KUB for g in KUB for b in KUB][:-1]
CLUT8 += [(v, 0, 0) for v in RAMP] + [(0, v, 0) for v in RAMP]
CLUT8 += [(0, 0, v) for v in RAMP] + [(v, v, v) for v in RAMP] + [(0, 0, 0)]
assert len(CLUT8) == 256
INDEX8 = {rgb: i for i, rgb in enumerate(CLUT8)}

# Systempaletten clut 4.
CLUT4 = [(0xFF, 0xFF, 0xFF), (0xFF, 0xFF, 0x00), (0xFF, 0x66, 0x00), (0xDD, 0x00, 0x00),
         (0xFF, 0x00, 0x99), (0x33, 0x00, 0x99), (0x00, 0x00, 0xDD), (0x00, 0x99, 0xFF),
         (0x00, 0xBB, 0x00), (0x00, 0x66, 0x00), (0x66, 0x33, 0x00), (0x99, 0x66, 0x33),
         (0xBB, 0xBB, 0xBB), (0x88, 0x88, 0x88), (0x44, 0x44, 0x44), (0x00, 0x00, 0x00)]


def farg(h):
    t = ((h >> 16) & 255, (h >> 8) & 255, h & 255)
    assert t in INDEX8, hex(h)
    return t


F = {
    'ink': farg(0x000000), 'g6': farg(0x666666), 'g7': farg(0x777777), 'g8': farg(0x888888),
    'g9': farg(0x999999), 'gb': farg(0xBBBBBB), 'gc': farg(0xCCCCCC), 'ge': farg(0xEEEEEE),
    'navy': farg(0x000066), 'navyd': farg(0x000033), 'navyl': farg(0x333399),
    'shaft': farg(0x333366), 'shaftd': farg(0x222222), 'shaftl': farg(0x666699),
    'lit': farg(0xFFFF99), 'litd': farg(0xCCCC66), 'amber': farg(0xFFCC00), 'amberd': farg(0xCC9900),
    'glass': farg(0x99CCFF), 'glassd': farg(0x6699CC),
    'red': farg(0xFF0000), 'redl': farg(0xFF9999),
    'cream': farg(0xFFFFCC), 'tan': farg(0xCCCC99),
}


# ------------------------------------------------------------------ ritytan
class Yta:
    def __init__(s, n):
        s.n = n
        s.p = [[None] * n for _ in range(n)]

    def px(s, x, y, f):
        if 0 <= x < s.n and 0 <= y < s.n:
            s.p[y][x] = F[f]

    def get(s, x, y):
        if 0 <= x < s.n and 0 <= y < s.n:
            return s.p[y][x]
        return None

    def rect(s, x, y, w, h, f):
        for j in range(y, y + h):
            for i in range(x, x + w):
                s.px(i, j, f)

    def hl(s, x0, x1, y, f):
        for i in range(x0, x1 + 1):
            s.px(i, y, f)

    def vl(s, x, y0, y1, f):
        for j in range(y0, y1 + 1):
            s.px(x, j, f)

    def kontur(s):
        """Svart kontur på en punkt runt allt som är ritat."""
        nya = []
        for y in range(s.n):
            for x in range(s.n):
                if s.p[y][x] is None:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        if s.get(x + dx, y + dy) is not None:
                            nya.append((x, y))
                            break
        for x, y in nya:
            s.px(x, y, 'ink')


def tand(i, j, fro=0):
    """Ett fast mönster av tända och släckta fönster."""
    return (i * 73 + j * 151 + fro * 37) % 11 not in (2, 5, 8)


# ------------------------------------------------------------------ tornet
# Fasadens kolumner: O kant, F fasad, W fönster, M mittpost, S hisschaktet.
MATT = {
    48: dict(x0=13, front="OFWWMWWMSSSSMWWMWWO", sida="WWMWWFO", ytop=9, ch=6, ybot=45, ah=6, per=3, wh=2, korg=(24, 5)),
    32: dict(x0=9, front="OFWWMSSSMWWO", sida="WWMWO", ytop=6, ch=4, ybot=30, ah=4, per=3, wh=2, korg=(16, 4)),
    16: dict(x0=4, front="OWSSWO", sida="WO", ytop=4, ch=2, ybot=14, ah=2, per=2, wh=1, korg=(8, 2)),
}


def rita(n):
    m = MATT[n]
    y = Yta(n)
    x0, front, sida = m['x0'], m['front'], m['sida']
    fw = len(front)
    ytop, ch, ybot, per, wh = m['ytop'], m['ch'], m['ybot'], m['per'], m['wh']

    def fonster(rad_y, top):
        r = (rad_y - top - ch - 1) % per
        return rad_y > top + ch and r < wh and rad_y < ybot - 1

    # fasaden i ljus
    for i, k in enumerate(front):
        x = x0 + i
        for yy in range(ytop, ybot + 1):
            if yy < ytop + ch:
                f = 'navy'
            elif k == 'O':
                f = 'ge' if i == 0 else 'g9'
            elif k == 'S':
                f = 'shaft'
            elif k == 'F':
                f = 'ge'
            elif k == 'W' and fonster(yy, ytop):
                f = 'lit' if tand(i, (yy - ytop - ch - 1) // per) else 'glass'
            else:
                f = 'gc'
            y.px(x, yy, f)
    for i, k in enumerate(front):
        if k != 'O' and i % 2 == 1:
            y.px(x0 + i, ytop + ch // 2, 'amber')
    if ch >= 4:
        y.hl(x0 + 1, x0 + fw - 2, ytop, 'navyl')
    # hisskorgen i schaktet, med vajern ovanför
    s0 = x0 + front.index('S')
    s1 = x0 + front.rindex('S')
    ky, kh = m['korg']
    y.rect(s0, ky, s1 - s0 + 1, kh, 'cream')
    y.hl(s0, s1, ky, 'amber')
    if s1 - s0 >= 2:
        y.vl(s1, ky, ky + kh - 1, 'tan')
        y.vl((s0 + s1) // 2, ytop + ch, ky - 1, 'shaftl')
    y.hl(s0, s1, ky + kh, 'shaftd')

    # sidan i skugga; övre kanten sluttar ned mot gränden
    for i, k in enumerate(sida):
        x = x0 + fw + i
        top = ytop + (i + 1) // 2
        for yy in range(top, ybot + 1):
            if yy < top + ch:
                f = 'navyd'
            elif k == 'O':
                f = 'g7'
            elif k == 'W' and fonster(yy, ytop):
                f = 'litd' if tand(i + 20, (yy - ytop - ch - 1) // per) else 'glassd'
            elif k == 'W' or k == 'M':
                f = 'g9'
            else:
                f = 'g8'
            y.px(x, yy, f)
        if k != 'O' and i % 2 == 0:
            y.px(x, top + ch // 2, 'amberd')
    y.vl(x0 + fw - 1, ytop + ch, ybot, 'g6')

    # antennen med den röda lampan
    ax = x0 + fw // 2
    y.vl(ax, ytop - m['ah'], ytop - 1, 'g6')
    if n >= 48:
        y.vl(ax - 1, ytop - m['ah'], ytop - 1, 'gb')
        y.rect(ax - 1, ytop - m['ah'] - 2, 2, 2, 'red')
        y.px(ax - 1, ytop - m['ah'] - 2, 'redl')
    else:
        y.px(ax, ytop - m['ah'] - 1, 'red')
    y.kontur()
    return y


# ------------------------------------------------------------------ resurser
def narmast(rgb, pal):
    return min(range(len(pal)), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, pal[i])))


def bitar(yta, svart):
    """1 bit per punkt, rad för rad, mest signifikant bit först."""
    ut = bytearray()
    for j, rad in enumerate(yta.p):
        for b in range(0, yta.n, 8):
            v = 0
            for k in range(8):
                if svart(rad[b + k], b + k, j):
                    v |= 0x80 >> k
            ut.append(v)
    return bytes(ut)


def morkt(rgb, x, y):
    """Svartvita ikonen: konturen, krönet, schaktet och fönstren blir svarta,
    sidan i skugga rastreras."""
    if rgb is None:
        return False
    if rgb in (F['lit'], F['glass'], F['litd'], F['glassd']):
        return True
    if rgb in (F['g7'], F['g8'], F['g9']):
        return (x + y) % 2 == 0
    r, g, b = rgb
    return 0.299 * r + 0.587 * g + 0.114 * b < 0x70


def mask(yta):
    return bitar(yta, lambda rgb, x, y: rgb is not None)


def bild8(yta):
    return bytes(0 if rgb is None else INDEX8[rgb] for rad in yta.p for rgb in rad)


def bild4(yta):
    ut = bytearray()
    for rad in yta.p:
        for x in range(0, yta.n, 2):
            a, b = (0 if rgb is None else narmast(rgb, CLUT4) for rgb in rad[x:x + 2])
            ut.append(a << 4 | b)
    return bytes(ut)


def rez_data(typ, data, namn):
    rader = []
    for i in range(0, len(data), 16):
        bit = data[i:i + 16].hex().upper()
        rader.append('\t$"' + ' '.join(bit[j:j + 4] for j in range(0, len(bit), 4)) + '"')
    return "data '%s' (128, \"%s\", purgeable) {\n%s\n};\n" % (typ, namn, '\n'.join(rader))


def skriv_rez(ytor, sokvag):
    delar = ["/* Genererad av tools/ikon.py. Ändra inte för hand. */\n"]
    for n, (h, f4, f8) in ((48, ('ich#', 'ich4', 'ich8')), (32, ('ICN#', 'icl4', 'icl8')),
                           (16, ('ics#', 'ics4', 'ics8'))):
        y = ytor[n]
        delar.append(rez_data(h, bitar(y, morkt) + mask(y), "Tornet"))
        delar.append(rez_data(f4, bild4(y), "Tornet"))
        delar.append(rez_data(f8, bild8(y), "Tornet"))
    with open(sokvag, 'w', encoding='utf-8') as fil:
        fil.write('\n'.join(delar))


# ------------------------------------------------------------------ förhandsbild
def png(bredd, hojd, rgb_rader, sokvag):
    def bit(typ, data):
        return struct.pack('>I', len(data)) + typ + data + struct.pack('>I', zlib.crc32(typ + data) & 0xFFFFFFFF)
    raw = b''.join(b'\0' + bytes(c for px in rad for c in px) for rad in rgb_rader)
    with open(sokvag, 'wb') as fil:
        fil.write(b'\x89PNG\r\n\x1a\n')
        fil.write(bit(b'IHDR', struct.pack('>IIBBBBB', bredd, hojd, 8, 2, 0, 0, 0)))
        fil.write(bit(b'IDAT', zlib.compress(raw, 9)))
        fil.write(bit(b'IEND', b''))


def forhandsbild(ytor, sokvag):
    """48, 32 och 16 förstorade 4x och i 1:1, på skrivbordsgrått."""
    luft, skala = 12, 4
    bredd = luft + sum(n * skala + luft for n in (48, 32, 16)) + sum(n + luft for n in (48, 32, 16))
    hojd = 48 * skala + 2 * luft
    bild = [[(0xCC, 0xCC, 0xCC)] * bredd for _ in range(hojd)]
    x = luft
    for n in (48, 32, 16):
        for j in range(n * skala):
            for i in range(n * skala):
                rgb = ytor[n].p[j // skala][i // skala]
                if rgb is not None:
                    bild[luft + j][x + i] = rgb
        x += n * skala + luft
    for n in (48, 32, 16):
        for j in range(n):
            for i in range(n):
                rgb = ytor[n].p[j][i]
                if rgb is not None:
                    bild[hojd - luft - n + j][x + i] = rgb
        x += n + luft
    png(bredd, hojd, bild, sokvag)


if __name__ == '__main__':
    ytor = {n: rita(n) for n in (48, 32, 16)}
    skriv_rez(ytor, os.path.join(ROT, 'src', 'mac', 'ikon.r'))
    forhandsbild(ytor, os.path.join(ROT, 'docs', 'ikon.png'))
    print("skrev src/mac/ikon.r och docs/ikon.png")
