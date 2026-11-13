#!/usr/bin/env python3
"""Oneirophone artwork, drawn with Ronin (Hundred Rabbits, github.com/hundredrabbits/Ronin).

This script writes the Ronin LISP plates to art/*.lisp, runs each one through Ronin's own interpreter
(third_party/ronin/index.html, loaded in headless Chrome), and saves the canvas to Source/art/*.png.
It also writes Source/Layout.h so the live JUCE drawing lines up with the plates.

Open any art/*.lisp in Ronin (File > Open, then Cmd+Enter) to see or edit the plate there.
Run:  python3 art/make_art.py
"""
import base64, math, pathlib, re, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
RONIN = ROOT / 'third_party' / 'ronin' / 'index.html'
OUT = ROOT / 'Source' / 'art'
LISP = ROOT / 'art'
CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
SCALE = 2                       # plates are rendered at 2x for retina screens
W, H = 1200, 780

# ------------------------------------------------------------------------------------------- palette
# a Ronin theme: black field, white ink, greys, teal (ear tones) and amber (acoustic primaries)
BG, HIGH, MED, LOW, FAINT = '#000000', '#ffffff', '#8a8a8a', '#4a4a4a', '#1e1e1e'
TEAL, AMBER = '#72dec2', '#ffb545'

# ------------------------------------------------------------------------------------------- layout
L = dict(
    title=(16, 10, 1168, 44),
    room=(16, 64, 340, 532),        # i.   left panel: acoustic primaries
    plate=(372, 64, 456, 532),      # ii.  the ear
    mind=(844, 64, 340, 532),       # iii. right panel: listening
    hypno=(16, 612, 812, 154),      # iv.  oneirology
    eeg=(844, 612, 340, 154),       # v.   eeg
)
# the ear: an abstract contour field (drawn live by the plug-in), centred in the plate
EAR_CX, EAR_CY, EAR_R = 604, 280, 150
SPEC = (388, 486, 424, 92)          # spectrum strip inside the plate (x, y, w, h)
SPEC_LO, SPEC_HI = 20.0, 12000.0
HYP = (96, 640, 716, 104)           # hypnogram plot
EEG = (896, 638, 276, 84)           # eeg traces

def greenwood(hz):
    return max(0.0, min(1.0, math.log10(max(hz, 20) / 165.4 + 0.88) / 2.1))

def spec_x(hz):
    x, y, w, h = SPEC
    return x + 34 + (w - 44) * math.log(hz / SPEC_LO) / math.log(SPEC_HI / SPEC_LO)

HYPNO = [(0.00,0),(0.03,2),(0.06,3),(0.10,4),(0.17,3),(0.20,4),(0.24,3),(0.27,1),(0.30,3),(0.34,4),(0.39,3),
         (0.44,1),(0.48,0),(0.49,2),(0.52,3),(0.58,4),(0.61,3),(0.65,1),(0.72,2),(0.75,3),(0.81,1),(0.90,3),
         (0.93,1),(0.985,0),(1.0,0)]
STAGE_ROW = {0: 0, 1: 1, 2: 2, 3: 3, 4: 4}      # wake, REM, N1, N2, N3 from top to bottom
STAGE_NAMES = ['wake', 'REM', 'N1', 'N2', 'N3']

def hyp_xy(t, stage):
    x, y, w, h = HYP
    return x + t * w, y + 8 + STAGE_ROW[stage] * (h - 16) / 4

# ------------------------------------------------------------------------------------------- lisp helpers
def n(v): return f'{v:.2f}'.rstrip('0').rstrip('.') if isinstance(v, float) else str(v)
def q(s): return '"' + s.replace('"', "'") + '"'
def poly(pts): return '(poly ' + ' '.join(f'(pos {n(a)} {n(b)})' for a, b in pts) + ')'
def text(x, y, size, s, color, align='left'):
    return f'(fill (text {n(x)} {n(y)} {size} {q(s)} {q(align)} "Menlo") {q(color)})'

