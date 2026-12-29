#pragma once
// Zeichenschicht des Monitors. Bewusst ohne Arduino-Abhängigkeit, damit
// dieselben Seiten in der App (wasm/monitor.cpp) laufen - was dort richtig
// aussieht, sieht auf dem Board gleich aus.
//
// Koordinaten sind immer die des Bildes, wie man es an der Wand sieht
// (480 x 480, oben links 0/0). Im Speicher liegt die Leinwand aber schon in der
// Lage des Panels: Der Halter dreht das Board um 90 Grad, und so wird das
// Übertragen in den Bildspeicher ein reines Zeilenkopieren ohne Umrechnen.
//   Panel (px, py) = (y, 479 - x)
//
// Kantenglättung: Jede Form wird über ihren Abstand zur Kante gezeichnet. Ein
// Pixel, dessen Mitte genau auf der Kante liegt, bekommt halbe Deckung - so sind
// Kreise, Bögen und schräge Linien weich wie in der App.

#include <stdint.h>
#include <string.h>
#include <math.h>
// LW_S = Bildpunkte je Koordinate. Das Display hat genau 480 x 480 Punkte, also 1. Die App übersetzt mit 2 und zeichnet
// 960 x 960, damit auf Tablets nichts weich wird (Eugen 22.12.). Alle Seiten rechnen weiter in 480er-Koordinaten; erst hier
// in den Zeichenfunktionen wird umgerechnet. ox, w, kx0 … und an() zählen in Bildpunkten.
#ifndef LW_S
#define LW_S 1
#endif
#if LW_S == 1
#include "schriften.h"
#else
#include "schriften2.h"
#endif

