#!/usr/bin/env python3
"""Three plain, academic directions for Oneirophone (HTML + SVG, screenshotted by headless Chrome).
A thesis page · B technical drawing · C Max help patch.  python3 mockups/academic/make.py"""
import itertools, math, pathlib, subprocess

HERE = pathlib.Path(__file__).resolve().parent
CHROME = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
W, H = 1200, 780

# ------------------------------------------------------------------------------- the data (three-tone chord preset)
QDT, CDT, C3 = 300.0, 900.0, 450.0
f1 = QDT + CDT; f2 = f1 + QDT; f3 = f1 + f2 - C3
P = [f1, f2, f3]
SAL = {'f2-f1': .339, '2f1-f2': .337, 'f1+f2-f3': .305, 'f3-f2': .453, 'f3-f1': .256, '2f1-f3': .113, '2f2-f3': .146}
THRESH = 0.2294

def products():
    """quadratic and cubic terms of the power series, as in Ch. 2 (Fig. 2.1)."""
    out = {}
    names = ['f1', 'f2', 'f3']
    for order in (2, 3):
        for combo in itertools.product((-1, 0, 1, 2, 3, -2, -3), repeat=3):
            if sum(abs(c) for c in combo) != order: continue
            hz = sum(c * f for c, f in zip(combo, P))
            if hz <= 0: continue
            pos = [('' if c == 1 else str(c)) + names[i] for i, c in enumerate(combo) if c > 0]
            neg = [('' if c == -1 else str(-c)) + names[i] for i, c in enumerate(combo) if c < 0]
            lab = '+'.join(pos) + ''.join('-' + t for t in neg)
            key = round(hz, 1)
            if key not in out or order < out[key][1]: out[key] = (lab, order)
    return sorted(((hz, lab, o) for hz, (lab, o) in out.items()), key=lambda x: (x[2], x[0]))

PRODUCTS = products()
LOW = sorted([(hz, lab, o) for hz, lab, o in PRODUCTS if hz < f1], key=lambda x: x[0])

def note(hz):
    n = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
    m = 69 + 12 * math.log2(hz / 440); r = round(m); c = round((m - r) * 100)
    return f'{n[r % 12]}{r // 12 - 1}{c:+d}'

def heat(v):
    """white to dark red, as in Tables 3.5-3.8"""
    v = max(0.0, min(1.0, v))
    r = 255 - v * 70; g = 255 - v * 235; b = 255 - v * 225
    return f'rgb({r:.0f},{g:.0f},{b:.0f})'

def shoot(name, html):
    page = HERE / f'{name}.html'
    page.write_text(html)
    subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=2',
                    f'--window-size={W},{H}', f'--screenshot={HERE / (name + ".png")}', page.as_uri()], check=True, capture_output=True)
    print(name + '.png')

# ------------------------------------------------------------------------------- shared SVG plot helpers
def bar_plot(x, y, w, h, items, colours, ymax, label_fn, grid=6, font='Times New Roman', frame='#000'):
    s = [f'<g font-family="{font}">']
    s.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="none" stroke="{frame}" stroke-width="0.8"/>')
    for k in range(1, grid):
        yy = y + h - k * h / grid
        s.append(f'<line x1="{x}" y1="{yy:.1f}" x2="{x+w}" y2="{yy:.1f}" stroke="#bbb" stroke-width="0.5" stroke-dasharray="2 2"/>')
        s.append(f'<text x="{x-4}" y="{yy+3:.1f}" font-size="8" text-anchor="end">{ymax*k/grid:.0f}</text>')
    n = len(items); bw = (w - 8) / n
    for i, it in enumerate(items):
        v = it[0]; bh = h * min(1, v / ymax)
        bx = x + 4 + i * bw
        s.append(f'<rect x="{bx+0.6:.1f}" y="{y+h-bh:.1f}" width="{bw-1.2:.1f}" height="{bh:.1f}" fill="{colours(it)}" stroke="#000" stroke-width="0.3"/>')
        lab = label_fn(it)
        if lab:
            ty = y + h - bh - 4
            s.append(f'<g transform="translate({bx+bw/2:.1f},{ty:.1f}) rotate(-90)"><rect x="-1" y="-5" width="{len(lab)*4.1+4:.1f}" height="9" fill="#fff" stroke="#999" stroke-width="0.4"/>'
                     f'<text x="1" y="2" font-size="7">{lab}</text></g>')
    s.append('</g>')
    return '\n'.join(s)

