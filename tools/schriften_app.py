#!/usr/bin/env python3
"""Schriften und Mütze in doppelter Auflösung für die App (wasm/schriften2.h, wasm/muetze2.h; Eugen 22.12.: auf dem
Tablet war das aufgezogene 480er-Bild weich). Vorschübe und Maße bleiben die des Displays (schriften_roh.h), damit alles
an derselben Stelle steht; nur die Bilder der Zeichen sind doppelt so groß. Das Display benutzt diese Dateien nicht.
Aufruf: python3 tools/schriften_app.py <Roboto[wdth,wght].ttf>   (Manrope kommt aus www/fonts/Manrope.woff; braucht fontTools, rsvg-convert)
"""
import sys, re, pathlib, tempfile, subprocess
from PIL import Image, ImageFont
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
HIER = pathlib.Path(__file__).resolve().parent; WURZEL = HIER.parent; S = 2
tmp = pathlib.Path(tempfile.mkdtemp())
for n, g in {'Regular': 400, 'Medium': 500, 'SemiBold': 600, 'Bold': 700}.items():
    f = instantiateVariableFont(TTFont(WURZEL / 'www/fonts/Manrope.woff'), {'wght': g}); f.flavor = None; f.save(tmp / f'Manrope-{n}.ttf')
ns = {'__name__': 'x', '__file__': str(HIER / 'schriften.py')}; rob = sys.argv[1]; sys.argv = ['x', str(tmp)]
exec(compile((HIER / 'schriften.py').read_text().replace('\nmain()\n', '\n'), 'schriften.py', 'exec'), ns)
roh = (HIER / 'schriften_roh.h').read_text(); aus = []
for name, (st, gr) in ns['SCHRIFTEN'].items():
    font = ImageFont.truetype(rob if name in ns['ROBOTO'] else str(tmp / f'Manrope-{ns["STAERKE"][st]}.ttf'), gr * S)
    gl = [(int(g[0], 16), *map(int, g[1:])) for g in re.findall(r'\{0x([0-9A-F]{4}),(\d+),(\d+),(\d+),(-?\d+),(-?\d+),(\d+)\}', re.search(rf'Glyphe {name}_gl\[\] = \{{(.*?)\}};\n', roh)[1])]
    alt = [int(x) for x in re.search(rf'uint8_t {name}_px\[\] = \{{([^}}]*)\}}', roh)[1].split(',')]
    rest = re.search(rf'static const Schrift {name} = \{{\w+, \d+, \w+, (.*?)\}};', roh)[1]
    daten, e = [], []
    for cp, o0, w0, h0, x0, y0, vor in gl:
        w, h, xo, yo, v2, px = ns['glyphe'](font, chr(cp)); ofs = len(daten) * 2
        if cp in (0xB2, 0x2022, 0x2192) and w0 and name not in ns['ROBOTO']:        # fehlen in der Manrope-Fassung der App: Bild des Displays vergrößern
            b = Image.new('L', (w0, h0)); b.putdata([((alt[(o0 + i) >> 1] >> (0 if (o0 + i) & 1 else 4)) & 15) * 17 for i in range(w0 * h0)])
            w, h, xo, yo = w0 * S, h0 * S, x0 * S, y0 * S; px = [(v + 8) // 17 for v in b.resize((w, h), Image.LANCZOS).tobytes()]
        elif abs(v2 / S - vor / 16) > 0.05 * gr and cp != 32: print(name, chr(cp), 'Vorschub', round(v2 / S, 1), 'statt', vor / 16)
        if len(px) % 2: px.append(0)
        daten += [(px[i] << 4) | px[i + 1] for i in range(0, len(px), 2)]; e.append(f'{{0x{cp:04X},{ofs},{w},{h},{xo},{yo},{vor}}}')
    aus += [f'static const uint8_t {name}_px[] = {{' + ','.join(map(str, daten)) + '};', f'static const Glyphe {name}_gl[] = {{' + ','.join(e) + '};',
            f'static const Schrift {name} = {{{name}_gl, {len(e)}, {name}_px, {rest}}};', '']
(tmp / 'roh.h').write_text('\n'.join(aus) + '\n')
p = (HIER / 'schriften_packen.py').read_text().replace("QUELLE = HIER / 'schriften_roh.h'", f"QUELLE = pathlib.Path(r'{tmp}/roh.h')")
p = p.replace("ZIEL.write_text(", "(HIER.parent / 'wasm' / 'schriften2.h').write_text(").replace('-> {ZIEL}', '-> wasm/schriften2.h').replace('schriften_packen.py aus', 'schriften_app.py aus')
exec(compile(p, str(HIER / 'schriften_packen.py'), 'exec'), {'__file__': str(HIER / 'schriften_packen.py'), '__name__': 'y'})
m = (HIER / 'muetze.py').read_text().replace('sc = 80 / 1120', f'sc = {80 * S} / 1120').replace('R = 28.5 * 480 / 350', f'R = 28.5 * {480 * S} / 350')
m = m.replace("'firmware/pvmonitor/muetze.h'", "'wasm/muetze2.h'")
sys.argv = ['x', 'assets/muetze.svg']; exec(compile(m, 'muetze.py', 'exec'), {'__name__': 'z'})