def panel(name, sub, rect, accent):
    x, y, w, h = rect
    out = [f'(stroke (rect {x} {y} {w} {h}) {q(LOW)} 1)']
    for cx, cy in ((x, y), (x + w, y), (x, y + h), (x + w, y + h)):     # Ronin-style corner crosses
        out.append(f'(stroke (line {cx-5} {cy} {cx+5} {cy}) {q(HIGH)} 1)')
        out.append(f'(stroke (line {cx} {cy-5} {cx} {cy+5}) {q(HIGH)} 1)')
    out.append(f'(fill (circle {x+14} {y+16} 3) {q(accent)})')
    out.append(text(x + 24, y + 20, 11, name, HIGH))
    out.append(text(x + w - 12, y + 20, 10, sub, MED, 'right'))
    out.append(f'(stroke (line {x+10} {y+30} {x+w-10} {y+30}) {q(FAINT)} 1)')
    return out

# ------------------------------------------------------------------------------------------- plates
def plate_background():
    s = [f'; Oneirophone — background plate ({W}x{H}, drawn at {SCALE}x)',
         '; the ear, cognition and oneirology. Ronin LISP; Cmd+Enter to run.',
         '(clear)', f'(transform:scale {SCALE} {SCALE})',
         f'(fill (rect 0 0 {W} {H}) {q(BG)})',
         '; dotted ground, as on the Ronin surface',
         '(defn dots (y) (if (lt y ' + str(H) + ') ((defn row (x) (if (lt x ' + str(W) + ') ((fill (circle x y 0.6) "#262626") (row (add x 20))))) (row 10) (dots (add y 20)))))',
         '(dots 10)']

    # title bar
    x, y, w, h = L['title']
    s.append(text(x + 2, y + 27, 19, 'O N E I R O P H O N E', HIGH))
    s.append(text(x + 290, y + 20, 10, 'an instrument of difference tones', MED))
    s.append(text(x + 290, y + 34, 10, 'after a. chechile, practical applications of difference tones (2020)', LOW))
    s.append(f'(stroke (line {x} {y+h} {x+w} {y+h}) {q(LOW)} 1)')

    s += panel('i. the room', 'acoustic primaries', L['room'], AMBER)
    s += panel('ii. the ear', 'ear tones are made here', L['plate'], TEAL)
    s += panel('iii. the mind', 'listening', L['mind'], HIGH)
    s += panel('iv. oneirology', 'one night of sleep, compressed', L['hypno'], TEAL)
    s += panel('v. eeg', 'the dreamer', L['eeg'], AMBER)

    # ---- ii. the ear (the living ear itself is drawn by the plug-in; Ronin lays the ground)
    px, py, pw, ph = L['plate']
    s.append('; a few stars over the sleeper (procedural, seeded)')
    s.append(f'(defn star (i) (if (gt i 0) ((def sx (random {px+12} {px+pw-12})) (def sy (random {py+40} {py+120})) '
             f'(fill (circle sx sy (random 0.3 1.1)) (color 255 255 255 (random 0.1 0.6))) (star (sub i 1)))))')
    s.append('(star 46)')
    mx, my = px + 40, py + 62
    s.append(f'(fill (circle {mx} {my} 11) {q(HIGH)})')
    s.append(f'(fill (circle {mx+5} {my-3} 10) {q(BG)})')
    s.append('; listening rings, as Ronin guides')
    s.append(f'(defn ring (r) (if (lt r {EAR_R + 32}) ((stroke (circle {EAR_CX} {EAR_CY} r) (color 255 255 255 0.045) 1) (ring (add r 22)))))')
    s.append('(ring 22)')
    for k in range(24):
        a_ = k / 24 * 2 * math.pi
        r0, r1 = EAR_R + 30, EAR_R + 34 + (5 if k % 6 == 0 else 0)
        s.append(f'(stroke (line {n(EAR_CX + r0*math.cos(a_))} {n(EAR_CY + r0*math.sin(a_))} {n(EAR_CX + r1*math.cos(a_))} {n(EAR_CY + r1*math.sin(a_))}) {q(LOW)} 1)')

    # spectrum strip
    x, y, w, h = SPEC
    s.append(f'(stroke (rect {x} {y} {w} {h}) {q(FAINT)} 1)')
    mid = y + h / 2
    s.append(f'(stroke (line {x+34} {n(mid)} {x+w-10} {n(mid)}) {q(LOW)} 1)')
    s.append(text(x + 6, y + 18, 9, 'room', AMBER))
    s.append(text(x + 6, y + h - 10, 9, 'ear', TEAL))
    for hz in (50, 100, 200, 500, 1000, 2000, 5000, 10000):
        sx = spec_x(hz)
        s.append(f'(stroke (line {n(sx)} {n(mid-3)} {n(sx)} {n(mid+3)}) {q(MED)} 1)')
        lab = f'{hz//1000}k' if hz >= 1000 else str(hz)
        s.append(text(sx + 2, y + h - 2, 7, lab, LOW))

    # ---- iv. hypnogram
    x, y, w, h = HYP
    for i, nm in enumerate(STAGE_NAMES):
        yy = y + 8 + i * (h - 16) / 4
        s.append(text(x - 12, yy + 3, 9, nm, MED if nm != 'REM' else TEAL, 'right'))
        s.append(f'(stroke (line {x} {n(yy)} {x+w} {n(yy)}) {q(FAINT)} 1)')
    for k in range(9):
        xx = x + k * w / 8
        s.append(f'(stroke (line {n(xx)} {y+h-2} {n(xx)} {y+h+3}) {q(LOW)} 1)')
        s.append(text(xx, y + h + 13, 8, f'{k}h', LOW, 'center'))
    stair = []
    for i, (t, st) in enumerate(HYPNO):
        if i > 0:
            stair.append(hyp_xy(t, HYPNO[i-1][1]))
        stair.append(hyp_xy(t, st))
    s.append(f'(stroke {poly(stair)} {q(HIGH)} 1.2)')
    for i in range(len(HYPNO) - 1):
        t0, st = HYPNO[i]
        t1 = HYPNO[i + 1][0]
        if st == 1:
            a, b = hyp_xy(t0, 1), hyp_xy(t1, 1)
            s.append(f'(fill (rect {n(a[0])} {n(a[1]-3)} {n(b[0]-a[0])} 6) {q(TEAL)})')
    hx, hy, hw, hh = L['hypno']
    s.append(f'(fill (circle {hx+26} {hy+62} 9) {q(HIGH)})')
    s.append(f'(fill (circle {hx+30} {hy+59} 8) {q(BG)})')

    # ---- v. eeg labels
    x, y, w, h = EEG
    for i, (g, nm) in enumerate((('δ', 'delta'), ('θ', 'theta'), ('α', 'alpha'), ('β', 'beta'))):
        yy = y + 10 + i * h / 4
        s.append(text(x - 40, yy + 4, 11, g, HIGH))
        s.append(text(x - 28, yy + 4, 7, nm, LOW))
        s.append(f'(stroke (line {x} {n(yy)} {x+w} {n(yy)}) {q(FAINT)} 1)')
    return '\n'.join(s)


