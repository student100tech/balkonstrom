#pragma once
#include <stdint.h>

// Eine Glyphe mit 16 Graustufen, gepackt von tools/schriften_packen.py (21.12.): Spalte für Spalte, je Halbbyte eine
// Graustufe; auf 0 (leer) und 15 (voll) folgt ein Halbbyte mit der Länge des Laufs minus 1.
// xo/yo: Lage der linken oberen Ecke zur Grundlinie, vor: Vorschub in 1/16 px.
// Welches Zeichen eine Glyphe ist, steht für alle Schriften gemeinsam in G_CPS (schriften.h).
struct Glyphe { uint16_t ofs, vor; uint8_t w, h; int8_t xo, yo; };
// cps: eigene kurze Zeichentabelle, wenn die Schrift nur wenige Zeichen braucht; sonst gilt G_CPS
// ziffer: Vorschub der breitesten Ziffer in 1/16 px, für Zahlen in fester Breite
struct Schrift { const Glyphe *gl; uint16_t n; const uint8_t *px; uint8_t asc, desc, gross; uint16_t ziffer; const uint16_t *cps = nullptr; };
