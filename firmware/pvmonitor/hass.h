// Home Assistant als Quelle (Eugen 1.1.2027): Das Display meldet sich im WLAN so, wie es ESPHome-Geräte tun. Home Assistant bietet
// es dann von selbst zum Hinzufügen an, baut die Verbindung auf und schickt jeden gewünschten Wert, sobald er sich ändert. Das
// Display hat dabei keinen Zugang zu Home Assistant und liest nur mit.
// Welche Werte es sind, steht in vier Textfeldern des Geräts („PV Quelle …“); die App füllt sie aus. Je Feld Einträge mit „;“:
//   [-]sensor.name[*Faktor][@kWh]   „-“ dreht das Vorzeichen um, Faktor z. B. 1000 bei kW, @ = Akku-Größe zum Gewichten des Ladestands
// Vorzeichen wie im Energie-Dashboard: Akku + = gibt ab, Netz + = Bezug. Gerechnet wird wie haRechnen() in www/index.html.
// Eigene Umsetzung des offen beschriebenen Protokolls (Port 6053: 0, Länge, Art, Protobuf). Ohne Arduino, damit am PC prüfbar.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "daten.h"

#define HA_IP "ha"                                       // steht in den Einstellungen an der Stelle der IP-Adresse
#define HA_PRODUKT "Home Assistant"

struct Hass {
  enum { SOLAR, AKKU, SOC, NETZ, SONNE, FELDER = 4 };
  static const int WERTE = 20;
  struct Wert { char id[80]; float faktor, kwh, w; uint8_t art, stand; bool gebeten; };   // stand: 0 nie gemeldet, 1 Zahl, 2 gerade kein Wert
  char feld[FELDER][256] = {};
  Wert v[WERTE] = {}; int n = 0;
  char name[32] = "pv-monitor", mac[18] = "", fw[16] = "0";
  bool geaendert = false;                                // Felder neu beschrieben: dauerhaft sichern
  // Verbindung
  void (*sende)(const uint8_t *, size_t) = nullptr;
  bool verbunden = false, schluss = false, angemeldet = false, abo = false;   // schluss: bitte trennen; abo: Home Assistant will wissen, welche Werte
  uint32_t zuletzt = 0, aboZeit = 0;
  uint8_t rx[700]; size_t rn = 0; uint32_t weg = 0;      // weg: so viele Byte einer zu langen Nachricht noch überlesen