def plate_icon():
    """Icon: the ear as nested open contours, amber outside to teal inside, under a small moon."""
    stops = [(0.0, (255, 181, 69)), (0.28, (255, 111, 97)), (0.52, (232, 78, 160)), (0.76, (138, 108, 255)), (1.0, (114, 222, 194))]
    def col(u):
        for (a, ca), (b, cb) in zip(stops, stops[1:]):
            if u <= b:
                t = (u - a) / (b - a)
                return tuple(int(ca[i] + (cb[i] - ca[i]) * t) for i in range(3))
        return stops[-1][1]
    s = ['; Oneirophone icon: the ear as contour lines', '(clear)', f'(fill (rect 0 0 512 512) {q(BG)})']
    K = 22
    for k in range(K):
        u = k / (K - 1)
        sc = 1 - 0.9 * u
        twist = u * math.pi * 1.7
        gh = 0.95 * (1 - u) ** 1.6 + 0.06
        gap = math.pi + 0.35 + twist
        pts = []
        for i in range(181):
            th = gap + gh + (2 * math.pi - 2 * gh) * i / 180
            narrow = 1 - 0.22 * max(0.0, math.sin(th))
            rip = 0.02 * math.sin(7 * th + u * 5)
            x = 170 * 0.74 * sc * math.cos(th) * narrow * (1 + rip)
            y = 200 * sc * math.sin(th) * (1 + rip)
            t = -0.22
            pts.append((256 + x * math.cos(t) - y * math.sin(t), 270 + x * math.sin(t) + y * math.cos(t)))
        r, g, b = col(u)
        s.append(f'(stroke {poly(pts)} (color {r} {g} {b} 0.95) 4)')
    s.append(f'(fill (circle 256 270 7) {q(TEAL)})')
    s.append(f'(fill (circle 420 84 30) {q(HIGH)})')
    s.append(f'(fill (circle 434 74 27) {q(BG)})')
    return '\n'.join(s)

