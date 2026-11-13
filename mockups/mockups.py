#!/usr/bin/env python3
"""Four cryptic visual directions for Oneirophone, drawn with Ronin (same harness as art/make_art.py).
Writes mockups/<name>.lisp and mockups/<name>.png, plus mockups/sheet.png.   python3 mockups/mockups.py"""
import math, pathlib, random, subprocess, sys
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'art'))
import make_art as ma
from make_art import n, q, poly

W, H, S = 1200, 780, 2

def head(bg):
    return ['(clear)', f'(transform:scale {S} {S})', f'(fill (rect 0 0 {W} {H}) {q(bg)})']

def qc(c): return c if c.startswith('(') else q(c)

def txt(x, y, size, s, color, align='left', font='Menlo'):
    return f'(fill (text {n(x)} {n(y)} {size} {q(s)} {q(align)} {q(font)}) {qc(color)})'

def line(a, b, c, d, color, w=1):
    return f'(stroke (line {n(a)} {n(b)} {n(c)} {n(d)}) {qc(color)} {n(w)})'

def circ(x, y, r, color, w=1, fill=False):
    return f'(fill (circle {n(x)} {n(y)} {n(r)}) {qc(color)})' if fill else f'(stroke (circle {n(x)} {n(y)} {n(r)}) {qc(color)} {n(w)})'

def rgba(r, g, b, a): return f'(color {r} {g} {b} {n(a)})'

# ---------------------------------------------------------------- an invented cipher alphabet
GRID = [(gx, gy) for gy in range(4) for gx in range(3)]
def glyph_strokes(ch):
    h = (ord(ch.lower()) * 2654435761 + 977) & 0xffffffff
    segs = []
    for k in range(2 + (h >> 3) % 2):
        a = GRID[(h >> (5 + k * 7)) % 12]
        b = GRID[(h >> (9 + k * 5)) % 12]
        if a == b: b = GRID[(GRID.index(a) + 4) % 12]
        segs.append((a, b))
    dot = GRID[(h >> 21) % 12] if h & 0x40 else None
    ring = bool(h & 0x200)
    return segs, dot, ring

def cipher(word, x, y, s, color, w=1.0):
    """word in glyphs; s = cell width; baseline y"""
    out = []
    cx = x
    for ch in word:
        if ch == ' ': cx += s * 0.8; continue
        segs, dot, ring = glyph_strokes(ch)
        sx, sy = s * 0.4, s * 0.38
        for (ax, ay), (bx, by) in segs:
            out.append(line(cx + ax * sx, y - 3 * sy + ay * sy, cx + bx * sx, y - 3 * sy + by * sy, color, w))
        if dot: out.append(circ(cx + dot[0] * sx, y - 3 * sy + dot[1] * sy, 0.9, color, fill=True))
        if ring: out.append(circ(cx + sx, y - 1.5 * sy, s * 0.22, color, w * 0.8))
        cx += s * 1.05
    return out

def roman(v):
    v = int(round(v))
    if v <= 0: return 'N'
    out = ''
    for val, sym in ((1000,'M'),(900,'CM'),(500,'D'),(400,'CD'),(100,'C'),(90,'XC'),(50,'L'),(40,'XL'),(10,'X'),(9,'IX'),(5,'V'),(4,'IV'),(1,'I')):
        while v >= val: out += sym; v -= val
    return out

CONTROLS_L = [('modus', 'DiffTone', 1), ('clavis', 'QDT', 2), ('quadratica', 400, 0.42), ('cubica', 1200, 0.66), ('tertia', 300, 0.5),
              ('primus', 1600, 0.6), ('secundus', 2000, 0.68), ('libra', 0, 1.0), ('dispersio', 35, 0.35), ('turba', 1, 0.0), ('errans', 0, 0.1), ('tremor', 0, 0.2)]
CONTROLS_R = [('dux', 0, 0.0), ('phantasma', 0, 0.0), ('pulsus', 100, 0.5), ('sonda', 30, 0.5), ('velum', 0, 0.0), ('ortus', 300, 0.3),
              ('occasus', 1200, 0.55), ('caverna', 15, 0.15), ('nebula', 0, 0.0), ('somnium', 60, 0.6), ('nox', 120, 0.3), ('vox', 6, 0.7)]

