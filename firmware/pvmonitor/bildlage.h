// Bildlage: Das Board lässt sich in Vierteldrehungen einbauen (Wunsch Jens-son, Eugen 31.12.; vorher nur Ständer und Halterung).
// 0 = 3D-Ständer (Board 90° gedreht), dann bei jedem Tipp auf „↻ 90°“ eine Vierteldrehung im Uhrzeigersinn: 1 = Halterung (Board gerade),
// 2 = wie der Ständer, aber andersherum, 3 = Halterung auf dem Kopf. Die Leinwand liegt immer für den Ständer im Speicher
// (Zeile 479 - x, Stelle y), gedreht wird erst beim Kopieren in den Bildspeicher fb (Zeile = Panel-y). Ohne Arduino, am PC prüfbar.
#pragma once
#include <stdint.h>
#include <string.h>

static inline int lageGueltig(int v) { return v >= 0 && v <= 3 ? v : 0; }
// Touch: Punkt am Panel -> Punkt im Bild
static inline void panelZuBild(int lage, int px, int py, int &x, int &y) {
  switch (lage) {
    case 1: x = px; y = py; break;
    case 2: x = py; y = 479 - px; break;
    case 3: x = 479 - px; y = 479 - py; break;
    default: x = 479 - py; y = px;
  }
}
// Eine Bildspalte (s = h Bildpunkte ab x, y nach unten) in den Bildspeicher
static inline void spalteZeigen(uint16_t *fb, int lage, const uint16_t *s, int x, int y, int h) {
  switch (lage) {
    case 1: { uint16_t *d = fb + y * 480 + x; for (int i = 0; i < h; i++, d += 480) *d = s[i]; break; }
    case 2: { uint16_t *d = fb + x * 480 + 479 - y; for (int i = 0; i < h; i++) *d-- = s[i]; break; }
    case 3: { uint16_t *d = fb + (479 - y) * 480 + 479 - x; for (int i = 0; i < h; i++, d -= 480) *d = s[i]; break; }
    default: memcpy(fb + (479 - x) * 480 + y, s, h * 2);
  }
}
// Welche Zeilen des Bildspeichers ein Rechteck des Bildes berührt
static inline void lageZeilen(int lage, int x, int y, int w, int h, int &ab, int &anz) {
  switch (lage) {
    case 1: ab = y; anz = h; break;
    case 2: ab = x; anz = w; break;
    case 3: ab = 480 - y - h; anz = h; break;
    default: ab = 480 - x - w; anz = w;
  }
}