# ------------------------------------------------------------------------------------------- run Ronin
def render(name, src, w, h):
    html = RONIN.read_text()
    boot = re.search(r"\n\s*const client = new Client\(\)[\s\S]*?</script>", html)
    if not boot:
        sys.exit('could not find the Ronin boot block')
    js = ("\nconst client = new Client()\nclient.install(document.body)\n"
          "window.addEventListener('load', () => {\n"
          "  client.start()\n"
          "  let seed = 20200828; Math.random = () => { seed |= 0; seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed);"
          " t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296 }\n"
          f"  client.surface.resize({{x:0,y:0,w:{w},h:{h}}})\n"
          "  let err = ''\n"
          f"  try {{ client.lain.run('(' + {jsstr(src)} + ')') }} catch (e) {{ err = String(e) }}\n"
          "  const o = document.createElement('pre'); o.id = 'ronin-out'; o.textContent = err ? ('ERR ' + err) : client.surface.el.toDataURL('image/png'); document.body.appendChild(o)\n"
          "})\n</script>")
    html = html[:boot.start()] + js + html[boot.end():]
    with tempfile.TemporaryDirectory() as td:
        page = pathlib.Path(td) / 'ronin.html'
        page.write_text(html)
        r = subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--force-device-scale-factor=1',
                            f'--window-size={w + 420},{h + 80}', '--virtual-time-budget=4000', '--dump-dom', page.as_uri()],
                           capture_output=True, text=True, timeout=180)
    m = re.search(r'<pre id="ronin-out">([^<]*)</pre>', r.stdout)
    if not m:
        sys.exit(f'{name}: Ronin produced no output\n{r.stderr[-2000:]}')
    out = m.group(1)
    if out.startswith('ERR'):
        sys.exit(f'{name}: Ronin error: {out}')
    data = base64.b64decode(out.split(',', 1)[1])
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / f'{name}.png').write_bytes(data)
    print(f'{name}.png  {len(data)//1024} kB')

def jsstr(s):
    import json
    return json.dumps(s)

def write_layout():
    lines = ['// Generated by art/make_art.py — the geometry shared with the Ronin plates. Do not edit.', '#pragma once', '',
             'namespace layout', '{']
    for k, (x, y, w, h) in L.items():
        lines.append(f'    constexpr int {k}X = {x}, {k}Y = {y}, {k}W = {w}, {k}H = {h};')
    F = lambda v: f'{float(v)}f'
    lines += [f'    constexpr int width = {W}, height = {H};',
              f'    constexpr float earCx = {F(EAR_CX)}, earCy = {F(EAR_CY)}, earR = {F(EAR_R)};',
              f'    constexpr float specX = {F(SPEC[0])}, specY = {F(SPEC[1])}, specW = {F(SPEC[2])}, specH = {F(SPEC[3])}, specLo = {F(SPEC_LO)}, specHi = {F(SPEC_HI)};',
              f'    constexpr float hypX = {F(HYP[0])}, hypY = {F(HYP[1])}, hypW = {F(HYP[2])}, hypH = {F(HYP[3])};',
              f'    constexpr float waveX = {F(EEG[0])}, waveY = {F(EEG[1])}, waveW = {F(EEG[2])}, waveH = {F(EEG[3])};',
              '}', '']
    (ROOT / 'Source' / 'Layout.h').write_text('\n'.join(lines))

if __name__ == '__main__':
    LISP.mkdir(exist_ok=True)
    write_layout()
    for name, fn, w, h in (('background', plate_background, W * SCALE, H * SCALE), ('icon', plate_icon, 512, 512)):
        src = fn()
        (LISP / f'{name}.lisp').write_text(src + '\n')
        render(name, src, w, h)
