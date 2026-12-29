#!/usr/bin/env python3
"""Packt tools/schriften_roh.h (aus schriften.py / schriften_ergaenzen.py) zu firmware/pvmonitor/schriften.h.

Die Rohdatei bleibt die Quelle, aufs Board kommt nur die gepackte Fassung (556 -> 284 KB, gleiche Pixel):
eine Zeichentabelle für alle Schriften, gleiche Bilder nur einmal, leere und volle Läufe zusammengefasst.
Schriften, die nur Einheiten hinter Zahlen (einheitKlein in seiten.h) oder feste Texte zeichnen (NUR), behalten nur deren
Zeichen und bekommen eine eigene kurze Zeichentabelle.

Aufruf: python3 tools/schriften_packen.py
"""
import re, pathlib
HIER = pathlib.Path(__file__).resolve().parent
QUELLE = HIER / 'schriften_roh.h'
ZIEL = HIER.parent / 'firmware' / 'pvmonitor' / 'schriften.h'
# Kommt eine Einheit in einheitBei() (leinwand.h) dazu, hier ihre Zeichen ergänzen
EINHEIT = set(map(ord, ' WkhpWc%°CVmAin–?·Втквмчин'))
NUR_EINHEIT = {'E105', 'E125', 'R115', 'S105', 'S115', 'S125', 'S140', 'B150'}
# Schrift -> (Zeichen, so oft steht sie in seiten.h). Ändert sich die Zahl, muss jemand nachsehen, ob die Zeichen noch reichen
NUR = {'M178': ('PV-Monitor', 2),                       # Schriftzug oben links
       'R105': ('0123456789', 1),                       # Ziffernhinweis auf der Tastatur
       'B219': ('0123456789 %–', 2),                    # Ladestand im Akkukreis
       'S261': ('0123456789 –->.,PVMonitrWВт', 7)}      # große Watt-Zahlen im Fluss, Schriftzug beim Start

t = QUELLE.read_text(encoding='utf-8')
# Wächter: eine Einheiten-Schrift darf in den Seiten nirgends direkt für Text benutzt werden
seiten = (ZIEL.parent / 'seiten.h').read_text(encoding='utf-8')
for n in NUR_EINHEIT:
    for z in re.findall(rf'^.*\b{n}\b.*$', seiten, re.M):
        if 'return &' not in z and 'breite(breitesteEinheit' not in z:
            raise SystemExit(f'{n} hat nur Einheitenzeichen, wird aber direkt benutzt: {z.strip()}')
for n, (_, zahl) in NUR.items():
    ist = len(re.findall(rf'\b{n}\b', seiten))
    if ist != zahl: raise SystemExit(f'{n}: {ist} statt {zahl} Stellen in seiten.h – Zeichen in NUR prüfen')
teile, gesamt, cps = [], 0, None
for m in re.finditer(r'static const uint8_t (\w+)_px\[\] = \{([^}]*)\}', t):
    name, v = m[1], [int(x) for x in m[2].split(',') if x.strip()]
    block = re.search(rf'static const Glyphe {name}_gl\[\] = \{{(.*?)\}};', t, re.S)[1]
    gl = [tuple(int(x, 0) for x in g.split(',')) for g in re.findall(r'\{([^{}]*)\}', block)]
    sm = re.search(rf'static const Schrift {name} = \{{\w+, (\d+), \w+, (\d+), (\d+), (\d+), (\d+)', t)
    c = [g[0] for g in gl]; cps = cps or c
    if c != cps: raise SystemExit(f'{name}: andere Zeichen als die übrigen Schriften')
    daten, schon, eintraege, eigen = [], {}, [], []
    nur = EINHEIT if name in NUR_EINHEIT else set(map(ord, NUR[name][0])) if name in NUR else None
    for cp, ofs, w, h, xo, yo, vor in gl:
        if nur is not None:
            if cp != 63 and cp not in nur: continue      # „?“ bleibt als Ersatz
            eigen.append(cp)
        px = [(v[(ofs + r * w + k) >> 1] >> (0 if (ofs + r * w + k) & 1 else 4)) & 15 for k in range(w) for r in range(h)]
        halb, i = [], 0
        while i < len(px):
            q, j = px[i], i + 1
            if q in (0, 15):
                while j < len(px) and px[j] == q and j - i < 16: j += 1
                halb += [q, j - i - 1]
            else: halb.append(q)
            i = j
        if len(halb) % 2: halb.append(0)
        b = bytes(halb[i] << 4 | halb[i + 1] for i in range(0, len(halb), 2))
        if b not in schon: schon[b] = len(daten); daten += b
        eintraege.append((schon[b], vor, w, h, xo, yo))
    if len(daten) >= 65536: raise SystemExit(f'{name}: über 64 KB, ofs reicht nicht')
    teile += [f'static const uint8_t {name}_px[] = {{' + ','.join(map(str, daten or [0])) + '};',
              f'static const Glyphe {name}_gl[] = {{' + ','.join('{%d,%d,%d,%d,%d,%d}' % e for e in eintraege) + '};',
              f'static const Schrift {name} = {{{name}_gl, {len(eintraege)}, {name}_px, {", ".join(sm.groups()[1:])}{f", {name}_cp" if eigen else ""}}};', '']
    if eigen: teile.insert(-3, f'static const uint16_t {name}_cp[] = {{' + ','.join(map(str, eigen)) + '};')
    gesamt += len(daten) + 8 * len(eintraege) + 2 * len(eigen)
if cps[:95] != list(range(32, 127)) or cps != sorted(cps): raise SystemExit('Tabelle muss mit ASCII 32-126 beginnen und sortiert sein')
kopf = ['// Erzeugt von tools/schriften_packen.py aus tools/schriften_roh.h (Manrope und Roboto, SIL Open Font License) -',
        '// nicht von Hand ändern.', '#pragma once', '#include "schrift.h"', '',
        'static const uint16_t G_CPS[] = {' + ','.join(map(str, cps)) + '};', '']
ZIEL.write_text('\n'.join(kopf + teile), encoding='utf-8')
print(f'{len(cps)} Zeichen je voller Schrift, {gesamt + 2 * len(cps)} Byte -> {ZIEL}')