# ---------------------------------------------------------------- A  sigillum
def sigillum():
    BG, BONE, GOLD, RED, DIM = '#0b0a08', '#e8dfc8', '#c9a24a', '#a3262a', '#3a352c'
    s = ['; A · SIGILLVM — a grimoire of ear tones'] + head(BG)
    random.seed(3)
    # parchment specks
    for _ in range(500):
        s.append(circ(random.uniform(0, W), random.uniform(0, H), random.uniform(0.3, 1.0), rgba(232, 223, 200, random.uniform(0.03, 0.12)), fill=True))
    # border of glyphs
    s.append(f'(stroke (rect 14 14 {W-28} {H-28}) {q(DIM)} 1)')
    s.append(f'(stroke (rect 20 20 {W-40} {H-40}) {q(DIM)} 0.6)')
    word = 'quadraticacubicadifferentiaauristertiaprimussecundus'
    x = 34
    while x < W - 40:
        for c in word:
            if x > W - 40: break
            s += cipher(c, x, 34, 8, DIM, 0.8); s += cipher(c, x, H - 22, 8, DIM, 0.8); x += 11
    # the circle
    cx, cy = 600, 380
    for r, wd, col in ((262, 1.4, BONE), (254, 0.6, BONE), (218, 0.8, GOLD), (176, 0.6, BONE), (120, 0.8, GOLD), (64, 0.6, BONE)):
        s.append(circ(cx, cy, r, col, wd))
    # glyph ring between 218 and 254
    ring = 'eartoneswithinheadfsubtwominusfoneandtwofoneminusftwo'
    for i, c in enumerate(ring):
        a = i / len(ring) * 2 * math.pi - math.pi / 2
        x0, y0 = cx + 236 * math.cos(a), cy + 236 * math.sin(a)
        s.append('(transform:push)')
        s.append(f'(transform:move {n(x0)} {n(y0)})')
        s.append(f'(transform:rotate {n(a + math.pi/2)})')
        s += cipher(c, -4, 4, 9, BONE, 1.0)
        s.append('(transform:pop)')
    # heptagram: the seven modes
    pts = [(cx + 176 * math.cos(-math.pi/2 + k * 2 * math.pi / 7), cy + 176 * math.sin(-math.pi/2 + k * 2 * math.pi / 7)) for k in range(7)]
    star = [pts[(k * 3) % 7] for k in range(8)]
    s.append(f'(stroke {poly(star)} {q(GOLD)} 1.1)')
    for k, (x0, y0) in enumerate(pts):
        s.append(circ(x0, y0, 15, BG, fill=True)); s.append(circ(x0, y0, 15, GOLD if k == 0 else BONE, 1.2 if k == 0 else 0.7))
        s.append(txt(x0, y0 + 5, 13, ['I','II','III','IIII','V','VI','VII'][k], GOLD if k == 0 else BONE, 'center', 'Hoefler Text'))
    # primaries (gold) on outer ring, ear tones (red) within; chords between them
    prim = [(-0.25, 'MDC'), (0.35, 'MM')]
    pp = []
    for a, lab in prim:
        x0, y0 = cx + 254 * math.cos(a), cy + 254 * math.sin(a); pp.append((x0, y0))
        s.append(circ(x0, y0, 5, GOLD, fill=True)); s.append(txt(x0 + 12, y0 + 4, 12, lab, GOLD, 'left', 'Hoefler Text'))
    s.append(line(pp[0][0], pp[0][1], pp[1][0], pp[1][1], GOLD, 0.8))
    for a, r, lab, big in ((2.4, 64, 'CD', 7), (1.1, 120, 'MCC', 5), (3.6, 92, 'CCC', 3.5)):
        x0, y0 = cx + r * math.cos(a), cy + r * math.sin(a)
        s.append(line(pp[0][0], pp[0][1], x0, y0, rgba(163, 38, 42, 0.6), 0.6)); s.append(line(pp[1][0], pp[1][1], x0, y0, rgba(163, 38, 42, 0.6), 0.6))
        s.append(circ(x0, y0, big, RED, fill=True)); s.append(txt(x0, y0 - big - 6, 11, lab, RED, 'center', 'Hoefler Text'))
    # cochlear spiral at the centre
    sp = []
    for i in range(300):
        t = i / 299 * 2.6 * 2 * math.pi
        r = 46 * math.exp(-0.11 * t)
        sp.append((cx + r * math.cos(t), cy + r * math.sin(t)))
    s.append(f'(stroke {poly(sp)} {q(BONE)} 1)')
    s.append(circ(cx, cy, 2, RED, fill=True))
    # litanies
    def litany(items, x0, align_right=False):
        out = []
        y = 96
        for name, val, v in items:
            out += cipher(name, x0, y, 7.5, BONE, 0.9)
            out.append(txt(x0, y + 11, 7, name, DIM))
            bx = x0 + 120
            for k in range(13):
                xx = bx + k * 9
                on = k / 12 <= v
                out.append(f'(fill {poly([(xx, y-4), (xx+3, y-7), (xx+6, y-4), (xx+3, y-1)])} {q(GOLD if on else DIM)})')
            out.append(txt(x0 + 300, y, 13, roman(val) if isinstance(val, (int, float)) else '☿', BONE, 'right', 'Hoefler Text'))
            y += 46
        return out
    s += litany(CONTROLS_L, 40); s += litany(CONTROLS_R, 860)
    # the night: lunar phases
    for k in range(9):
        x0 = 330 + k * 68; y0 = 720
        s.append(circ(x0, y0, 11, BONE, 0.8))
        off = (k - 4) * 5.5
        s.append(circ(x0 + off, y0, 11, BG, fill=True) if k != 4 else circ(x0, y0, 11, BONE, fill=True))
        s.append(circ(x0, y0, 11, BONE, 0.8))
    s.append(line(330 + 3.4 * 68, 696, 330 + 3.4 * 68, 744, RED, 1))
    s += cipher('somnium', 520, 760, 9, GOLD, 1)
    s.append(txt(600, 64, 22, 'ONEIROPHONE', BONE, 'center', 'Hoefler Text'))
    s += cipher('oneirophone', 540, 82, 10, GOLD, 1)
    return '\n'.join(s)