static inline uint16_t rgb(uint32_t c) {
  return (uint16_t)((((c >> 16) & 0xF8) << 8) | (((c >> 8) & 0xFC) << 3) | ((c & 0xFF) >> 3));
}
static inline float klemm(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

struct Leinwand {
  uint16_t *buf = nullptr;
  static const int S = LW_S;
  int ox = 0, oy = 0, w = 480 * S, h = 480 * S;        // Ausschnitt des Bildes, den diese Leinwand trägt
  int kx0 = 0, ky0 = 0, kx1 = 480 * S, ky1 = 480 * S;  // Beschnitt (Bildkoordinaten, Ende exklusiv)

  void init(uint16_t *b, int x, int y, int bw, int bh) {
    buf = b; ox = x * S; oy = y * S; w = bw * S; h = bh * S; volleFlaeche();
  }
  void volleFlaeche() { kx0 = ox; ky0 = oy; kx1 = ox + w; ky1 = oy + h; }
  bool ganz() const { return ox == 0 && oy == 0 && w == 480 * S && h == 480 * S; }
  void beschnitt(int x0, int y0, int x1, int y1) {
    x0 *= S; y0 *= S; x1 *= S; y1 *= S;
    kx0 = x0 > ox ? x0 : ox; ky0 = y0 > oy ? y0 : oy;
    kx1 = x1 < ox + w ? x1 : ox + w; ky1 = y1 < oy + h ? y1 : oy + h;
  }
  inline uint16_t *an(int x, int y) { return buf + (ox + w - 1 - x) * h + (y - oy); }
  inline bool drin(int x, int y) const { return x >= kx0 && x < kx1 && y >= ky0 && y < ky1; }

  // Mischt Farbe c mit Deckung a (0..256) in das Pixel.
  inline void misch(int x, int y, uint16_t c, int a) {
    if (a <= 0 || !drin(x, y)) return;
    uint16_t *p = an(x, y);
    if (a >= 256) { *p = c; return; }
    uint16_t z = *p;
    int r = ((z >> 11) * (256 - a) + (c >> 11) * a) >> 8;
    int g = (((z >> 5) & 63) * (256 - a) + ((c >> 5) & 63) * a) >> 8;
    int b = ((z & 31) * (256 - a) + (c & 31) * a) >> 8;
    *p = (uint16_t)((r << 11) | (g << 5) | b);
  }
  // Dasselbe direkt am Pixel, wenn der Beschnitt schon geprüft ist
  static inline void mischP(uint16_t *p, uint16_t c, int a) {
    if (a <= 0) return; if (a >= 256) { *p = c; return; }
    uint16_t z = *p;
    int r = ((z >> 11) * (256 - a) + (c >> 11) * a) >> 8;
    int g = (((z >> 5) & 63) * (256 - a) + ((c >> 5) & 63) * a) >> 8;
    int b = ((z & 31) * (256 - a) + (c & 31) * a) >> 8;
    *p = (uint16_t)((r << 11) | (g << 5) | b);
  }
  static inline void absP(uint16_t *p, float d, uint16_t c) { if (d >= 0.5f) return; mischP(p, c, d <= -0.5f ? 256 : (int)((0.5f - d) * 256)); }
  // Deckung aus vorzeichenbehaftetem Abstand (negativ = innen).
  inline void abstand(int x, int y, float d, uint16_t c) {
    if (d >= 0.5f) return;
    misch(x, y, c, d <= -0.5f ? 256 : (int)((0.5f - d) * 256));
  }

  void flaeche(int x, int y, int fw, int fh, uint16_t c) { flaechePx(x * S, y * S, fw * S, fh * S, c); }
  void flaechePx(int x, int y, int fw, int fh, uint16_t c) {
    int x0 = x > kx0 ? x : kx0, x1 = x + fw < kx1 ? x + fw : kx1;
    int y0 = y > ky0 ? y : ky0, y1 = y + fh < ky1 ? y + fh : ky1;
    if (x0 >= x1 || y0 >= y1) return;
    for (int xx = x0; xx < x1; xx++) {
      uint16_t *p = an(xx, y0);
      for (int yy = y0; yy < y1; yy++) *p++ = c;
    }
  }
  void fuellen(uint16_t c) { flaechePx(ox, oy, w, h, c); }

  // Grenzen eines Rahmens auf den Beschnitt begrenzen.
  bool kasten(float x0, float y0, float x1, float y1, int &a, int &b, int &cc, int &d) {
    a = (int)floorf(x0); b = (int)floorf(y0); cc = (int)ceilf(x1); d = (int)ceilf(y1);
    if (a < kx0) a = kx0;
    if (b < ky0) b = ky0;
    if (cc > kx1) cc = kx1;
    if (d > ky1) d = ky1;
    return a < cc && b < d;
  }

  // Abgerundetes Rechteck, gefüllt.
  void rund(float x, float y, float rw, float rh, float r, uint16_t c) {
    x *= S; y *= S; rw *= S; rh *= S; r *= S;
    int a, b, e, f;
    if (!kasten(x - 1, y - 1, x + rw + 1, y + rh + 1, a, b, e, f)) return;
    float mx = x + rw / 2, my = y + rh / 2, hx = rw / 2 - r, hy = rh / 2 - r;
    for (int xx = a; xx < e; xx++) {
      float qx = fabsf(xx + 0.5f - mx) - hx; uint16_t *p = an(xx, b); bool voll = r >= 0.5f && qx <= r - 0.5f;
      for (int yy = b; yy < f; yy++, p++) {
        float qy = fabsf(yy + 0.5f - my) - hy;
        if (qy <= 0) { if (voll) { *p = c; continue; } float d = (qx > 0 ? qx : qx > qy ? qx : qy) - r; absP(p, d, c); continue; }
        if (qx <= 0) { absP(p, qy - r, c); continue; }
        absP(p, sqrtf(qx * qx + qy * qy) - r, c);
      }
    }
  }
  // Abgerundetes Rechteck halb durchsichtig darüberlegen (Deckung al von 256) -
  // Rückmeldung beim Drücken eines Knopfs.
  void hauch(float x, float y, float rw, float rh, float r, uint16_t c, int al) {
    x *= S; y *= S; rw *= S; rh *= S; r *= S;
    int a, b, e, f;
    if (!kasten(x, y, x + rw, y + rh, a, b, e, f)) return;
    float mx = x + rw / 2, my = y + rh / 2, hx = rw / 2 - r, hy = rh / 2 - r;
    for (int xx = a; xx < e; xx++) for (int yy = b; yy < f; yy++) {
      float qx = fabsf(xx + 0.5f - mx) - hx, qy = fabsf(yy + 0.5f - my) - hy;
      float ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0;
      float d = sqrtf(ax * ax + ay * ay) + (qx > qy ? (qx < 0 ? qx : 0) : (qy < 0 ? qy : 0)) - r;
      if (d < 0.5f) misch(xx, yy, c, d <= -0.5f ? al : (int)((0.5f - d) * al));
    }
  }
  // Karte: 1 px Rand in Farbe rand, innen grund - wie border + background in CSS.
  void karte(float x, float y, float rw, float rh, float r, uint16_t grund, uint16_t rand) {
    rund(x, y, rw, rh, r, rand);
    rund(x + 1, y + 1, rw - 2, rh - 2, r - 1, grund);
  }

  void scheibe(float cx, float cy, float r, uint16_t c) {
    cx *= S; cy *= S; r *= S;
    int a, b, e, f;
    if (!kasten(cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1, a, b, e, f)) return;
    float ri = r > 0.6f ? (r - 0.51f) * (r - 0.51f) : -1, ro = (r + 0.51f) * (r + 0.51f);
    for (int xx = a; xx < e; xx++) { uint16_t *p = an(xx, b); float dx = xx + 0.5f - cx, x2 = dx * dx;
      for (int yy = b; yy < f; yy++, p++) { float dy = yy + 0.5f - cy, q = x2 + dy * dy;
        if (q <= ri) *p = c; else if (q < ro) absP(p, sqrtf(q) - r, c); } }
  }
  // Quadrate der Abstände, zwischen denen ein Ring sicher leer (i0, a1) bzw. sicher voll ist (i1 … a0): nur an den
  // Kanten braucht es die Wurzel (21.12., gleiche Pixel wie vorher)
  struct Band { float i0, i1, a0, a1; Band(float r, float h) { auto q = [](float v) { return v > 0 ? v * v : -1.0f; };
    i0 = q(r - h - 0.51f); i1 = r - h + 0.51f > 0 ? q(r - h + 0.51f) : 0; a0 = q(r + h - 0.51f); a1 = q(r + h + 0.51f); } };
  // Kreislinie mit Mittelradius r und Strichstärke s (wie SVG stroke).
  void ring(float cx, float cy, float r, float s, uint16_t c) {
    cx *= S; cy *= S; r *= S; s *= S;
    float ra = r + s / 2;
    int a, b, e, f;
    if (!kasten(cx - ra - 1, cy - ra - 1, cx + ra + 1, cy + ra + 1, a, b, e, f)) return;
    float hs = s / 2; Band B(r, hs);
    for (int xx = a; xx < e; xx++) { uint16_t *p = an(xx, b); float dx = xx + 0.5f - cx, x2 = dx * dx;
      for (int yy = b; yy < f; yy++, p++) { float dy = yy + 0.5f - cy, q = x2 + dy * dy;
        if (q <= B.i0 || q >= B.a1) continue;
        if (q >= B.i1 && q <= B.a0) *p = c; else absP(p, fabsf(sqrtf(q) - r) - s / 2, c); } }
  }
  // Bogen mit runden Enden. Winkel in Grad, 0 = oben, im Uhrzeigersinn,
  // a1 > a0. Entspricht einem SVG-Strich mit stroke-linecap="round".
  void bogen(float cx, float cy, float r, float s, float a0, float a1, uint16_t c) {
    if (a1 - a0 >= 359.9f) { ring(cx, cy, r, s, c); return; }
    if (a1 <= a0) return;
    cx *= S; cy *= S; r *= S; s *= S;
    float ra = r + s / 2, hs = s / 2;
    float w0 = a0 * (float)M_PI / 180, w1 = a1 * (float)M_PI / 180;
    float k0x = cx + r * sinf(w0), k0y = cy - r * cosf(w0);
    float k1x = cx + r * sinf(w1), k1y = cy - r * cosf(w1);
    int a, b, e, f;
    if (!kasten(cx - ra - 1, cy - ra - 1, cx + ra + 1, cy + ra + 1, a, b, e, f)) return;
    Band B(r, hs); const float span = a1 - a0, sx0 = sinf(w0), sy0 = -cosf(w0), sx1 = sinf(w1), sy1 = -cosf(w1), rand = 0.05f;
    for (int xx = a; xx < e; xx++) { uint16_t *p = an(xx, b); float px = xx + 0.5f, dx = px - cx, x2 = dx * dx;
      for (int yy = b; yy < f; yy++, p++) {
        float py = yy + 0.5f, dy = py - cy, q = x2 + dy * dy;
        if (q <= B.i0 || q >= B.a1) continue;
        // Seite zu Anfangs- und Endstrahl per Kreuzprodukt; nur im schmalen Rand entscheidet der Winkel
        float ka = sx0 * dy - sy0 * dx, ke = dx * sy1 - dy * sx1; int in;
        if (fabsf(ka) < rand || fabsf(ke) < rand) in = -1; else in = span <= 180 ? (ka > 0 && ke > 0) : (ka > 0 || ke > 0);
        if (in < 0) { float wi = atan2f(dx, -dy) * 180 / (float)M_PI; if (wi < 0) wi += 360;
          float rel = wi - a0; while (rel < 0) rel += 360; while (rel >= 360) rel -= 360; in = rel <= span; }
        if (in) { if (q >= B.i1 && q <= B.a0) *p = c; else absP(p, fabsf(sqrtf(q) - r) - hs, c); continue; }
        float q0 = (px - k0x) * (px - k0x) + (py - k0y) * (py - k0y), q1 = (px - k1x) * (px - k1x) + (py - k1y) * (py - k1y);
        if (q1 < q0) q0 = q1;
        if (q0 < (hs + 0.51f) * (hs + 0.51f)) absP(p, sqrtf(q0) - hs, c);
      } }
  }

  static inline float strecke(float px, float py, float x0, float y0, float x1, float y1) {
    float vx = x1 - x0, vy = y1 - y0, wx = px - x0, wy = py - y0;
    float l = vx * vx + vy * vy, t = l > 0 ? (wx * vx + wy * vy) / l : 0;
    t = klemm(t, 0, 1);
    float dx = wx - t * vx, dy = wy - t * vy;
    return sqrtf(dx * dx + dy * dy);
  }
  // Einzelne Strecke direkt, ohne die Nachbarprüfung des Linienzugs (gleiche Pixel wie polylinie mit n = 2;
  // spart Rechenzeit bei den laufenden Strichen, Copilot 13.12.)
  void linie(float x0, float y0, float x1, float y1, float s, uint16_t c) {
    x0 *= S; y0 *= S; x1 *= S; y1 *= S; s *= S;
    float hs = s / 2;
    int a, b, e, f;
    if (!kasten(fminf(x0, x1) - hs - 1, fminf(y0, y1) - hs - 1,
                fmaxf(x0, x1) + hs + 1, fmaxf(y0, y1) + hs + 1, a, b, e, f)) return;
    for (int xx = a; xx < e; xx++) for (int yy = b; yy < f; yy++) {
      float d = strecke(xx + 0.5f, yy + 0.5f, x0, y0, x1, y1);
      if (d <= hs + 0.5f) abstand(xx, yy, d - hs, c);
    }
  }
  static const float *gross(const float *p, int n) {          // Punkte in Bildpunkte umrechnen
    if (S == 1) return p;
    static float q[1024]; if (n > 512) n = 512;
    for (int i = 0; i < 2 * n; i++) q[i] = p[i] * S;
    return q;
  }
  // Linienzug mit runden Ecken und Enden. Jedes Pixel gehört dem nächstgelegenen
  // Teilstück; so wird an Knicken nichts doppelt gemischt.
  void polylinie(const float *p, int n, float s, uint16_t c, bool zu) {
    if (n < 2) return;
    p = gross(p, n); s *= S;
    int teile = zu ? n : n - 1;
    float hs = s / 2;
    for (int i = 0; i < teile; i++) {
      float x0 = p[2 * i], y0 = p[2 * i + 1];
      float x1 = p[2 * ((i + 1) % n)], y1 = p[2 * ((i + 1) % n) + 1];
      int a, b, e, f;
      if (!kasten(fminf(x0, x1) - hs - 1, fminf(y0, y1) - hs - 1,
                  fmaxf(x0, x1) + hs + 1, fmaxf(y0, y1) + hs + 1, a, b, e, f)) continue;
      for (int xx = a; xx < e; xx++) for (int yy = b; yy < f; yy++) {
        float px = xx + 0.5f, py = yy + 0.5f;
        float d = strecke(px, py, x0, y0, x1, y1);
        if (d > hs + 0.5f) continue;
        bool eigen = true;
        for (int j = i - 3; j <= i + 3 && eigen; j++) {
          if (j == i) continue;
          int jj = j;
          if (zu) jj = ((j % teile) + teile) % teile; else if (j < 0 || j >= teile) continue;   // auch bei 2 Punkten nie negativ
          float dj = strecke(px, py, p[2 * jj], p[2 * jj + 1],
                             p[2 * ((jj + 1) % n)], p[2 * ((jj + 1) % n) + 1]);
          if (dj < d || (dj == d && jj < i)) eigen = false;
        }
        if (eigen) abstand(xx, yy, d - hs, c);
      }
    }
  }
  // Gefülltes Vieleck (gerade-ungerade-Regel), Kanten weich.
  void vieleck(const float *p, int n, uint16_t c) {
    p = gross(p, n);
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < n; i++) {
      x0 = fminf(x0, p[2 * i]); x1 = fmaxf(x1, p[2 * i]);
      y0 = fminf(y0, p[2 * i + 1]); y1 = fmaxf(y1, p[2 * i + 1]);
    }
    int a, b, e, f;
    if (!kasten(x0 - 1, y0 - 1, x1 + 1, y1 + 1, a, b, e, f)) return;
    for (int xx = a; xx < e; xx++) for (int yy = b; yy < f; yy++) {
      float px = xx + 0.5f, py = yy + 0.5f, d = 1e9f;
      bool innen = false;
      for (int i = 0, j = n - 1; i < n; j = i++) {
        float xi = p[2 * i], yi = p[2 * i + 1], xj = p[2 * j], yj = p[2 * j + 1];
        if (((yi > py) != (yj > py)) && (px < (xj - xi) * (py - yi) / (yj - yi) + xi)) innen = !innen;
        float dd = strecke(px, py, xi, yi, xj, yj);
        if (dd < d) d = dd;
      }
      abstand(xx, yy, innen ? -d : d, c);
    }
  }

  // ---------- Text ----------
  // UTF-8 lesen, ohne je über das Stringende zu gehen (Copilot 13.12.: ein abgeschnittener WLAN-Name kann mit
  // 0xC3 0x00 enden, früher wurde das Nullbyte als Folgebyte verbraucht). Ungültiges wird zu '?', aber nur das
  // eine Byte bzw. die gültigen Folgebytes werden übersprungen.
  static uint32_t naechstes(const char *&s) {
    uint8_t c = (uint8_t)*s;
    if (c == 0) return 0;
    s++;
    if (c < 0x80) return c;
    int n; uint32_t cp, minimum;
    if (c >= 0xC2 && c <= 0xDF) { n = 1; cp = c & 0x1F; minimum = 0x80; }
    else if (c >= 0xE0 && c <= 0xEF) { n = 2; cp = c & 0x0F; minimum = 0x800; }
    else if (c >= 0xF0 && c <= 0xF4) { n = 3; cp = c & 0x07; minimum = 0x10000; }
    else return '?';
    for (int i = 0; i < n; i++) {
      uint8_t b = (uint8_t)*s;
      if ((b & 0xC0) != 0x80) return '?';          // auch das Nullbyte am Ende: hier stehen bleiben
      s++; cp = (cp << 6) | (b & 0x3F);
    }
    if (cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return '?';
    return cp;
  }
  static const Glyphe *suche(const Schrift &f, uint32_t cp) {
    // Die Zeichentabelle beginnt mit den 95 ASCII-Zeichen (prüft tools/schriften_packen.py): direkt nachschlagen
    if (!f.cps && cp >= 32 && cp < 127) return &f.gl[cp - 32];
    const uint16_t *tab = f.cps ? f.cps : G_CPS; int lo = f.cps ? 0 : 95, hi = f.n - 1;
    while (lo <= hi) {
      int m = (lo + hi) / 2;
      if (tab[m] == cp) return &f.gl[m];
      if (tab[m] < cp) lo = m + 1; else hi = m - 1;
    }
    return cp == '?' ? nullptr : suche(f, '?');
  }
  // tab: Ziffern in fester Breite (tabular-nums), für Werte, die sich ändern
  static float breiteRoh(const char *s, const char *ende, const Schrift &f, bool tab) {
    float b = 0;
    while (*s && (!ende || s < ende)) {
      uint32_t cp = naechstes(s); const Glyphe *g = suche(f, cp);
      if (g) b += (tab && cp >= '0' && cp <= '9' ? f.ziffer : g->vor) / 16.0f;
    }
    return b;
  }
  // Einheiten hinter Zahlen sind überall kleiner (Eugen 8.12. und 23.12.): „690 W“, „64%“, „– W“, aber auch mitten im Text
  // und in Klammern: „1,86 kWh gespeichert“, „46 % (1,77 kWh)“, „noch 5 h 6 min“. Gleiche Schriftfamilie und Farbe.
  // Welche Schrift die kleinere ist, legt seiten.h fest (einheitSchrift).
  static inline const Schrift *(*einheitSchrift)(const Schrift &) = nullptr;
  // Länge der Einheit, die bei p beginnt (0 = keine). s = Anfang des ganzen Textes
  static int einheitBei(const char *s, const char *p) {
    static const char *EINH[] = {"W", "kW", "Wh", "kWh", "Wp", "Wc", "%", "\xC2\xB0" "C", "V", "mV", "A", "mA", "Ah", "h", "min",
                                 "\xD0\x92\xD1\x82", "\xD0\xBA\xD0\x92\xD1\x82", "\xD0\xBA\xD0\x92\xD1\x82\xC2\xB7\xD1\x87", "\xD0\xBC\xD0\x92", "\xD0\x92", "\xD1\x87", "\xD0\xBC\xD0\xB8\xD0\xBD"};
    if (p == s) return 0;
    const bool leer = p[-1] == ' '; const char *z = leer ? p - 2 : p - 1;
    if (z < s) return 0;
    const bool strich = leer && z - s >= 2 && !memcmp(z - 2, "\xE2\x80\x93", 3);                 // „– W“: kein Wert
    if (!strich && !(*z >= '0' && *z <= '9')) return 0;
    for (const char *e : EINH) {
      const int n = strlen(e); if (strncmp(p, e, n)) continue;
      const char nach = p[n]; if (nach && nach != ' ' && nach != ')') continue;                    // nur ganze Wörter
      if (leer || !strcmp(e, "%")) return n;
    }
    return 0;
  }
  // Beginn der Einheit am Ende des Textes oder -1
  static int einheitAb(const char *s) {
    for (const char *p = s; *p; p++) { const int n = einheitBei(s, p); if (n && !p[n]) return (int)(p - s); }
    return -1;
  }
  // Zerlegt einen Text in Stücke normaler Größe und Einheiten; fn(Anfang, Ende, Schrift, Ziffern fest, Abstand vom Anfang)
  template <class F> static float teile(const char *s, const Schrift &f, bool tab, F fn) {
    const Schrift *k = einheitSchrift ? einheitSchrift(f) : nullptr;
    float x = 0; const char *a = s, *p = s;
    if (k && k != &f) while (*p) {
      const int n = einheitBei(s, p); if (!n) { p++; continue; }
      const char *ende = p[-1] == ' ' ? p - 1 : p;                                                 // das Leerzeichen davor gehört zur Einheit
      if (ende > a) { fn(a, ende, f, tab, x); x += breiteRoh(a, ende, f, tab); }
      if (ende < p) x += breiteRoh(" ", nullptr, *k, false);
      fn(p, p + n, *k, false, x); x += breiteRoh(p, p + n, *k, false);
      a = p += n;
    }
    if (*a) { const char *e = a + strlen(a); fn(a, e, f, tab, x); x += breiteRoh(a, e, f, tab); }
    return x;
  }
  // Breite, wie text() sie zeichnet, samt kleinerer Einheiten
  static float breite(const char *s, const Schrift &f, bool tab = false) { return teile(s, f, tab, [](const char *, const char *, const Schrift &, bool, float) {}); }
  // Schreibt ab Grundlinie y. anker: 0 links, 1 mitte, 2 rechts. Gibt die Breite zurück.
  float text(float x, float y, const char *s, const Schrift &f, uint16_t c, int anker = 0, bool tab = false) {
    const float b = breite(s, f, tab);
    if (anker == 1) x -= b / 2; else if (anker == 2) x -= b;
    teile(s, f, tab, [&](const char *t, const char *ende, const Schrift &g, bool z, float ab) { textRoh(x + ab, y, t, g, c, z, ende); });
    return b;
  }
  float textRoh(float x, float y, const char *s, const Schrift &f, uint16_t c, bool tab, const char *ende = nullptr) {
    float cx = x;
    int gy = (int)lroundf(y * S);
    while (*s && (!ende || s < ende)) {
      uint32_t cp = naechstes(s);
      const Glyphe *g = suche(f, cp);
      if (!g) continue;
      bool z = tab && cp >= '0' && cp <= '9';
      float vor = (z ? f.ziffer : g->vor) / 16.0f;
      int gx = (int)lroundf((cx + (z ? (vor - g->vor / 16.0f) / 2 : 0)) * S) + g->xo, oy0 = gy + g->yo;
      // Gepackt (siehe schrift.h), spaltenweise wie der Bildspeicher: Leeres überspringen, Volles am Stück füllen
      { const uint8_t *q = f.px + g->ofs; int hi = 1; uint8_t by = 0;
        auto nib = [&]() -> int { if (hi) { by = *q++; hi = 0; return by >> 4; } hi = 1; return by & 15; };
        const int W = g->w, H = g->h; int k = 0, r = 0;
        if (gx + W > kx0 && gx < kx1 && oy0 + H > ky0 && oy0 < ky1)
        while (k < W) {
          int v = nib(), l = (v == 0 || v == 15) ? nib() + 1 : 1;
          if (v == 0) { r += l; while (r >= H) { r -= H; k++; } continue; }
          while (l > 0) {
            int m = H - r < l ? H - r : l, x = gx + k;
            if (x >= kx0 && x < kx1) {
              int y0 = oy0 + r, y1 = y0 + m; if (y0 < ky0) y0 = ky0; if (y1 > ky1) y1 = ky1;
              if (y0 < y1) { uint16_t *p = an(x, y0); if (v == 15) for (int y = y0; y < y1; y++) *p++ = c; else mischP(p, c, v * 17); }
            }
            r += m; l -= m; if (r >= H) { r = 0; k++; }
          }
        } }
      cx += vor;
    }
    return cx - x;
  }
};
