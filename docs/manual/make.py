#!/usr/bin/env python3
"""Prints manual.html to "Oneirophone Manual.pdf" with headless Chrome.
Screenshots: OneiroTest --shot img/<name>.png <preset> -1 2, crops with magick (see README)."""
import pathlib, subprocess
here = pathlib.Path(__file__).resolve().parent
out = here / 'Oneirophone Manual.pdf'
subprocess.run(['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '--headless=new', '--disable-gpu', '--no-pdf-header-footer',
                '--virtual-time-budget=5000', f'--print-to-pdf={out}', (here / 'manual.html').as_uri()], check=True, capture_output=True)
print(out)
