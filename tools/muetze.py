#!/usr/bin/env python3
# Erzeugt firmware/pvmonitor/muetze.h aus der Mütze als Vektor (assets/muetze.svg, 1536×1024, Linie für Linie
# nachgezeichnet nach Eugens Vorlage) oder aus einem PNG mit weißem Hintergrund in denselben Maßen.
# Aufruf: python3 tools/muetze.py [assets/muetze.svg]   (SVG braucht rsvg-convert)
# Außen weiß -> durchsichtig (Flutfüllung von den Ecken), spiegeln (Bommel rechts), 12° nach rechts
# neigen, auf 80 px Randbreite verkleinern, RGB565 + Deckung (0..255). Beide unteren Randecken liegen auf dem Hauskreis.
import sys
from collections import deque
import numpy as np
from PIL import Image, ImageDraw

import subprocess, tempfile
quelle = sys.argv[1] if len(sys.argv) > 1 else 'assets/muetze.svg'
if quelle.endswith('.svg'):
    tmp = tempfile.NamedTemporaryFile(suffix='.png', delete=False).name
    subprocess.run(['rsvg-convert', '-b', 'white', quelle, '-o', tmp], check=True); quelle = tmp
src = Image.open(quelle).convert('RGB'); W, H = src.size
a = np.array(src).astype(int)
hell = (a[:, :, 0] > 200) & (a[:, :, 1] > 200) & (a[:, :, 2] > 200)
aussen = np.zeros((H, W), bool); q = deque()
for x, y in [(0, 0), (W - 1, 0), (0, H - 1), (W - 1, H - 1)]: aussen[y, x] = True; q.append((y, x))
while q:
    y, x = q.popleft()
    for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        ny, nx = y + dy, x + dx
        if 0 <= ny < H and 0 <= nx < W and not aussen[ny, nx] and hell[ny, nx]: aussen[ny, nx] = True; q.append((ny, nx))
img = Image.fromarray(np.dstack([a.astype(np.uint8), np.where(aussen, 0, 255).astype(np.uint8)]), 'RGBA')
box = img.getbbox(); img = img.crop(box)
mk = Image.new('L', (W, H), 0); ImageDraw.Draw(mk).ellipse((854, 919, 866, 931), fill=255); mk = mk.crop(box)
img = img.transpose(Image.FLIP_LEFT_RIGHT)   # gerade, Bommel rechts (Eugen 13.12.)
mk = mk.transpose(Image.FLIP_LEFT_RIGHT)
sc = 80 / 1120; w, h = round(img.width * sc), round(img.height * sc)
f = np.array(img).astype(float); al = f[:, :, 3:4] / 255
p = np.array(Image.fromarray(np.dstack([f[:, :, :3] * al, f[:, :, 3:4]]).astype(np.uint8), 'RGBA').resize((w, h), Image.LANCZOS)).astype(float)
A = p[:, :, 3]; rgb = np.where(A[:, :, None] > 0, np.clip(p[:, :, :3] * 255 / np.maximum(A[:, :, None], 1), 0, 255), 0).astype(int)
m = np.array(mk.resize((w, h), Image.BILINEAR)); ay, ax = np.unravel_index(m.argmax(), m.shape)
# Untere Ecken des Randes: unten links die linkeste, unten rechts die tiefste Spalte rechts der Mitte
ys, xs = np.nonzero(A > 128)
# Unterkante des Randes: je Spalte der tiefste deckende Punkt; die Kreisberührung liegt etwas innerhalb
# der runden Randenden (wie in Eugens Bild), hier 8 % der Randbreite nach innen.
unten = h * 0.6
rx = [x for x, y in zip(xs, ys) if y > unten]; xl, xr = min(rx), max(rx); bw = xr - xl
def tief(x): return max(y for xx, y in zip(xs, ys) if xx == x)
lx, rx2 = int(xl + 0.08 * bw), int(xr - 0.08 * bw)
lu, ru = (lx, tief(lx)), (rx2, tief(rx2))
# beide Ecken auf den Kreisrand (Radius R um die Kreismitte): Mitte der Strecke senkrecht darüber
R = 28.5 * 480 / 350   # Außenkante des Rings (Radius 26 + halbe Ringbreite 2,5)
mx, my = (lu[0] + ru[0]) / 2, (lu[1] + ru[1]) / 2
dx, dy = ru[0] - lu[0], ru[1] - lu[1]; L = (dx * dx + dy * dy) ** 0.5
d = max(0.0, R * R - (L / 2) ** 2) ** 0.5
nx, ny = dy / L, -dx / L                      # Normale nach oben
ox, oy = -(mx) + nx * d, -(my) + ny * d       # Bild-Ursprung relativ zur Kreismitte
print('Ecken', lu, ru, 'Länge', round(L, 1), 'Abstand', round(d, 1))
c = ((rgb[:, :, 0] >> 3) << 11) | ((rgb[:, :, 1] >> 2) << 5) | (rgb[:, :, 2] >> 3)
out = ['// Weihnachtsmütze als Bild mit Deckung, gerendert aus assets/muetze.svg (erzeugt mit tools/muetze.py).',
       '// Gerade, Bommel rechts (Eugen 13.12.). Die Unterkante des Randes liegt auf dem Hauskreis.',
       '#pragma once', '#include <stdint.h>', f'static const int MZ_W = {w}, MZ_H = {h};',
       f'static const float MZ_DX = {ox:.1f}f, MZ_DY = {oy:.1f}f;   // Bild-Ursprung relativ zur Mitte des Hauskreises',
       'static const uint16_t MZ_FARBE[] = {' + ','.join(str(int(v)) for v in c.flatten()) + '};',
       'static const uint8_t MZ_DECKUNG[] = {' + ','.join(str(int(v)) for v in A.flatten()) + '};', '']
open('firmware/pvmonitor/muetze.h', 'w').write('\n'.join(out))
print(w, h, ax, ay)