# ---------------------------------------------------------------- B  monochordum (after Robert Fludd)
def monochordum():
    BG, INK, FAINT, RUB = '#17110a', '#dcc89c', '#5a4a30', '#b8452f'
    F = 'Hoefler Text'
    s = ['; B · MONOCHORDVM MVNDANVM AVRIS — after Robert Fludd'] + head(BG)
    random.seed(7)
    for _ in range(2500):   # engraved hatch noise
        x, y = random.uniform(0, W), random.uniform(0, H)
        s.append(line(x, y, x + 3, y - 1.2, rgba(220, 200, 156, 0.035), 0.6))
    s.append(f'(stroke (rect 18 18 {W-36} {H-36}) {q(INK)} 1.4)')
    s.append(f'(stroke (rect 25 25 {W-50} {H-50}) {q(INK)} 0.5)')
    s.append(txt(600, 62, 26, 'MONOCHORDVM  AVRIS  INTERNAE', INK, 'center', F))
    s.append(txt(600, 84, 12, 'in quo toni differentiales, qui in aere non sunt, ab aure ipsa generantur', FAINT, 'center', F))
    # the string, tuned by a hand from a cloud
    sx, top, bot = 600, 128, 650
    s.append(line(sx, top, sx, bot, INK, 1.4))
    for k in range(9):    # cloud
        a = k / 9 * math.pi
        s.append(f'(stroke (arc {n(sx - 60 + k * 15)} {top - 6} {14 + (k % 3) * 3} {n(math.pi)} {n(2*math.pi)}) {q(INK)} 1)')
    s.append(txt(sx, top - 26, 11, 'MANVS · TENSIO', FAINT, 'center', F))
    s.append(f'(stroke (rect {sx-14} {top+2} 28 12) {q(INK)} 1)')   # tuning peg
    # spheres along the string: ratios
    spheres = [(220, 'f₂ : f₁', '5 : 4', 'SESQVIQVARTA', 'MM : MDC'), (330, 'f₂ − f₁', 'CD', 'DIFFERENTIA QVADRATICA', 'G⁴'),
               (440, '2f₁ − f₂', 'MCC', 'DIFFERENTIA CVBICA', 'D⁶'), (548, 'f₁ + f₂ − f₃', 'CCC', 'TERTIA', 'D⁴')]
    for i, (y, a, b, c, d) in enumerate(spheres):
        r = 132 - i * 18
        s.append(f'(stroke (arc {sx} {y} {r} {n(math.pi*0.08)} {n(math.pi*0.92)}) {q(INK)} 0.9)')
        s.append(f'(stroke (arc {sx} {y} {r} {n(math.pi*1.08)} {n(math.pi*1.92)}) {q(FAINT)} 0.6)')
        s.append(txt(sx - r - 10, y + 4, 13, a, INK, 'right', F))
        s.append(txt(sx + r + 10, y + 4, 13, b, RUB if i else INK, 'left', F))
        s.append(txt(sx + r + 10, y + 18, 9, c, FAINT, 'left', F))
        s.append(circ(sx, y, 3, RUB if i else INK, fill=True))
    # the ear at the foot: concentric engraved spiral, labelled
    sp = []
    for i in range(500):
        t = i / 499 * 3.2 * 2 * math.pi
        r = 70 * math.exp(-0.085 * t)
        sp.append((sx + r * math.cos(t) * 1.15, 690 + r * math.sin(t) * 0.55))
    s.append(f'(stroke {poly(sp)} {q(INK)} 1)')
    s.append(txt(sx + 100, 696, 13, 'AVRIS  INTERNA', INK, 'left', F))
    s.append(txt(sx - 100, 696, 13, 'COCHLEA', INK, 'right', F))
    # graduated scales (controls) as engraved rulers
    def ruler(items, x0, title):
        out = [txt(x0, 130, 14, title, INK, 'left', F), line(x0, 138, x0 + 300, 138, INK, 0.8)]
        y = 168
        for name, val, v in items:
            out.append(txt(x0, y, 12, name.upper(), INK, 'left', F))
            out.append(line(x0 + 110, y - 4, x0 + 270, y - 4, INK, 0.7))
            for k in range(17):
                xx = x0 + 110 + k * 10
                out.append(line(xx, y - 4, xx, y - (8 if k % 4 == 0 else 6), INK, 0.6))
            xx = x0 + 110 + v * 160
            out.append(f'(fill {poly([(xx, y-5), (xx-4, y+3), (xx+4, y+3)])} {q(RUB)})')
            out.append(txt(x0 + 300, y, 11, roman(val) if isinstance(val, (int, float)) else str(val), FAINT, 'right', F))
            y += 40
        return out
    s += ruler(CONTROLS_L, 50, 'MACROCOSMVS · AER'); s += ruler(CONTROLS_R, 850, 'MICROCOSMVS · MENS')
    # somnium: a sleep-stage wheel in the corner
    for k, nm in enumerate(['VIGILIA', 'SOMNIVM', 'I', 'II', 'III']):
        a = -math.pi / 2 + k * 2 * math.pi / 5
        s.append(txt(1080 + 70 * math.cos(a), 680 + 70 * math.sin(a) + 4, 10, nm, RUB if k == 1 else INK, 'center', F))
    s.append(circ(1080, 680, 50, INK, 0.8)); s.append(circ(1080, 680, 30, FAINT, 0.6))
    s.append(line(1080, 680, 1080 + 46 * math.cos(-0.3), 680 + 46 * math.sin(-0.3), RUB, 1.2))
    s.append(txt(120, 690, 12, 'Ex A. Chechile, MMXX', FAINT, 'left', F))
    return '\n'.join(s)

