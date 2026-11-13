#!/usr/bin/env python3
"""App icon in the thesis style: a small Figure 2 (bars against the dashed 0.229 threshold)."""
import pathlib, subprocess
ROOT = pathlib.Path(__file__).resolve().parent.parent
bars = [(0.11, '#b783cc'), (0.34, '#ff5a4e'), (0.30, '#ff5a4e'), (0.45, '#6c86ff'), (0.34, '#6c86ff'), (0.26, '#6c86ff')]
x0, y0, w, h = 150, 170, 724, 600
svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024"><rect width="1024" height="1024" rx="190" fill="#0f0f10"/>',
       f'<rect x="{x0}" y="{y0}" width="{w}" height="{h}" fill="none" stroke="#e9e6df" stroke-width="10"/>']
bw = w / len(bars)
for i, (v, c) in enumerate(bars):
    bh = v / 0.5 * h
    svg.append(f'<rect x="{x0 + i*bw + bw*0.17:.0f}" y="{y0 + h - bh:.0f}" width="{bw*0.66:.0f}" height="{bh:.0f}" fill="{c}"/>')
ty = y0 + h - 0.229 / 0.5 * h
svg.append(f'<line x1="{x0}" y1="{ty:.0f}" x2="{x0+w}" y2="{ty:.0f}" stroke="#e9e6df" stroke-width="9" stroke-dasharray="34 22"/>')
svg.append('<text x="512" y="900" font-family="Times New Roman" font-size="92" fill="#e9e6df" text-anchor="middle" letter-spacing="18">ONEIRO</text></svg>')
page = ROOT / 'art' / 'icon.html'
page.write_text('<!doctype html><html><body style="margin:0;background:transparent">' + ''.join(svg) + '</body></html>')
subprocess.run(['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
                '--window-size=1024,1024', f'--screenshot={ROOT / "Source/art/icon.png"}', page.as_uri()], check=True, capture_output=True)
page.unlink()
print('Source/art/icon.png')
