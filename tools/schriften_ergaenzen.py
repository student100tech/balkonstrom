#!/usr/bin/env python3
"""Hängt neue Zeichen an die vorhandenen Schriften in tools/schriften_roh.h an (danach tools/schriften_packen.py), ohne die
bestehenden Glyphen neu zu zeichnen (ein komplettes Neu-Erzeugen aus einer
anderen Manrope-Fassung verschiebt die vorhandenen Glyphen leicht).

Aufruf: python3 tools/schriften_ergaenzen.py <Ordner mit Manrope-*.ttf> <Zeichen> [Roboto-Datei]
(die Schriften in ROBOTO aus schriften.py werden aus der Roboto-Datei ergänzt)
"""
import sys, re, pathlib, importlib.util
from PIL import ImageFont
HIER = pathlib.Path(__file__).resolve().parent
ZIEL = pathlib.Path(__file__).resolve().parent / 'schriften_roh.h'   # danach: python3 tools/schriften_packen.py
ORDNER = pathlib.Path(sys.argv[1]); NEU = sys.argv[2]; ROB = sys.argv[3] if len(sys.argv) > 3 else None
# SCHRIFTEN/STAERKE/glyphe aus schriften.py übernehmen, ohne main() auszuführen
quelle = (HIER / 'schriften.py').read_text(encoding='utf-8').replace('\nmain()\n', '\n')
ns = {'__name__': 'x', '__file__': str(HIER / 'schriften.py')}; sys_argv = sys.argv; sys.argv = ['x', str(ORDNER)]
exec(compile(quelle, 'schriften.py', 'exec'), ns); sys.argv = sys_argv
s = ZIEL.read_text(encoding='utf-8')
for name, (st, groesse) in ns['SCHRIFTEN'].items():
    if name in ns.get('ROBOTO', ()) and not ROB: sys.exit(f'{name} ist Roboto – Roboto-Datei als drittes Argument angeben')
    font = ImageFont.truetype(ROB if name in ns.get('ROBOTO', ()) else str(ORDNER / f'Manrope-{ns["STAERKE"][st]}.ttf'), groesse)
    m_px = re.search(rf'static const uint8_t {name}_px\[\] = \{{([^}}]*)\}};', s)
    m_gl = re.search(rf'static const Glyphe {name}_gl\[\] = \{{(.*?)\}};\n', s)
    m_sc = re.search(rf'(static const Schrift {name} = \{{{name}_gl, )(\d+)(, )', s)
    daten = [int(x) for x in m_px.group(1).split(',')]
    gl = re.findall(r'\{0x([0-9A-F]{4}),(\d+),(\d+),(\d+),(-?\d+),(-?\d+),(\d+)\}', m_gl.group(1))
    gl = [tuple(int(g[0], 16) if i == 0 else int(g[i]) for i in range(7)) for g in gl]
    da = {g[0] for g in gl}
    for ch in NEU:
        if ord(ch) in da: continue
        w, h, xo, yo, vor, px = ns['glyphe'](font, ch)
        ofs = len(daten) * 2
        if len(px) % 2: px.append(0)
        daten += [(px[i] << 4) | px[i + 1] for i in range(0, len(px), 2)]
        gl.append((ord(ch), ofs, w, h, xo, yo, round(vor * 16)))
    gl.sort()
    s = s.replace(m_px.group(0), f'static const uint8_t {name}_px[] = {{' + ','.join(map(str, daten)) + '};', 1)
    s = s.replace(m_gl.group(0), f'static const Glyphe {name}_gl[] = {{' +
                  ','.join(f'{{0x{g[0]:04X},{g[1]},{g[2]},{g[3]},{g[4]},{g[5]},{g[6]}}}' for g in gl) + '};\n', 1)
    s = re.sub(rf'(static const Schrift {name} = \{{{name}_gl, )\d+(, )', rf'\g<1>{len(gl)}\g<2>', s, count=1)
ZIEL.write_text(s, encoding='utf-8')
print('ergänzt:', NEU)