# ---------------------------------------------------------------- C  numbers station
def station():
    BG, G, GD, GF, RED = '#020503', '#7dffa0', '#2f7a45', '#123020', '#ff4a3a'
    s = ['; C · STATION — ear tone transmission'] + head(BG)
    for y in range(0, H, 3):   # scanlines
        s.append(line(0, y, W, y, rgba(125, 255, 160, 0.025), 1))
    random.seed(11)
    s.append(txt(30, 40, 14, 'STN Ω-7  ::  EAR TONE TRANSMISSION  ::  0x4F4E4549', G))
    s.append(txt(1170, 40, 12, 'NIGHT 0004  T+02:41:13', GD, 'right'))
    s.append(line(30, 52, 1170, 52, GD, 1))
    # code groups column left
    y = 80
    for name, val, v in CONTROLS_L:
        code = ''.join(random.choice('0123456789') for _ in range(5))
        s.append(txt(30, y, 12, f'{code}', GD))
        s.append(txt(90, y, 12, f'{name[:4].upper()}', G))
        v_s = f'{val:>5}' if isinstance(val, (int, float)) else val[:5]
        s.append(txt(140, y, 12, v_s, G))
        bar = '▮' * int(v * 14) + '▯' * (14 - int(v * 14))
        s.append(txt(200, y, 10, bar, GD))
        y += 34
    y = 80
    for name, val, v in CONTROLS_R:
        code = ''.join(random.choice('0123456789ABCDEF') for _ in range(4))
        s.append(txt(890, y, 12, code, GD))
        s.append(txt(940, y, 12, name[:4].upper(), G))
        s.append(txt(1000, y, 12, f'{val:>5}', G))
        s.append(txt(1060, y, 10, '▮' * int(v * 10) + '▯' * (10 - int(v * 10)), GD))
        y += 34
    # radar ear
    cx, cy = 590, 330
    for r in range(40, 241, 40):
        s.append(circ(cx, cy, r, GF if r < 240 else GD, 1))
    for k in range(12):
        a = k * math.pi / 6
        s.append(line(cx, cy, cx + 240 * math.cos(a), cy + 240 * math.sin(a), GF, 0.8))
    for k in range(40):   # sweep fade
        a = -0.9 + k * 0.02
        s.append(line(cx, cy, cx + 240 * math.cos(a), cy + 240 * math.sin(a), rgba(125, 255, 160, 0.015 + k * 0.006), 2))
    for (a, r, lab, col) in ((-0.3, 200, 'P1 1600', G), (0.4, 222, 'P2 2000', G), (2.1, 70, 'D2 0400', RED), (1.0, 150, 'D3 1200', RED), (3.5, 110, 'D3 0800', GD)):
        x0, y0 = cx + r * math.cos(a), cy + r * math.sin(a)
        s.append(circ(x0, y0, 4, col, fill=True)); s.append(circ(x0, y0, 9, col, 0.6))
        s.append(txt(x0 + 12, y0 - 6, 10, lab, col))
    # ear outline drawn as dashed vector inside the radar
    pts = []
    for i in range(160):
        th = i / 159 * 2 * math.pi * 0.86 + math.pi + 0.6
        nr = 1 - 0.22 * max(0, math.sin(th))
        pts.append((cx + 120 * math.cos(th) * nr * 0.75, cy + 150 * math.sin(th)))
    for i in range(0, len(pts) - 1, 2):
        s.append(line(pts[i][0], pts[i][1], pts[i+1][0], pts[i+1][1], G, 1))
    s.append(txt(cx, cy + 258, 11, 'AURIS / PPI  ·  RANGE = PLACE ON MEMBRANE  ·  BEARING = PHASE', GD, 'center'))
    # cipher grid of 5-digit groups (the message)
    y0 = 620
    s.append(line(30, y0 - 20, 1170, y0 - 20, GD, 1))
    for row in range(5):
        for col in range(18):
            grp = ''.join(random.choice('0123456789') for _ in range(5))
            hot = random.random() < 0.06
            s.append(txt(30 + col * 64, y0 + row * 26, 13, grp, RED if hot else (G if random.random() < 0.3 else GD)))
    # punched tape night
    s.append(f'(stroke (rect 30 748 1140 22) {q(GD)} 1)')
    for k in range(70):
        x = 38 + k * 16.3
        s.append(circ(x, 759, 1.2, GD, fill=True))
        for b in (-1, 1):
            if random.random() < 0.5: s.append(circ(x, 759 + b * 6, 2.6, G, fill=True))
    return '\n'.join(s)