  // ---------- Zuordnung ----------
  static bool idOk(const char *s) {
    const char *p = strchr(s, '.'); if (!p || p == s || !p[1]) return false;
    for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '_' || *s == '.')) return false;
    return true;
  }
  void lesen() {                                         // Felder → Liste; schon bekannte Werte bleiben stehen
    static Wert alt[WERTE]; memcpy(alt, v, sizeof alt); const int an = n; n = 0;
    auto dazu = [&](const char *id, int art, float fk, float kwh) {
      if (n >= WERTE || !idOk(id)) return;
      for (int i = 0; i < n; i++) if (v[i].art == art && !strcmp(v[i].id, id)) return;
      Wert &x = v[n++]; x = Wert(); snprintf(x.id, sizeof x.id, "%s", id); x.art = art; x.faktor = fk; x.kwh = kwh; x.w = NAN;
      for (int i = 0; i < an; i++) if (!strcmp(alt[i].id, id)) { x.w = alt[i].w; x.stand = alt[i].stand; x.gebeten = alt[i].gebeten; }
    };
    for (int a = 0; a < FELDER; a++) for (const char *p = feld[a]; *p;) {
      const char *e = strchr(p, ';'); const size_t l = e ? (size_t)(e - p) : strlen(p);
      char t[120]; if (l && l < sizeof t) {
        memcpy(t, p, l); t[l] = 0; char *s = t; while (*s == ' ') s++;
        float fk = 1, kwh = 0; if (*s == '-') { fk = -1; s++; }
        if (char *k = strchr(s, '@')) { kwh = strtof(k + 1, nullptr); *k = 0; }
        if (char *m = strchr(s, '*')) { const float x = strtof(m + 1, nullptr); if (x > 0 && x <= 1e6f) fk *= x; *m = 0; }
        for (size_t i = strlen(s); i && s[i - 1] == ' ';) s[--i] = 0;
        dazu(s, a, fk, kwh > 0 && kwh < 1000 ? kwh : 0);
      }
      if (!e) break;
      p = e + 1;
    }
    if (n) dazu("sun.sun", SONNE, 1, 0);
  }
  bool gewaehlt(int art) const { for (int i = 0; i < n; i++) if (v[i].art == art) return true; return false; }

  // ---------- Rechnen ----------
  bool nacht() const { for (int i = 0; i < n; i++) if (v[i].art == SONNE && v[i].stand) return v[i].w == 0; return true; }   // Sonne unbekannt: fehlender Solarwert gilt als 0
  // NAN = nicht gewählt oder mindestens einer fehlt gerade
  float summe(int art) const {
    float s = 0, g = 0; bool da = false;
    for (int i = 0; i < n; i++) if (v[i].art == art) {
      float x = v[i].stand == 1 ? v[i].w * v[i].faktor : NAN;
      if (art == SOC) { if (isnan(x)) continue; const float k = gewichtet() ? v[i].kwh : 1; s += x * k; g += k; da = true; continue; }
      if (isnan(x)) { if (art == SOLAR && nacht()) x = 0; else return NAN; }
      s += x; da = true;
    }
    return !da ? NAN : art == SOC ? s / g : s;
  }
  bool gewichtet() const { bool b = false; for (int i = 0; i < n; i++) if (v[i].art == SOC) { if (!(v[i].kwh > 0)) return false; b = true; } return b; }
  bool werte(Werte &w, uint32_t jetzt) const {
    w.leeren();
    if (!verbunden || !abo || !gewaehlt(AKKU)) return false;
    // Gleich nach dem Verbinden kommen die Werte nacheinander: kurz warten, sonst stünde eine halbe Summe da
    if (jetzt - aboZeit < 3000) for (int i = 0; i < n; i++) if (!v[i].stand && v[i].art != SONNE) return false;
    const bool solDa = gewaehlt(SOLAR); float sol = summe(SOLAR); const float akku = summe(AKKU), soc = summe(SOC), netz = summe(NETZ);
    if (isnan(akku) && isnan(soc)) return false;
    if (sol < 0) sol = 0;
    snprintf(w.produkt, sizeof w.produkt, "%s", HA_PRODUKT);
    if (!isnan(sol)) w.f[F_SOLAR] = roundf(sol);
    if (!isnan(soc)) w.f[F_SOC] = soc < 0 ? 0 : soc > 100 ? 100 : roundf(soc);
    if (!isnan(akku)) {
      const float laden = akku < 0 ? roundf(-akku) : 0, entladen = akku > 0 ? roundf(akku) : 0; w.f[F_LADEN] = laden; w.f[F_ENTLADEN] = entladen;
      if (!solDa || !isnan(sol)) { const float ab = (solDa ? roundf(sol) : 0) + entladen - laden; w.f[F_HOME] = ab > 0 ? ab : 0; w.f[F_GRID] = ab < 0 ? -ab : 0; }
    }
    if (gewichtet()) { float k = 0; for (int i = 0; i < n; i++) if (v[i].art == SOC) k += v[i].kwh; if (k >= 0.2f && k <= 200) w.wh = (int)lroundf(k * 1000); }
    if (!isnan(netz)) w.netzEigen = roundf(netz);
    return w.da = true;
  }

  // ---------- Nachrichten schreiben ----------
  struct Aus {
    uint8_t b[640]; size_t n = 0;
    void var(uint32_t x) { while (x > 127 && n < sizeof b) { b[n++] = (uint8_t)(x | 128); x >>= 7; } if (n < sizeof b) b[n++] = (uint8_t)x; }
    void zahl(int nr, uint32_t x) { var(nr << 3); var(x); }
    void fest(int nr, uint32_t x) { var(nr << 3 | 5); for (int i = 0; i < 4 && n < sizeof b; i++) b[n++] = (uint8_t)(x >> (8 * i)); }
    void text(int nr, const char *t) { const size_t l = strlen(t); if (!l || n + l + 6 > sizeof b) return; var(nr << 3 | 2); var((uint32_t)l); memcpy(b + n, t, l); n += l; }
  };
  void raus(int art, const Aus &a) {
    if (!sende) return;
    static uint8_t t[660]; Aus k; k.var(0); k.var((uint32_t)a.n); k.var(art);
    memcpy(t, k.b, k.n); memcpy(t + k.n, a.b, a.n); sende(t, k.n + a.n);   // in einem Stück, sonst gehen zwei Pakete auf die Reise
  }
  void feldStand(int i) { Aus a; a.fest(1, 0x50560001u + i); a.text(2, feld[i]); raus(98, a); }
  void bitten() {                                        // die noch nicht verlangten Werte nennen
    if (!abo) return;
    for (int i = 0; i < n; i++) if (!v[i].gebeten) {
      bool schon = false; for (int k = 0; k < i; k++) schon |= !strcmp(v[k].id, v[i].id);
      v[i].gebeten = true; if (schon) continue;
      Aus a; a.text(1, v[i].id); raus(39, a);
    }
  }

  // ---------- Nachrichten lesen ----------
  struct Ein {
    const uint8_t *p, *e; bool ok = true;
    Ein(const uint8_t *a, const uint8_t *b) : p(a), e(b) {}
    uint32_t var() { uint32_t x = 0; for (int s = 0; p < e; s += 7) { const uint8_t c = *p++; if (s < 32) x |= (uint32_t)(c & 127) << s; if (!(c & 128)) return x; if (s > 56) break; } ok = false; return 0; }
  };
  // Zeichenkette Nr. nr herausholen; fest: dazu das 32-Bit-Feld 1
  static bool textAus(const uint8_t *d, size_t l, int nr, char *ziel, size_t max, uint32_t *fest = nullptr) {
    Ein x(d, d + l); ziel[0] = 0; bool da = false;
    while (x.p < x.e) {
      const uint32_t k = x.var(); if (!x.ok) return false;
      if ((k & 7) == 0) x.var();
      else if ((k & 7) == 5) { if (x.e - x.p < 4) return false; if (fest && k >> 3 == 1) *fest = x.p[0] | x.p[1] << 8 | x.p[2] << 16 | (uint32_t)x.p[3] << 24; x.p += 4; }
      else if ((k & 7) == 1) { if (x.e - x.p < 8) return false; x.p += 8; }
      else if ((k & 7) == 2) { const uint32_t m = x.var(); if (!x.ok || m > (size_t)(x.e - x.p)) return false; if ((int)(k >> 3) == nr) { if (m >= max) return false; memcpy(ziel, x.p, m); ziel[m] = 0; da = true; } x.p += m; }
      else return false;
      if (!x.ok) return false;
    }
    return da;
  }
  static bool zahlAus(const char *t, float &w) { char *e; w = strtof(t, &e); while (*e == ' ') e++; return e != t && !*e && isfinite(w); }
  void meldung(const uint8_t *d, size_t l) {             // 40: ein Wert
    char id[80], t[40], at[8]; if (!textAus(d, l, 1, id, sizeof id)) return;
    textAus(d, l, 3, at, sizeof at); if (at[0]) return;
    if (!textAus(d, l, 2, t, sizeof t)) t[0] = 0;
    for (int i = 0; i < n; i++) if (!strcmp(v[i].id, id)) {
      if (v[i].art == SONNE) { v[i].w = strcmp(t, "below_horizon") ? 1 : 0; v[i].stand = 1; continue; }
      float w; if (zahlAus(t, w)) { v[i].w = w; v[i].stand = 1; } else v[i].stand = 2;
    }
  }
  void nachricht(uint32_t art, const uint8_t *d, size_t l) {
    Aus a;
    switch (art) {
      case 1: a.zahl(1, 1); a.zahl(2, 12); a.text(3, "PV-Monitor"); a.text(4, name); angemeldet = true; raus(2, a); break;
      case 3: raus(4, a); break;                         // ältere Fassungen melden sich mit leerem Passwort an
      case 5: raus(6, a); schluss = true; break;
      case 7: raus(8, a); break;
      case 9: a.text(2, name); a.text(3, mac); a.text(4, "2026.12.0"); a.text(6, "ESP32-S3"); a.text(8, "PV-Monitor.Display"); a.text(9, fw); a.text(12, "PV-Monitor"); a.text(13, "PV-Monitor"); raus(10, a); break;
      case 11: {
        static const char *const NAME[FELDER] = {"PV Quelle Solar", "PV Quelle Akku", "PV Quelle Ladestand", "PV Quelle Netz"};
        static const char *const OBJ[FELDER] = {"pv_quelle_solar", "pv_quelle_akku", "pv_quelle_ladestand", "pv_quelle_netz"};
        for (int i = 0; i < FELDER; i++) { Aus f; f.text(1, OBJ[i]); f.fest(2, 0x50560001u + i); f.text(3, NAME[i]); f.zahl(7, 1); f.zahl(9, 255); raus(97, f); }   // 7 = gehört zur Einrichtung, nicht aufs Dashboard
        raus(19, a); break;
      }
      case 20: for (int i = 0; i < FELDER; i++) feldStand(i); break;
      case 38: abo = true; aboZeit = zuletzt; for (int i = 0; i < n; i++) v[i].gebeten = false; bitten(); break;
      case 40: meldung(d, l); break;
      case 99: {
        static char t[256]; uint32_t nr = 0; const bool da = textAus(d, l, 2, t, sizeof t, &nr); nr -= 0x50560001u;
        if (nr >= FELDER) break;
        if (!da) t[0] = 0;
        if (strcmp(feld[nr], t)) { snprintf(feld[nr], sizeof feld[nr], "%s", t); geaendert = true; lesen(); bitten(); }
        feldStand(nr); break;
      }
    }
  }
  void neu(uint32_t jetzt) { verbunden = true; schluss = angemeldet = abo = false; rn = 0; weg = 0; zuletzt = jetzt; for (int i = 0; i < n; i++) { v[i].stand = 0; v[i].gebeten = false; } }
  void getrennt() { verbunden = abo = angemeldet = false; }
  void empfangen(const uint8_t *d, size_t l, uint32_t jetzt) {
    zuletzt = jetzt;
    while (l && !schluss) {
      if (weg) { const size_t k = l < weg ? l : weg; d += k; l -= k; weg -= k; continue; }
      const size_t k = l < sizeof rx - rn ? l : sizeof rx - rn; memcpy(rx + rn, d, k); rn += k; d += k; l -= k;
      size_t ab = 0;
      while (ab < rn && !schluss) {
        if (rx[ab] != 0) { schluss = true; break; }      // verschlüsselt oder gar kein Home Assistant
        Ein x(rx + ab + 1, rx + rn); const uint32_t m = x.var(), art = x.ok ? x.var() : 0;
        if (!x.ok) { if (rn - ab > 11) schluss = true; break; }     // Kopf noch unvollständig
        const size_t kopf = x.p - (rx + ab), da = rn - ab - kopf;
        if (m > 2000000) { schluss = true; break; }
        if (m <= da) { nachricht(art, x.p, m); ab += kopf + m; }
        else if (kopf + m > sizeof rx) { weg = m - da; ab = rn; }   // zu lang für uns, und nichts davon brauchen wir
        else break;
      }
      if (ab) { memmove(rx, rx + ab, rn - ab); rn -= ab; }
    }
    if (schluss) rn = 0;
  }
};