# ------------------------------------------------------------------------------- A  thesis page
def thesis():
    css = """
    body{margin:0;width:1200px;height:780px;background:#fff;color:#000;font-family:'Times New Roman',Times,serif;overflow:hidden}
    .head{position:absolute;left:40px;right:40px;top:16px;display:flex;justify-content:space-between;font-size:12px;border-bottom:0.8px solid #000;padding-bottom:4px}
    .col{position:absolute;top:44px}
    h2{font-size:12.5px;font-weight:bold;margin:10px 0 5px;letter-spacing:.02em}
    table{border-collapse:collapse;font-size:11px;width:100%}
    td,th{border:0.6px solid #000;padding:2px 5px;text-align:left;height:15px}
    th{font-weight:bold;text-align:center;background:#fff}
    td.v{text-align:right;font-variant-numeric:tabular-nums;width:62px}
    td.s{font-style:italic;text-align:center;width:44px}
    tr.solved td{color:#555;font-style:italic}
    tr.sel td.v{outline:1.6px solid #000;outline-offset:-2px}
    .cap{font-style:italic;font-size:10px;line-height:1.3;margin:4px 0 8px}
    .radio{font-size:11px;line-height:1.55;columns:2}
    .foot{position:absolute;left:40px;right:40px;bottom:12px;display:flex;justify-content:space-between;font-size:10px;color:#333;border-top:0.6px solid #000;padding-top:3px}
    """
    def table(rows, caption, heatcol=True):
        r = ['<table><tr><th>Parameter</th><th>Sym.</th><th>Value</th><th>Unit</th></tr>']
        for name, sym, val, unit, v, cls in rows:
            bg = f' style="background:{heat(v)}"' if heatcol and v is not None else ''
            r.append(f'<tr class="{cls}"><td>{name}</td><td class="s">{sym}</td><td class="v"{bg}>{val}</td><td>{unit}</td></tr>')
        r.append('</table>')
        return '\n'.join(r) + f'<div class="cap">{caption}</div>'

    modes = ['DiffTone', 'f<sub>1</sub> ratio', 'f<sub>1</sub> half', 'f<sub>2</sub> half', 'Three-tone', 'DP spectrum', 'Scale VII']
    radio = '<div class="radio">' + ''.join(f'<div>{"&#9673;" if i == 4 else "&#9675;"} {i+1}. {m}</div>' for i, m in enumerate(modes)) + '</div>'
    t1 = table([('Quadratic difference tone', 'f<sub>Q</sub>', '300.0', 'Hz', .30, 'sel'),
                ('Cubic difference tone', 'f<sub>C</sub>', '900.0', 'Hz', .55, ''),
                ('Three-tone CDT f<sub>1</sub>+f<sub>2</sub>&minus;f<sub>3</sub>', 'f<sub>C2</sub>', '450.0', 'Hz', .40, ''),
                ('Primary 1 = f<sub>Q</sub> + f<sub>C</sub>', 'f<sub>1</sub>', f'{f1:.1f}', 'Hz', None, 'solved'),
                ('Primary 2 = f<sub>1</sub> + f<sub>Q</sub>', 'f<sub>2</sub>', f'{f2:.1f}', 'Hz', None, 'solved'),
                ('Primary 3 = f<sub>1</sub> + f<sub>2</sub> &minus; f<sub>C2</sub>', 'f<sub>3</sub>', f'{f3:.1f}', 'Hz', None, 'solved'),
                ('Ratio f<sub>2</sub>/f<sub>1</sub>', 'r', f'{f2/f1:.3f}', '&ndash;', None, 'solved'),
                ('Key sets', '&ndash;', 'f<sub>C2</sub>', '&ndash;', None, '')],
               'Table 1. Requested difference tones and the solved primaries (DiffTone_3t, Ch. 4). Italic rows are computed. Cell shading shows the setting within its range (low white, high dark red).')
    t2 = table([('Level f<sub>1</sub>', 'L<sub>1</sub>', '0.0', 'dB', 1, ''), ('Level f<sub>2</sub>', 'L<sub>2</sub>', '0.0', 'dB', 1, ''),
                ('Level f<sub>3</sub>', 'L<sub>3</sub>', '&minus;6.0', 'dB', .8, ''), ('Phase of f<sub>2</sub>', '&phi;<sub>2</sub>', '0', 'deg', 0, ''),
                ('Stereo spread', 's', '0.35', '&ndash;', .35, ''), ('Cluster / beating', 'n, &Delta;', '1 / 2.0', 'Hz', .1, ''),
                ('Drift', 'd', '0.00', '&ndash;', 0, ''), ('Tremor rate / depth', '', '3.0 / 0.00', 'Hz', .0, '')],
               'Table 2. Balance and motion of the primaries.')
    left = f'<div class="col" style="left:40px;width:360px"><h2>1&nbsp;&nbsp;PRIMARY TONES</h2>{radio}{t1}{t2}</div>'

    # centre: figures
    def colour(it):
        hz, lab, o = it
        return '#7b2d8e' if o == 1 else ('#e0261b' if o == 2 else '#1f3fe0')
    allbars = [(f, f'f{i+1}', 1) for i, f in enumerate(P)] + [p for p in PRODUCTS]
    allbars = [b for b in allbars if b[0] <= 4500]
    allbars = sorted([b for b in allbars if b[2] == 1], key=lambda b: b[0]) + sorted([b for b in allbars if b[2] == 2], key=lambda b: b[0]) + sorted([b for b in allbars if b[2] == 3], key=lambda b: b[0])
    fig1 = bar_plot(470 + 30, 110, 380, 190, allbars, colour, max(b[0] for b in allbars) * 1.25, lambda it: f'{{{it[1]}, {it[0]:.0f}}}' if it[0] > 0 else '')
    low = [(SAL.get(lab.replace('f1', 'f1'), 0.08), lab, hz) for hz, lab, o in LOW]
    fig2 = ['<g font-family="Times New Roman">']
    x0, y0, w0, h0 = 500, 410, 380, 150
    fig2.append(f'<rect x="{x0}" y="{y0}" width="{w0}" height="{h0}" fill="none" stroke="#000" stroke-width="0.8"/>')
    for k in range(1, 6):
        yy = y0 + h0 - k * h0 / 6
        fig2.append(f'<line x1="{x0}" y1="{yy:.1f}" x2="{x0+w0}" y2="{yy:.1f}" stroke="#bbb" stroke-width="0.5" stroke-dasharray="2 2"/><text x="{x0-4}" y="{yy+3:.1f}" font-size="8" text-anchor="end">{0.6*k/6:.1f}</text>')
    ty = y0 + h0 - THRESH / 0.6 * h0
    fig2.append(f'<line x1="{x0}" y1="{ty:.1f}" x2="{x0+w0}" y2="{ty:.1f}" stroke="#000" stroke-width="0.8" stroke-dasharray="5 3"/><text x="{x0+w0-3}" y="{ty-3:.1f}" font-size="8" text-anchor="end" font-style="italic">threshold 0.229</text>')
    bw = (w0 - 10) / len(low)
    for i, (sal, lab, hz) in enumerate(low):
        bh = sal / 0.6 * h0; bx = x0 + 5 + i * bw
        fig2.append(f'<rect x="{bx+4:.1f}" y="{y0+h0-bh:.1f}" width="{bw-8:.1f}" height="{bh:.1f}" fill="{"#000" if sal >= THRESH else "#fff"}" stroke="#000" stroke-width="0.8"/>')
        fig2.append(f'<text x="{bx+bw/2:.1f}" y="{y0+h0+11}" font-size="8.5" text-anchor="middle">{lab}</text><text x="{bx+bw/2:.1f}" y="{y0+h0+21}" font-size="8" text-anchor="middle">{hz:.0f} Hz &middot; {note(hz)}</text>')
        fig2.append(f'<g transform="translate({bx+bw/2:.1f},{y0+h0-bh-4:.1f})"><rect x="-17" y="-9" width="34" height="10" fill="#fff" stroke="#999" stroke-width="0.4"/><text y="-1" font-size="7.5" text-anchor="middle">{sal:.3f}</text></g>')
    fig2.append('</g>')
    centre = f'''
    <svg style="position:absolute;left:0;top:0" width="1200" height="780">{fig1}{''.join(fig2)}
      <text x="680" y="60" font-family="Times New Roman" font-size="12.5" font-weight="bold" text-anchor="middle">2&nbsp;&nbsp;DISTORTION PRODUCTS</text>
      <text x="500" y="316" font-family="Times New Roman" font-size="8" fill="#7b2d8e">&#9632; linear</text><text x="545" y="316" font-family="Times New Roman" font-size="8" fill="#e0261b">&#9632; quadratic</text><text x="605" y="316" font-family="Times New Roman" font-size="8" fill="#1f3fe0">&#9632; cubic</text>
    </svg>
    <div class="cap" style="position:absolute;left:470px;top:322px;width:420px">Figure 1. All distortion products of the current primaries {f1:.0f}, {f2:.0f} and {f3:.0f} Hz, from the power series (Ch. 2). Purple: linear terms; red: quadratic; blue: cubic. Frequency in Hz at the top of each bar.</div>
    <div class="cap" style="position:absolute;left:470px;top:590px;width:420px">Figure 2. Products below the lowest primary, the ones heard as ear tones, with the mean discrimination index of their class (Table 3.4). Filled bars lie above the detection threshold of 0.229; values update as the primaries change.</div>'''

    # right column
    t3 = table([('Guide tone', 'G', 'off', 'dB', 0, ''), ('Phantom (simulation)', 'Ph', 'off', 'dB', 0, ''),
                ('Pulsation / period', 'T', 'off / 100', 'ms', .2, ''), ('Probe level', 'L<sub>p</sub>', '&minus;30.0', 'dB', .5, ''),
                ('Masking noise', 'N', 'off', 'dB', 0, ''), ('Noise band', '', '300&ndash;1500', 'Hz', .3, ''),
                ('Attack / release', 'A, R', '0.30 / 1.20', 's', .25, ''), ('Reverb / size', '', '0.15 / 0.85', '&ndash;', .15, ''),
                ('Delay mix / time', '', '0.00 / 300', 'ms', 0, ''), ('Output level', '', '&minus;6.0', 'dB', .8, '')],
               'Table 3. Listening aids, envelope and space.', True)
    # sleep plot
    pts = [(0,0),(0.03,2),(0.06,3),(0.10,4),(0.17,3),(0.20,4),(0.24,3),(0.27,1),(0.30,3),(0.34,4),(0.39,3),(0.44,1),(0.48,0),(0.49,2),(0.52,3),(0.58,4),(0.61,3),(0.65,1),(0.72,2),(0.75,3),(0.81,1),(0.90,3),(0.93,1),(0.985,0),(1.0,0)]
    sx, sy, sw, sh = 935, 470, 225, 70
    order = {0: 0, 1: 1, 2: 2, 3: 3, 4: 4}
    path = []
    for i, (t, st) in enumerate(pts):
        if i: path.append(f'{sx+t*sw:.1f},{sy+order[pts[i-1][1]]*sh/4:.1f}')
        path.append(f'{sx+t*sw:.1f},{sy+order[st]*sh/4:.1f}')
    sleep = f'''<svg style="position:absolute;left:0;top:0" width="1200" height="780"><g font-family="Times New Roman">
      <rect x="{sx}" y="{sy-4}" width="{sw}" height="{sh+8}" fill="none" stroke="#000" stroke-width="0.8"/>
      <polyline points="{' '.join(path)}" fill="none" stroke="#000" stroke-width="0.9"/>
      <line x1="{sx+0.37*sw}" y1="{sy-4}" x2="{sx+0.37*sw}" y2="{sy+sh+4}" stroke="#e0261b" stroke-width="1"/>
      {''.join(f'<text x="{sx-4}" y="{sy+k*sh/4+3:.1f}" font-size="8" text-anchor="end">{n}</text>' for k, n in enumerate(['Wake','REM','N1','N2','N3']))}
      {''.join(f'<text x="{sx+k*sw/4:.1f}" y="{sy+sh+15}" font-size="8" text-anchor="middle">{k*2}h</text>' for k in range(5))}
    </g></svg>'''
    right = f'''<div class="col" style="left:900px;width:260px"><h2>3&nbsp;&nbsp;LISTENING</h2>{t3}<h2 style="margin-top:2px">4&nbsp;&nbsp;SLEEP</h2>
      <table style="font-size:10.5px"><tr><th>Dreaming</th><th>Night</th><th>Stage</th><th>&delta; &theta; &alpha; &beta;</th></tr>
      <tr><td class="v" style="background:{heat(.6)}">0.60</td><td class="v">120 s</td><td style="text-align:center">N2</td><td style="text-align:center">.50 .50 .15 .20</td></tr></table>
      <div style="height:186px"></div>
      <div class="cap">Figure 3. Hypnogram of one compressed night. The red line is the present moment; the stage sets which band of the dream moves the sound.</div></div>'''
    head = '<div class="head"><span>ONEIROPHONE. An instrument of difference tones</span><span>Preset 4: Three-tone chord</span></div>'
    foot = '<div class="foot"><span>Equations, classes and indices after A. Chechile (2020). Click a value to type; drag it up or down to change it.</span><span>1</span></div>'
    return f'<!doctype html><html><head><meta charset="utf-8"><style>{css}</style></head><body>{head}{left}{centre}{right}{sleep}{foot}</body></html>'

