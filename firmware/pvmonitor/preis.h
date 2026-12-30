// Börsenpreis für heute und morgen in Viertelstunden (Eugen 30.12.: auch am Display). Hier nur das Lesen der Antworten, ohne Netz,
// damit es sich am PC prüfen lässt. Alles, was nicht vollständig und plausibel ist, gilt als nicht da: Dann steht am Netzkreis „– ct“.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct PreisTag { int64_t t0 = 0; int n = 0; float w[100]; };      // t0: Mitternacht (Unixzeit), w: ct/kWh; 92, 96 oder 100 Werte

// Gleiche Reihenfolge wie ZONEN in texte.h; Spanien fehlt, dafür gibt es keine freie Lizenz
static const char *const PREIS_ZONE[] = {"DE-LU", "AT", "CH", "NL", "FR", "BE", nullptr};
static const int PREIS_SMARD[] = {4169, 4170, 259, 256, 254, 4996, 0};
static inline bool preisLand(int land) { return land >= 0 && land < 7 && PREIS_ZONE[land]; }

// Energy-Charts: "unix_seconds":[…],"price":[…]; SMARD: "series":[[Millisekunden, Preis oder null],…]. Beide in EUR/MWh.
static bool preisLesen(const char *json, int64_t t0, int64_t t1, PreisTag &z) {
  const int n = (int)((t1 - t0) / 900);
  if (n < 92 || n > 100) return false;
  const char *a = strstr(json, "\"series\""), *b = nullptr; const bool smard = a != nullptr;
  if (smard) { a = strchr(a, '['); if (!a) return false; a++; }
  else {
    if (!strstr(json, "CC BY 4.0") || !strstr(json, "EUR / MWh")) return false;
    a = strstr(json, "\"unix_seconds\""); b = strstr(json, "\"price\"");
    if (!a || !b || !(a = strchr(a, '[')) || !(b = strchr(b, '['))) return false;
    a++; b++;
  }
  auto leer = [](const char *&p) { while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; };
  auto zahl = [&](const char *&p, float &w) {                       // Zahl oder null
    leer(p); if (!strncmp(p, "null", 4)) { p += 4; w = NAN; leer(p); return true; }
    char *e; w = strtof(p, &e); if (e == p) return false; p = e; leer(p); return true;
  };
  PreisTag r; r.t0 = t0; r.n = n; for (float &w : r.w) w = NAN;
  auto fuelle = [&](int64_t von, int64_t dauer, float w) {
    if (!(w > -10000 && w < 100000)) return;
    for (int64_t t = von; t < von + dauer; t += 900) if (t >= t0 && t < t1) r.w[(t - t0) / 900] = w / 10;
  };
  int64_t vor = 0, dauer = 3600; float vorW = NAN; bool ende = false;
  while (!ende) {
    float w; leer(a);
    if (smard) { if (*a != '[') break; a++; leer(a); }
    char *e; int64_t t = strtoll(a, &e, 10); if (e == a || t <= 0 || t > 100000000000000LL) break; a = e; leer(a);
    if (smard) {
      t /= 1000; if (*a != ',') break; a++;
      if (!zahl(a, w) || *a != ']') break;
      a++; leer(a); ende = *a != ','; a++;
    } else {
      if (!zahl(b, w)) break;
      ende = *a != ',' || *b != ','; a++; b++;
    }
    if (vor) { if (t <= vor) break; dauer = t - vor < 900 ? 900 : t - vor > 3600 ? 3600 : t - vor; fuelle(vor, dauer, vorW); }
    vor = t; vorW = w;
  }
  if (vor) fuelle(vor, dauer, vorW);
  for (int i = 0; i < n; i++) if (isnan(r.w[i])) return false;
  z = r; return true;
}
static float preisWert(const PreisTag &p, int64_t t) {
  return p.n && t >= p.t0 && t < p.t0 + p.n * 900LL ? p.w[(t - p.t0) / 900] : NAN;
}