# ---------------------------------------------------------------- D  chladni
def chladni():
    BG, SAND, DIM, MARK = '#000000', '#f2efe6', '#3b3b3b', '#d94a2b'
    s = ['; D · CHLADNI — the sand settles into an ear'] + head(BG)
    random.seed(5)
    cx, cy, R = 600, 370, 300
    nn, mm = 4, 5           # 1600 / 2000 Hz over 400
    tilt = -0.22
    def inside(x, y):
        # ear outline: narrowed ellipse, tilted
        xr = (x - cx) * math.cos(-tilt) - (y - cy) * math.sin(-tilt)
        yr = (x - cx) * math.sin(-tilt) + (y - cy) * math.cos(-tilt)
        th = math.atan2(yr, xr)
        narrow = 1 - 0.22 * max(0, math.sin(th))
        rx, ry = R * 0.74 * narrow, R
        return (xr / rx) ** 2 + (yr / ry) ** 2 < 1
    count = 0
    while count < 9000:
        x, y = random.uniform(cx - R, cx + R), random.uniform(cy - R, cy + R)
        if not inside(x, y): continue
        u, v = (x - cx) / R, (y - cy) / R
        val = math.cos(nn * math.pi * u) * math.cos(mm * math.pi * v) - math.cos(mm * math.pi * u) * math.cos(nn * math.pi * v)
        if abs(val) < 0.07 or random.random() < 0.012:
            s.append(circ(x, y, random.uniform(0.35, 0.85), rgba(242, 239, 230, random.uniform(0.35, 0.95)), fill=True))
            count += 1
    # the opening (concha) as a void + spiral of sand
    for i in range(700):
        t = i / 699 * 2.4 * 2 * math.pi
        r = 38 * math.exp(-0.12 * t) + random.gauss(0, 0.8)
        s.append(circ(cx - 20 + r * math.cos(t), cy + 10 + r * math.sin(t), 0.6, SAND, fill=True))
    # marginalia: single glyph + number per control, in dotted columns
    marks = '☉☽☿♀♂♃♄⊕⊗⊙△▽'
    def column(items, x0):
        out = []
        y = 120
        for i, (name, val, v) in enumerate(items):
            out.append(txt(x0, y, 15, marks[i % len(marks)], SAND, 'left', 'Apple Symbols'))
            for k in range(20):
                out.append(circ(x0 + 30 + k * 9, y - 5, 1.6 if k / 19 <= v else 0.7, SAND if k / 19 <= v else DIM, fill=True))
            out.append(txt(x0 + 232, y, 10, str(val) if isinstance(val, (int, float)) else val[:3], DIM, 'right'))
            y += 46
        return out
    s += column(CONTROLS_L, 40); s += column(CONTROLS_R, 930)
    s.append(txt(600, 40, 11, '4 : 5', SAND, 'center'))
    s.append(txt(600, 56, 8, 'n = f₁ / 400   m = f₂ / 400', DIM, 'center'))
    for a, lab in ((-0.6, '400'), (0.5, '1200')):
        x0, y0 = cx + (R * 0.62) * math.cos(a), cy + (R * 0.9) * math.sin(a)
        s.append(circ(x0, y0, 3, MARK, fill=True)); s.append(txt(x0 + 8, y0 + 3, 9, lab, MARK))
    # night as a sand line
    for i in range(900):
        t = i / 899
        st = next(stage for tt, stage in reversed(ma.HYPNO) if tt <= t)
        y = 712 + [0, 8, 16, 24, 32][st] + random.gauss(0, 1.2)
        s.append(circ(300 + t * 600, y, 0.6, SAND if st != 1 else MARK, fill=True))
    return '\n'.join(s)

OPTIONS = [('A-sigillum', sigillum), ('B-monochordum', monochordum), ('C-station', station), ('D-chladni', chladni)]

if __name__ == '__main__':
    ma.OUT = HERE
    pick = sys.argv[1:] or [o[0] for o in OPTIONS]
    for name, fn in OPTIONS:
        if name not in pick: continue
        src = fn()
        (HERE / f'{name}.lisp').write_text(src + '\n')
        ma.render(name, src, W * S, H * S)