# ------------------------------------------------------------------------------- B  technical drawing
def drawing():
    F = "'Arial Narrow','Helvetica Neue',sans-serif"
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="{F}">',
         '<defs><pattern id="g" width="10" height="10" patternUnits="userSpaceOnUse"><path d="M10 0H0V10" fill="none" stroke="#d8e0de" stroke-width="0.5"/></pattern>'
         '<pattern id="G" width="50" height="50" patternUnits="userSpaceOnUse"><path d="M50 0H0V50" fill="none" stroke="#c4d0cd" stroke-width="0.7"/></pattern>'
         '<marker id="a" viewBox="0 0 10 10" refX="10" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 1 10 5 0 9z" fill="#111"/></marker>'
         '<pattern id="hatch" width="5" height="5" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><line x1="0" y1="0" x2="0" y2="5" stroke="#111" stroke-width="0.6"/></pattern></defs>',
         f'<rect width="{W}" height="{H}" fill="#f3f1ea"/><rect width="{W}" height="{H}" fill="url(#g)"/><rect width="{W}" height="{H}" fill="url(#G)"/>',
         '<rect x="14" y="14" width="1172" height="752" fill="none" stroke="#111" stroke-width="1.6"/><rect x="20" y="20" width="1160" height="740" fill="none" stroke="#111" stroke-width="0.5"/>']
    # zone markers
    for i in range(8):
        x = 20 + i * 145; s.append(f'<text x="{x+72}" y="31" font-size="8" text-anchor="middle">{i+1}</text>')
    for i, c in enumerate('ABCDE'):
        s.append(f'<text x="27" y="{20+i*148+76}" font-size="8" text-anchor="middle">{c}</text>')
    # the monochord, elevation view
    x0, x1, y = 300, 900, 170
    s.append(f'<text x="{x0}" y="70" font-size="11" font-weight="bold">VIEW 1 &#8212; MONOCHORD, ELEVATION</text><text x="{x0}" y="83" font-size="8.5">string length L = 600 units; positions are frequency ratios of the primaries</text>')
    s.append(f'<rect x="{x0-20}" y="{y+8}" width="{x1-x0+40}" height="20" fill="url(#hatch)" stroke="#111" stroke-width="0.8"/>')
    s.append(f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="#111" stroke-width="1.4"/>')
    for bx in (x0, x1): s.append(f'<path d="M{bx-6} {y+8}L{bx} {y}L{bx+6} {y+8}z" fill="#111"/>')
    marks = [(f1, 'f1', 1200), (f2, 'f2', 1500), (f3, 'f3', 2250)]
    for k, (hz, lab, _) in enumerate(marks):
        bx = x0 + (x1 - x0) * (f1 / hz)
        s.append(f'<path d="M{bx-5} {y+8}L{bx} {y+1}L{bx+5} {y+8}z" fill="none" stroke="#111" stroke-width="0.8"/>')
        dy = y - 28 - k * 18
        s.append(f'<line x1="{x0}" y1="{dy}" x2="{bx}" y2="{dy}" stroke="#111" stroke-width="0.6" marker-start="url(#a)" marker-end="url(#a)"/>')
        s.append(f'<line x1="{bx}" y1="{y-2}" x2="{bx}" y2="{dy-4}" stroke="#111" stroke-width="0.4"/>')
        s.append(f'<rect x="{(x0+bx)/2-34}" y="{dy-7}" width="68" height="11" fill="#f3f1ea"/><text x="{(x0+bx)/2}" y="{dy+2}" font-size="9" text-anchor="middle">{lab} = {hz:.0f} Hz</text>')
    s.append(f'<line x1="{x0}" y1="{y-2}" x2="{x0}" y2="{y-80}" stroke="#111" stroke-width="0.4"/>')
    # differences as dimension chain below
    def bxf(hz): return x0 + (x1 - x0) * (f1 / hz)
    for lab, a, b, yy in (('f2 &#8722; f1 = 300', f1, f2, y + 52), ('f3 &#8722; f2 = 750', f2, f3, y + 52), ('2f1 &#8722; f2 = 900', f2, f1, y + 74)):
        xa, xb = bxf(a), bxf(b)
        s.append(f'<line x1="{xa}" y1="{yy}" x2="{xb}" y2="{yy}" stroke="#111" stroke-width="0.6" marker-start="url(#a)" marker-end="url(#a)"/>')
        for xx in (xa, xb): s.append(f'<line x1="{xx}" y1="{y+30}" x2="{xx}" y2="{yy+4}" stroke="#111" stroke-width="0.4"/>')
        s.append(f'<text x="{(xa+xb)/2}" y="{yy-3}" font-size="8.5" text-anchor="middle">{lab}</text>')
    # section A-A cochlea
    cx, cy = 600, 470
    s.append(f'<text x="{cx-150}" y="{cy-120}" font-size="11" font-weight="bold">SECTION A&#8211;A &#8212; COCHLEA (SCHEMATIC, 2.6 TURNS)</text>')
    pts = []
    for i in range(400):
        t = i / 399 * 2.6 * 2 * math.pi
        r = 105 * math.exp(-0.105 * t)
        pts.append(f'{cx + r*math.cos(t+0.5):.1f},{cy + r*math.sin(t+0.5)*0.8:.1f}')
    s.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="#111" stroke-width="1.2"/>')
    pts2 = []
    for i in range(400):
        t = i / 399 * 2.6 * 2 * math.pi
        r = 105 * math.exp(-0.105 * t) * 0.84
        pts2.append(f'{cx + r*math.cos(t+0.5):.1f},{cy + r*math.sin(t+0.5)*0.8:.1f}')
    s.append(f'<polyline points="{" ".join(pts2)}" fill="none" stroke="#111" stroke-width="0.5" stroke-dasharray="3 2"/>')
    s.append(f'<line x1="{cx-130}" y1="{cy}" x2="{cx+130}" y2="{cy}" stroke="#111" stroke-width="0.4" stroke-dasharray="12 3 2 3"/><line x1="{cx}" y1="{cy-100}" x2="{cx}" y2="{cy+100}" stroke="#111" stroke-width="0.4" stroke-dasharray="12 3 2 3"/>')
    def place(hz): return max(0.0, min(1.0, math.log10(hz / 165.4 + 0.88) / 2.1))
    def sp(pl):
        t = (1 - pl) * 2.6 * 2 * math.pi; r = 105 * math.exp(-0.105 * t)
        return cx + r * math.cos(t + 0.5), cy + r * math.sin(t + 0.5) * 0.8
    lead = [(f1, 'f1 1200', 1), (f2, 'f2 1500', 1), (f3, 'f3 2250', 1), (300, 'f2&#8722;f1 300', 2), (900, '2f1&#8722;f2 900', 2), (450, 'f1+f2&#8722;f3 450', 2), (750, 'f3&#8722;f2 750', 2)]
    for k, (hz, lab, kind) in enumerate(lead):
        px, py = sp(place(hz))
        tx = cx + (190 if k % 2 else -190); ty = cy - 90 + k * 30
        s.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="2.6" fill="{"#111" if kind == 1 else "#f3f1ea"}" stroke="#111" stroke-width="0.8"/>')
        s.append(f'<polyline points="{px:.1f},{py:.1f} {tx:.1f},{ty:.1f} {tx + (40 if tx > cx else -40):.1f},{ty:.1f}" fill="none" stroke="#111" stroke-width="0.5"/>')
        s.append(f'<text x="{tx + (44 if tx > cx else -44):.1f}" y="{ty+3:.1f}" font-size="9" text-anchor="{"start" if tx > cx else "end"}">{lab} Hz</text>')
    s.append(f'<text x="{cx}" y="{cy+118}" font-size="8.5" text-anchor="middle">&#9679; primary (in air)   &#9675; difference tone (generated in the ear)   place after Greenwood (1990)</text>')
    # callouts and parts list (left)
    params = [('QDT f2&#8722;f1', '300.0', 'Hz'), ('CDT 2f1&#8722;f2', '900.0', 'Hz'), ('CDT f1+f2&#8722;f3', '450.0', 'Hz'), ('Level f1 / f2 / f3', '0 / 0 / &#8722;6', 'dB'),
              ('Phase f2', '0', 'deg'), ('Spread', '0.35', ''), ('Cluster / beating', '1 / 2.0', 'Hz'), ('Drift', '0.00', ''), ('Tremor', '3.0 / 0.00', 'Hz'),
              ('Guide', 'off', 'dB'), ('Phantom', 'off', 'dB'), ('Pulsation / probe', 'off / &#8722;30', 'ms, dB'), ('Mask noise', 'off', 'dB'),
              ('Attack / release', '0.30 / 1.20', 's'), ('Reverb', '0.15', ''), ('Dreaming / night', '0.60 / 120', 's'), ('Output', '&#8722;6.0', 'dB')]
    lx, ly = 40, 60
    s.append(f'<text x="{lx}" y="{ly}" font-size="11" font-weight="bold">PARAMETER LIST</text>')
    s.append(f'<rect x="{lx}" y="{ly+6}" width="215" height="{(len(params)+1)*19}" fill="#f3f1ea" stroke="#111" stroke-width="0.8"/>')
    s.append(f'<text x="{lx+6}" y="{ly+19}" font-size="8.5" font-weight="bold">ITEM</text><text x="{lx+34}" y="{ly+19}" font-size="8.5" font-weight="bold">DESCRIPTION</text><text x="{lx+168}" y="{ly+19}" font-size="8.5" font-weight="bold" text-anchor="end">VALUE</text><text x="{lx+176}" y="{ly+19}" font-size="8.5" font-weight="bold">UNIT</text>')
    for i, (n_, v, u) in enumerate(params):
        yy = ly + 6 + (i + 1) * 19
        s.append(f'<line x1="{lx}" y1="{yy}" x2="{lx+215}" y2="{yy}" stroke="#111" stroke-width="0.4"/>')
        s.append(f'<circle cx="{lx+14}" cy="{yy+9.5}" r="7" fill="#f3f1ea" stroke="#111" stroke-width="0.7"/><text x="{lx+14}" y="{yy+12.5}" font-size="8" text-anchor="middle">{i+1}</text>')
        s.append(f'<text x="{lx+34}" y="{yy+13}" font-size="9">{n_}</text><text x="{lx+168}" y="{yy+13}" font-size="9" text-anchor="end" {"font-weight=&quot;bold&quot;" if i == 0 else ""}>{v}</text><text x="{lx+176}" y="{yy+13}" font-size="8.5">{u}</text>')
    for x in (lx + 28, lx + 172): s.append(f'<line x1="{x}" y1="{ly+6}" x2="{x}" y2="{ly+6+(len(params)+1)*19}" stroke="#111" stroke-width="0.4"/>')
    # balloons pointing into the drawing
    for i, (bx_, by_, tx_, ty_) in enumerate([(280, 120, bxf(f2) - 40, y - 28), (280, 248, bxf(f1) + 40, y + 74)]):
        s.append(f'<circle cx="{bx_}" cy="{by_}" r="8" fill="#f3f1ea" stroke="#111" stroke-width="0.8"/><text x="{bx_}" y="{by_+3}" font-size="8.5" text-anchor="middle">{i+1 if i == 0 else 2}</text><line x1="{bx_+8}" y1="{by_}" x2="{tx_}" y2="{ty_}" stroke="#111" stroke-width="0.4"/>')
    # spectrum graph (right)
    gx, gy, gw, gh = 950, 60, 210, 200
    s.append(f'<text x="{gx}" y="{gy}" font-size="11" font-weight="bold">GRAPH 1 &#8212; SPECTRUM</text>')
    s.append(f'<rect x="{gx}" y="{gy+8}" width="{gw}" height="{gh}" fill="none" stroke="#111" stroke-width="0.8"/>')
    for k in range(1, 5): s.append(f'<line x1="{gx}" y1="{gy+8+k*gh/5}" x2="{gx+gw}" y2="{gy+8+k*gh/5}" stroke="#999" stroke-width="0.3"/>')
    def lx_(hz): return gx + gw * math.log(hz / 100) / math.log(30)
    for hz in (100, 300, 1000, 3000): s.append(f'<text x="{lx_(hz):.1f}" y="{gy+gh+20}" font-size="8" text-anchor="middle">{hz}</text><line x1="{lx_(hz):.1f}" y1="{gy+8+gh}" x2="{lx_(hz):.1f}" y2="{gy+gh+12}" stroke="#111" stroke-width="0.5"/>')
    for hz in P: s.append(f'<line x1="{lx_(hz):.1f}" y1="{gy+8+gh}" x2="{lx_(hz):.1f}" y2="{gy+30}" stroke="#111" stroke-width="2"/>')
    for hz, lab, o in LOW:
        sal = SAL.get(lab, .08); hh = sal / 0.6 * (gh - 30)
        s.append(f'<line x1="{lx_(hz):.1f}" y1="{gy+8+gh}" x2="{lx_(hz):.1f}" y2="{gy+8+gh-hh:.1f}" stroke="#111" stroke-width="1" stroke-dasharray="3 2"/><circle cx="{lx_(hz):.1f}" cy="{gy+8+gh-hh:.1f}" r="2" fill="#f3f1ea" stroke="#111" stroke-width="0.7"/>')
    s.append(f'<text x="{gx+gw/2}" y="{gy+gh+32}" font-size="8" text-anchor="middle">Hz (log). Solid: primaries. Dashed: ear tones, height = discrimination index</text>')
    # night graph (right)
    hy = 330
    s.append(f'<text x="{gx}" y="{hy}" font-size="11" font-weight="bold">GRAPH 2 &#8212; NIGHT</text><rect x="{gx}" y="{hy+8}" width="{gw}" height="80" fill="none" stroke="#111" stroke-width="0.8"/>')
    hp = [(0,0),(0.03,2),(0.06,3),(0.10,4),(0.17,3),(0.20,4),(0.24,3),(0.27,1),(0.30,3),(0.34,4),(0.39,3),(0.44,1),(0.48,0),(0.49,2),(0.52,3),(0.58,4),(0.61,3),(0.65,1),(0.72,2),(0.75,3),(0.81,1),(0.90,3),(0.93,1),(0.985,0),(1,0)]
    pp = []
    for i, (t, st) in enumerate(hp):
        if i: pp.append(f'{gx+t*gw:.1f},{hy+14+hp[i-1][1]*17:.1f}')
        pp.append(f'{gx+t*gw:.1f},{hy+14+st*17:.1f}')
    s.append(f'<polyline points="{" ".join(pp)}" fill="none" stroke="#111" stroke-width="0.9"/><line x1="{gx+0.37*gw}" y1="{hy+8}" x2="{gx+0.37*gw}" y2="{hy+88}" stroke="#111" stroke-width="1.4"/>')
    for k, n_ in enumerate(['W', 'REM', 'N1', 'N2', 'N3']): s.append(f'<text x="{gx-4}" y="{hy+17+k*17}" font-size="7.5" text-anchor="end">{n_}</text>')
    # mode selector as a revision table (right)
    my = 455
    s.append(f'<text x="{gx}" y="{my}" font-size="11" font-weight="bold">MODE</text>')
    for i, m in enumerate(['1  DIFFTONE', '2  F1 RATIO', '3  F1 HALF', '4  F2 HALF', '5  THREE-TONE', '6  DP SPECTRUM', '7  SCALE VII']):
        yy = my + 8 + i * 16
        s.append(f'<rect x="{gx}" y="{yy}" width="{gw}" height="16" fill="{"#111" if i == 4 else "none"}" stroke="#111" stroke-width="0.5"/><text x="{gx+6}" y="{yy+11.5}" font-size="9" fill="{"#f3f1ea" if i == 4 else "#111"}">{m}</text>')
    # title block
    tb = (850, 640, 330, 112)
    x, y_, w, h = tb
    s.append(f'<rect x="{x}" y="{y_}" width="{w}" height="{h}" fill="#f3f1ea" stroke="#111" stroke-width="1.2"/>')
    for yy in (y_ + 30, y_ + 57, y_ + 84): s.append(f'<line x1="{x}" y1="{yy}" x2="{x+w}" y2="{yy}" stroke="#111" stroke-width="0.6"/>')
    s.append(f'<line x1="{x+165}" y1="{y_+30}" x2="{x+165}" y2="{y_+h}" stroke="#111" stroke-width="0.6"/>')
    s.append(f'<text x="{x+8}" y="{y_+21}" font-size="16" font-weight="bold" letter-spacing="1">ONEIROPHONE</text><text x="{x+w-8}" y="{y_+21}" font-size="8.5" text-anchor="end">DIFFERENCE TONE INSTRUMENT</text>')
    for (tx, ty, a, b) in ((x+8, y_+41, 'PRESET', '4  THREE-TONE CHORD'), (x+173, y_+41, 'SOURCE', 'CHECHILE 2020, CH. 2&#8211;5'),
                           (x+8, y_+68, 'SCALE', 'NTS'), (x+173, y_+68, 'SHEET', '1 / 1'), (x+8, y_+95, 'VOICES', '1 SOUNDING'), (x+173, y_+95, 'REV', 'v1.0')):
        s.append(f'<text x="{tx}" y="{ty}" font-size="6.5">{a}</text><text x="{tx}" y="{ty+10}" font-size="9.5" font-weight="bold">{b}</text>')
    s.append('<text x="40" y="752" font-size="8">NOTES: 1. Drag a value in the parameter list, or a dimension in View 1, to change it.  2. Ear tones are not present in air; Section A&#8211;A shows where they arise.</text>')
    s.append('</svg>')
    return '<!doctype html><html><head><meta charset="utf-8"><style>body{margin:0;overflow:hidden}</style></head><body>' + '\n'.join(s) + '</body></html>'

# ------------------------------------------------------------------------------- C  Max help patch
def patch():
    F = "Arial,'Helvetica Neue',sans-serif"
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="{F}">', f'<rect width="{W}" height="{H}" fill="#cbcbcb"/>']
    s.append('<rect x="0" y="0" width="1200" height="26" fill="#3c3c3c"/><circle cx="16" cy="13" r="5" fill="#ec5f57"/><circle cx="32" cy="13" r="5" fill="#f4bd4f"/><circle cx="48" cy="13" r="5" fill="#61c454"/>'
             '<text x="600" y="17" font-size="11.5" fill="#e6e6e6" text-anchor="middle">oneirophone~.maxhelp</text>')
    def obj(x, y, w, txt, kind='obj', ins=2, outs=2):
        fill = {'obj': '#3a3a3a', 'num': '#2b2b2b', 'msg': '#5b5b5b', 'big': '#3a3a3a'}[kind]
        out = [f'<rect x="{x}" y="{y}" width="{w}" height="20" rx="{4 if kind == "msg" else 2}" fill="{fill}" stroke="#1e1e1e" stroke-width="1"/>']
        if kind == 'num': out.append(f'<path d="M{x+3} {y+5}L{x+8} {y+10}L{x+3} {y+15}z" fill="#9ad1ff"/>')
        out.append(f'<text x="{x + (12 if kind == "num" else 5)}" y="{y+14}" font-size="11" fill="#eaeaea">{txt}</text>')
        for k in range(ins): out.append(f'<rect x="{x + 2 + k*(w-10)/max(1, ins-1):.1f}" y="{y}" width="6" height="2" fill="#bdbdbd"/>')
        for k in range(outs): out.append(f'<rect x="{x + 2 + k*(w-10)/max(1, outs-1):.1f}" y="{y+18}" width="6" height="2" fill="#bdbdbd"/>')
        return ''.join(out)
    def cord(x1, y1, x2, y2, sig=False):
        if sig: return f'<path d="M{x1} {y1}C{x1} {y1+30} {x2} {y2-30} {x2} {y2}" fill="none" stroke="#e6cf2f" stroke-width="2.4" stroke-dasharray="6 3"/>'
        return f'<path d="M{x1} {y1}C{x1} {y1+20} {x2} {y2-20} {x2} {y2}" fill="none" stroke="#1d1d1d" stroke-width="1.4"/>'
    def comment(x, y, t, size=11, bold=False, col='#111'):
        return f'<text x="{x}" y="{y}" font-size="{size}" fill="{col}" {"font-weight=&quot;bold&quot;" if bold else ""}>{t}</text>'
    s.append(comment(40, 62, 'oneirophone~', 20, True))
    s.append(comment(40, 82, 'Evoke difference tones in the ear. Set the ear tones you want; the object makes the primaries.', 11.5))
    # inputs
    cols = [('QDT', '300.', 230), ('CDT', '900.', 360), ('f1+f2-f3', '450.', 490)]
    for lab, v, x in cols:
        s.append(comment(x, 128, lab, 11, True))
        s.append(obj(x, 136, 60, v, 'num', 1, 1)); s.append(cord(x + 5, 156, x + 5, 182))
        s.append(obj(x, 182, 92, f'prepend {lab}', 'msg' if False else 'obj', 1, 1)); s.append(cord(x + 5, 202, 400, 250))
    s.append(obj(380, 250, 120, 'oneirophone~ @mode 5', 'big', 3, 6))
    # outlets: f1 f2 f3 signals to meters and dac, guide outs
    outs = [('f1 1200 Hz', 382), ('f2 1500 Hz', 402), ('f3 2250 Hz', 422)]
    for k, (lab, x) in enumerate(outs):
        mx = 300 + k * 60
        s.append(cord(x + 3, 270, mx + 10, 330, True))
        s.append(f'<rect x="{mx}" y="330" width="20" height="120" fill="#2b2b2b" stroke="#1e1e1e"/><rect x="{mx+3}" y="{390 - k*14}" width="14" height="{57 + k*14}" fill="#59d14b"/><rect x="{mx+3}" y="{380 - k*14}" width="14" height="8" fill="#9be38f"/>')
        s.append(comment(mx - 6, 466, lab, 10))
        s.append(cord(mx + 10, 450, 520, 520, True))
    for k, lab in enumerate(['QDT ref', 'CDT ref', 'CDT2 ref']):
        x = 560 + k * 70
        s.append(cord(442 + k * 20, 270, x + 10, 330, True))
        s.append(f'<rect x="{x}" y="330" width="20" height="120" fill="#2b2b2b" stroke="#1e1e1e"/><rect x="{x+3}" y="440" width="14" height="7" fill="#59d14b"/>')
        s.append(comment(x - 6, 466, lab, 10)); s.append(comment(x - 6, 478, 'off', 9, False, '#444'))
    s.append(obj(500, 520, 50, 'dac~', 'obj', 2, 0))
    s.append(obj(380, 520, 80, 'gain~ -6.', 'obj', 2, 1))
    # comments: outlets
    s.append(comment(760, 248, 'outlets 1&#8211;3 = f1, f2, f3 primaries (signal)', 11))
    s.append(comment(760, 264, 'outlets 4&#8211;6 = optional guide tones at the ear tones', 11))
    s.append(comment(760, 280, 'keep the guides off in normal use: they mask the ear tones', 10.5, False, '#555'))
    # attribute side panel (inspector)
    ix, iy = 860, 320
    s.append(f'<rect x="{ix}" y="{iy}" width="300" height="400" fill="#e8e8e8" stroke="#8d8d8d"/><rect x="{ix}" y="{iy}" width="300" height="22" fill="#d6d6d6" stroke="#8d8d8d"/>')
    s.append(comment(ix + 8, iy + 15, 'Inspector &#8212; oneirophone~', 11, True))
    attrs = [('mode', 'Three-tone'), ('key', 'CDT f1+f2-f3'), ('level1 / 2 / 3', '0 / 0 / -6 dB'), ('phase2', '0 deg'), ('spread', '0.35'), ('cluster', '1  (2.0 Hz)'),
             ('drift', '0.'), ('tremor', '3. Hz  0.'), ('guide', '-inf dB'), ('phantom', '-inf dB'), ('pulse', 'off  100 ms'), ('probe', '-30 dB'),
             ('mask', '-inf dB  300-1500 Hz'), ('adsr', '0.3 0.4 1. 1.2'), ('cavern', '0.15  0.85'), ('blur', '0.  300 ms'), ('dreaming', '0.6'), ('night', '120 s')]
    for i, (a, v) in enumerate(attrs):
        yy = iy + 22 + i * 21
        s.append(f'<rect x="{ix}" y="{yy}" width="300" height="21" fill="{"#f2f2f2" if i % 2 else "#e8e8e8"}"/>')
        s.append(comment(ix + 8, yy + 14, a, 10.5)); s.append(f'<rect x="{ix+140}" y="{yy+3}" width="152" height="15" fill="#fff" stroke="#b5b5b5"/>' + comment(ix + 145, yy + 14, v, 10.5))
    # mode message boxes
    s.append(comment(40, 330, 'modes', 11, True))
    for i, m in enumerate(['mode 1 (DiffTone)', 'mode 2 (f1 ratio)', 'mode 3 (f1 half)', 'mode 4 (f2 half)', 'mode 5 (three-tone)', 'mode 6 (DP spectrum)', 'mode 7 (Scale VII)']):
        s.append(obj(40, 340 + i * 28, 150, m, 'msg', 1, 1))
        if i == 4: s.append(cord(45, 360 + i * 28, 384, 250))
    # ear tones readout as a jit.cellblock-like table
    tx, ty = 560, 520
    s.append(comment(tx, ty - 8, 'predicted ear tones (outlet 7, list)', 11, True))
    rows = [('class', 'Hz', 'note', 'index')] + [(lab, f'{hz:.0f}', note(hz), f'{SAL.get(lab, .08):.3f}') for hz, lab, o in LOW]
    for r, row in enumerate(rows):
        for c, cell in enumerate(row):
            cx = tx + c * 64; cy = ty + r * 18
            sal = SAL.get(row[0], .08) if r else 0
            fill = '#d6d6d6' if r == 0 else (heat(sal / 0.5) if c == 3 else '#fff')
            s.append(f'<rect x="{cx}" y="{cy}" width="64" height="18" fill="{fill}" stroke="#9a9a9a"/><text x="{cx+5}" y="{cy+13}" font-size="10.5">{cell}</text>')
    s.append(comment(40, 760, 'Alex Chechile, Ear Tone Toolbox (CCRMA, Stanford) &#8212; Oneirophone after the dissertation (2020)', 10, False, '#333'))
    s.append('</svg>')
    return '<!doctype html><html><head><meta charset="utf-8"><style>body{margin:0;overflow:hidden}</style></head><body>' + '\n'.join(s) + '</body></html>'

# ------------------------------------------------------------------------------- A2  thesis page, dark, mirror-symmetric
def thesis_dark():
    BG, INK, FAINT, RULE = '#0f0f10', '#e9e6df', '#8d8a84', '#e9e6df'
    RED = '#ff5a4e'
    def hd(v):
        v = max(0.0, min(1.0, v)); a = (15, 15, 16); b = (150, 32, 26)
        return 'rgb(%d,%d,%d)' % tuple(round(a[i] + (b[i] - a[i]) * v) for i in range(3))
    css = f"""
    body{{margin:0;width:1200px;height:780px;background:{BG};color:{INK};font-family:'Times New Roman',Times,serif;overflow:hidden}}
    .head{{position:absolute;left:40px;right:40px;top:12px;text-align:center;border-bottom:0.8px solid {RULE};padding-bottom:5px}}
    .head .t{{font-size:17px;letter-spacing:.14em}} .head .s{{font-size:11px;color:{FAINT};margin-top:1px}}
    .col{{position:absolute;top:62px;width:350px}}
    .L{{left:40px}} .R{{right:40px;text-align:right}}
    h2{{font-size:12.5px;font-weight:bold;margin:0 0 6px;letter-spacing:.03em}}
    table{{border-collapse:collapse;font-size:11px;width:100%}}
    td,th{{border:0.6px solid {RULE};padding:2px 5px;height:18px}}
    th{{font-weight:bold;text-align:center}}
    .L td{{text-align:left}} .R td{{text-align:right}}
    td.v{{text-align:right;font-variant-numeric:tabular-nums;width:66px}}
    .R td.v{{text-align:left}}
    td.s{{font-style:italic;text-align:center !important;width:42px}}
    td.u{{width:34px}}
    tr.solved td{{color:{FAINT};font-style:italic}}
    tr.sel td.v{{outline:1.4px solid {INK};outline-offset:-2px}}
    .cap{{font-style:italic;font-size:10px;line-height:1.3;margin:4px 0 12px;color:#cfccc5}}
    .radio{{display:grid;grid-template-columns:1fr 1fr;font-size:11px;line-height:1.75;margin-bottom:10px}}
    .R .radio{{direction:rtl}} .R .radio div{{direction:ltr;text-align:right}}
    .foot{{position:absolute;left:40px;right:40px;bottom:10px;text-align:center;font-size:10px;color:{FAINT};border-top:0.6px solid {RULE};padding-top:4px}}
    .ccap{{position:absolute;left:420px;width:360px;text-align:center}}
    sub{{line-height:0;font-size:75%}}
    """
    def table(rows, caption, mirror=False):
        cols = ['Parameter', 'Sym.', 'Value', 'Unit']
        if mirror: cols = cols[::-1]
        r = ['<table><tr>' + ''.join(f'<th>{c}</th>' for c in cols) + '</tr>']
        for name, sym, val, unit, v, cls in rows:
            bg = f' style="background:{hd(v)}"' if v is not None else ''
            cells = [f'<td>{name}</td>', f'<td class="s">{sym}</td>', f'<td class="v"{bg}>{val}</td>', f'<td class="u">{unit}</td>']
            if mirror: cells = cells[::-1]
            r.append(f'<tr class="{cls}">' + ''.join(cells) + '</tr>')
        r.append('</table>')
        return '\n'.join(r) + f'<div class="cap">{caption}</div>'
    def radio(items, sel):
        return '<div class="radio">' + ''.join(f'<div>{"&#9673;" if i == sel else "&#9675;"} {m}</div>' for i, m in enumerate(items)) + '</div>'

    modes = ['1. DiffTone', '2. f<sub>1</sub> ratio', '3. f<sub>1</sub> half', '4. f<sub>2</sub> half', '5. Three-tone', '6. DP spectrum', '7. Scale VII']
    keys = ['Key sets nothing', 'Key sets f<sub>Q</sub>', 'Key sets f<sub>C</sub>', 'Key sets f<sub>C2</sub>', 'Key sets f<sub>1</sub>', 'Poly voices', 'Mono voices']
    t1 = table([('Quadratic difference tone', 'f<sub>Q</sub>', '300.0', 'Hz', .30, 'sel'),
                ('Cubic difference tone', 'f<sub>C</sub>', '900.0', 'Hz', .55, ''),
                ('Three-tone CDT', 'f<sub>C2</sub>', '450.0', 'Hz', .40, ''),
                ('Primary 1 = f<sub>Q</sub> + f<sub>C</sub>', 'f<sub>1</sub>', f'{f1:.1f}', 'Hz', None, 'solved'),
                ('Primary 2 = f<sub>1</sub> + f<sub>Q</sub>', 'f<sub>2</sub>', f'{f2:.1f}', 'Hz', None, 'solved'),
                ('Primary 3 = f<sub>1</sub> + f<sub>2</sub> &minus; f<sub>C2</sub>', 'f<sub>3</sub>', f'{f3:.1f}', 'Hz', None, 'solved'),
                ('Ratio f<sub>2</sub>/f<sub>1</sub>', 'r', f'{f2/f1:.3f}', '&ndash;', None, 'solved'),
                ('Key octave', 'k', '0', 'oct', .5, '')],
               'Table 1. Requested ear tones and solved primaries (italic).')
    t2 = table([('Level f<sub>1</sub>', 'L<sub>1</sub>', '0.0', 'dB', 1, ''), ('Level f<sub>2</sub>', 'L<sub>2</sub>', '0.0', 'dB', 1, ''),
                ('Level f<sub>3</sub>', 'L<sub>3</sub>', '&minus;6.0', 'dB', .8, ''), ('Phase of f<sub>2</sub>', '&phi;<sub>2</sub>', '0', 'deg', 0, ''),
                ('Stereo spread', 's', '0.35', '&ndash;', .35, ''), ('Cluster / beating', 'n, &Delta;', '1 / 2.0', 'Hz', .1, ''),
                ('Drift', 'd', '0.00', '&ndash;', 0, ''), ('Tremor rate / depth', 'T', '3.0 / 0.00', 'Hz', 0, '')],
               'Table 2. Balance and motion of the primaries.')
    t3 = table([('Guide tone', 'G', 'off', 'dB', 0, ''), ('Guide at', '', 'f<sub>Q</sub>', '&ndash;', .2, ''),
                ('Phantom (simulation)', 'Ph', 'off', 'dB', 0, ''), ('Pulsation', 'P', 'off', '&ndash;', 0, ''),
                ('Pulse period', 'T<sub>p</sub>', '100', 'ms', .2, ''), ('Probe level', 'L<sub>p</sub>', '&minus;30.0', 'dB', .5, ''),
                ('Masking noise', 'N', 'off', 'dB', 0, ''), ('Noise band', '', '300&ndash;1500', 'Hz', .3, '')],
               'Table 3. Guides, pulsation threshold, masking.', True)
    t4 = table([('Attack / decay', 'A, D', '0.30 / 0.40', 's', .25, ''), ('Sustain / release', 'S, R', '1.00 / 1.20', 's', .6, ''),
                ('Velocity', 'v', '0.50', '&ndash;', .5, ''), ('Reverb / size', '', '0.15 / 0.85', '&ndash;', .15, ''),
                ('Delay mix / time', '', '0.00 / 300', 'ms', 0, ''), ('Dreaming', '&delta;', '0.60', '&ndash;', .6, ''),
                ('Night length', '', '120', 's', .3, ''), ('Output level', '', '&minus;6.0', 'dB', .8, '')],
               'Table 4. Envelope, space, sleep and output.', True)
    left = f'<div class="col L"><h2>1&nbsp;&nbsp;PRIMARY TONES</h2>{radio(modes, 4)}{t1}{t2}</div>'
    right = f'<div class="col R"><h2>LISTENING&nbsp;&nbsp;3</h2>{radio(keys, 3)}{t3}{t4}</div>'

    # centre figures, centred on the axis x = 600
    cx0, cw = 430, 340
    COL = {1: '#b783cc', 2: RED, 3: '#6c86ff'}
    bars = [(f, f'f{i+1}', 1) for i, f in enumerate(P)] + list(PRODUCTS)
    bars = [b for b in bars if b[0] <= 4500]
    bars = sorted([b for b in bars if b[2] == 1]) + sorted([b for b in bars if b[2] == 2]) + sorted([b for b in bars if b[2] == 3])
    ymax = max(b[0] for b in bars) * 1.75
    g = [f'<g font-family="Times New Roman" fill="{INK}">']
    y0, h0 = 104, 170
    g.append(f'<text x="600" y="76" font-size="12.5" font-weight="bold" text-anchor="middle">2&nbsp;&nbsp;DISTORTION PRODUCTS</text>')
    g.append(f'<rect x="{cx0}" y="{y0}" width="{cw}" height="{h0}" fill="none" stroke="{INK}" stroke-width="0.8"/>')
    for k in range(1, 6):
        yy = y0 + h0 - k * h0 / 6
        g.append(f'<line x1="{cx0}" y1="{yy:.1f}" x2="{cx0+cw}" y2="{yy:.1f}" stroke="#3a3a3a" stroke-width="0.6" stroke-dasharray="2 2"/>')
        g.append(f'<text x="{cx0-4}" y="{yy+3:.1f}" font-size="8" text-anchor="end">{ymax*k/6:.0f}</text>')
        g.append(f'<text x="{cx0+cw+4}" y="{yy+3:.1f}" font-size="8">{ymax*k/6:.0f}</text>')
    bw = (cw - 8) / len(bars)
    for i, (hz, lab, o) in enumerate(bars):
        bh = h0 * hz / ymax; bx = cx0 + 4 + i * bw
        g.append(f'<rect x="{bx+0.6:.1f}" y="{y0+h0-bh:.1f}" width="{bw-1.2:.1f}" height="{bh:.1f}" fill="{COL[o]}" stroke="{BG}" stroke-width="0.4"/>')
        t = f'{{{lab}, {hz:.0f}}}'
        g.append(f'<g transform="translate({bx+bw/2+2.5:.1f},{y0+h0-bh-3:.1f}) rotate(-90)"><rect x="-1" y="-6" width="{len(t)*3.9+4:.1f}" height="8.5" fill="{BG}" stroke="#555" stroke-width="0.4"/><text x="1" y="1" font-size="6.6">{t}</text></g>')
    g.append(f'<text x="600" y="{y0+h0+13}" font-size="8.5" text-anchor="middle"><tspan fill="{COL[1]}">&#9632; linear</tspan>&#160;&#160;&#160;<tspan fill="{COL[2]}">&#9632; quadratic</tspan>&#160;&#160;&#160;<tspan fill="{COL[3]}">&#9632; cubic</tspan></text>')
    # figure 2
    y2, h2 = 352, 112
    g.append(f'<rect x="{cx0}" y="{y2}" width="{cw}" height="{h2}" fill="none" stroke="{INK}" stroke-width="0.8"/>')
    for k in range(1, 6):
        yy = y2 + h2 - k * h2 / 6
        g.append(f'<line x1="{cx0}" y1="{yy:.1f}" x2="{cx0+cw}" y2="{yy:.1f}" stroke="#3a3a3a" stroke-width="0.6" stroke-dasharray="2 2"/><text x="{cx0-4}" y="{yy+3:.1f}" font-size="8" text-anchor="end">{0.6*k/6:.1f}</text><text x="{cx0+cw+4}" y="{yy+3:.1f}" font-size="8">{0.6*k/6:.1f}</text>')
    ty = y2 + h2 - THRESH / 0.6 * h2
    g.append(f'<line x1="{cx0}" y1="{ty:.1f}" x2="{cx0+cw}" y2="{ty:.1f}" stroke="{INK}" stroke-width="0.8" stroke-dasharray="5 3"/>')
    low = [(SAL.get(lab, .08), lab, hz) for hz, lab, o in LOW]
    bw = (cw - 10) / len(low)
    for i, (sal, lab, hz) in enumerate(low):
        bh = sal / 0.6 * h2; bx = cx0 + 5 + i * bw
        g.append(f'<rect x="{bx+6:.1f}" y="{y2+h2-bh:.1f}" width="{bw-12:.1f}" height="{bh:.1f}" fill="{INK if sal >= THRESH else BG}" stroke="{INK}" stroke-width="0.8"/>')
        g.append(f'<text x="{bx+bw/2:.1f}" y="{y2+h2-bh-4:.1f}" font-size="7.5" text-anchor="middle">{sal:.3f}</text>')
        g.append(f'<text x="{bx+bw/2:.1f}" y="{y2+h2+11}" font-size="8.5" text-anchor="middle">{lab}</text><text x="{bx+bw/2:.1f}" y="{y2+h2+21}" font-size="7.5" text-anchor="middle" fill="{FAINT}">{hz:.0f} Hz &#183; {note(hz)}</text>')
    # figure 3: the night, centred
    hp = [(0,0),(0.03,2),(0.06,3),(0.10,4),(0.17,3),(0.20,4),(0.24,3),(0.27,1),(0.30,3),(0.34,4),(0.39,3),(0.44,1),(0.48,0),(0.49,2),(0.52,3),(0.58,4),(0.61,3),(0.65,1),(0.72,2),(0.75,3),(0.81,1),(0.90,3),(0.93,1),(0.985,0),(1,0)]
    y3, h3 = 600, 70
    g.append(f'<rect x="{cx0}" y="{y3-4}" width="{cw}" height="{h3+8}" fill="none" stroke="{INK}" stroke-width="0.8"/>')
    pts = []
    for i, (t, st) in enumerate(hp):
        if i: pts.append(f'{cx0+t*cw:.1f},{y3+hp[i-1][1]*h3/4:.1f}')
        pts.append(f'{cx0+t*cw:.1f},{y3+st*h3/4:.1f}')
    g.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="{INK}" stroke-width="0.9"/>')
    g.append(f'<line x1="{cx0+0.37*cw:.1f}" y1="{y3-4}" x2="{cx0+0.37*cw:.1f}" y2="{y3+h3+4}" stroke="{RED}" stroke-width="1"/>')
    for k, n_ in enumerate(['Wake', 'REM', 'N1', 'N2', 'N3']):
        g.append(f'<text x="{cx0-4}" y="{y3+k*h3/4+3:.1f}" font-size="7.5" text-anchor="end">{n_}</text><text x="{cx0+cw+4}" y="{y3+k*h3/4+3:.1f}" font-size="7.5">{n_}</text>')
    for k in range(5):
        g.append(f'<text x="{cx0+k*cw/4:.1f}" y="{y3+h3+16}" font-size="7.5" text-anchor="middle">{k*2}h</text>')
    g.append('</g>')
    svg = f'<svg style="position:absolute;left:0;top:0" width="1200" height="780">{"".join(g)}</svg>'
    caps = f"""
    <div class="cap ccap" style="top:{y0+h0+18}px">Figure 1. All distortion products of the primaries {f1:.0f}, {f2:.0f} and {f3:.0f} Hz from the power series (Ch. 2). Frequency in Hz at the top of each bar.</div>
    <div class="cap ccap" style="top:{y2+h2+28}px">Figure 2. Products below the lowest primary, heard as ear tones, with the mean discrimination index of their class (Table 3.4). Filled bars lie above the detection threshold of 0.229 (dashed).</div>
    <div class="cap ccap" style="top:{y3+h3+22}px">Figure 3. One compressed night. The red line is the present moment.</div>"""
    head = f'<div class="head"><div class="t">ONEIROPHONE</div><div class="s">An instrument of difference tones &#183; Preset 4: Three-tone chord</div></div>'
    foot = '<div class="foot">Equations, classes and indices after A. Chechile (2020) &#183; click a value to type, drag to change &#183; 1</div>'
    axis = f'<div style="position:absolute;left:600px;top:58px;bottom:30px;border-left:0.4px dashed #2a2a2a"></div>'
    return f'<!doctype html><html><head><meta charset="utf-8"><style>{css}</style></head><body>{axis}{head}{left}{right}{svg}{caps}{foot}</body></html>'

if __name__ == '__main__':
    shoot('A2-thesis-dark-mirror', thesis_dark())
    shoot('A-thesis', thesis())
    shoot('B-drawing', drawing())
    shoot('C-patch', patch())
