#pragma once
// Werte aus dem lokalen Bericht des SolarFlow (GET /properties/report) und die
// Rechnungen, die die App daraus macht. Ohne Arduino-Abhängigkeit.
//
// Ein Feld, das der Bericht nicht enthält, bleibt NAN - nicht 0. So kann die
// Anzeige "nicht gemeldet" von "gemeldet: 0" unterscheiden, wie die App auch.

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "modell.h"

enum Feld {
  F_SOLAR, F_PV1, F_PV2, F_PV3, F_PV4, F_PV5, F_PV6,
  F_HOME, F_GRID, F_LADEN, F_ENTLADEN, F_SOC, F_REST, F_TEMP,
  F_ACMODE, F_INLIMIT, F_OUTLIMIT, F_SOCSET, F_MINSOC, F_INVMAX, F_CHGMAX,
  F_RSSI, F_PACKNUM, F_FAULT, F_ISERR, F_HEAT, F_DERATE,
  F_OFFMODE, F_OFFPOWER, F_FANMODE, F_FANSPEED, F_SOCSTATUS, F_SOCLIMIT,
  F_ANZ
};
static const char *const FELD_NAMEN[F_ANZ] = {
  "solarInputPower", "solarPower1", "solarPower2", "solarPower3", "solarPower4", "solarPower5", "solarPower6",
  "outputHomePower", "gridInputPower", "outputPackPower", "packInputPower", "electricLevel", "remainOutTime",
  "hyperTmp", "acMode", "inputLimit", "outputLimit", "socSet", "minSoc", "inverseMaxPower",
  "chargeMaxLimit", "rssi", "packNum", "faultLevel", "is_error", "heatState", "derateFlag",
  "gridOffMode", "gridOffPower", "Fanmode", "Fanspeed", "socStatus", "socLimit"
};
enum PackFeld { P_MAXTEMP, P_MAXVOL, P_MINVOL, P_TOTALVOL, P_BATCUR, P_POWER, P_SOC, P_STATE, P_HEIZ, P_TYP, P_ANZ };
static const char *const PACK_NAMEN[P_ANZ] = {
  "maxTemp", "maxVol", "minVol", "totalVol", "batcur", "power", "socLevel", "state", "heatState", "packType"
};

// Akkumodule eines Speichers: das eingebaute und jedes angesteckte (z. B. AB2000L) ist ein eigener
// Eintrag in "packData", mit eigenem Ladestand und eigenen Zellen. Höchstens 6 (Datenblätter).
static const int PACK_MAX = 6;
// vollTag = wann zuletzt voll (JJJJMMTT, weiß nur der PV-Monitor): 0 = noch nie gesehen, −1 = nicht anzeigen (App-Vorschau)
struct Pack { float v[P_ANZ]; char sn[24]; int wh; int32_t vollTag; };
// Größe eines Moduls aus dem Anfang seiner Seriennummer, wie in Zendures eigener Integration (Zendure-HA,
// device.py). Unbekannt: 1920 Wh, das häufigste. Gleich packWh() in www/index.html.
static int packWh(const char *sn, float typ, const char *produkt) {
  switch (sn[0]) {
    case 'A': return strlen(sn) > 3 && sn[3] == '3' ? 2400 : 960;                      // AIO 2400 / AB1000
    case 'B': return typ == 70 && strstr(produkt, "4000") ? 8000 : 960;                // 4000 Mix (intern) / AB1000S
    case 'F': case 'G': return 2880;                                                   // AB3000, AB3000L
    case 'J': return 2400;                                                             // 2400 AC+, 2400 Pro (intern)
  }
  return 1920;                                                                         // C: AB2000, S, X, L
}

// Verkaufsname eines Moduls, ebenfalls aus der Seriennummer (Zendure-HA; CO4A = AB2000L aus der Zendure-App,
// 17.12.2026). Leer, wenn unbekannt oder fest eingebaut ohne eigenen Namen: dann heißt es einfach „Akku n“.
static inline const char *packModell(const char *sn, float typ, const char *produkt) {
  char v = strlen(sn) > 3 ? sn[3] : 0;
  switch (sn[0]) {
    case 'A': return v == '3' ? "AIO 2400" : "AB1000";
    case 'B': return packWh(sn, typ, produkt) == 8000 ? "" : "AB1000S";
    case 'C': return v == 'A' ? "AB2000L" : v == 'E' ? "AB2000X" : v == 'F' ? "AB2000S" : "AB2000";   // CO4H = AB2000 (André, Zendure-App 21.12.)
    case 'F': return "AB3000";
    case 'G': return "AB3000L";
    case 'J': return "AB2400Pro";                                                      // eingebaut in 2400 AC+ und 2400 Pro; so nennt ihn der Speicher selbst (Manfred, Device.GetVer 30.12.)
  }
  return "";
}

struct Werte {
  bool da = false;
  char produkt[32] = "";
  char sn[40] = "";
  float f[F_ANZ];
  float pk[P_ANZ];                       // alle Module zusammen, siehe verdichte()
  Pack pack[PACK_MAX]; int packs = 0; int wh = 0;   // Module einzeln, Gesamtgröße in Wh
  float netzEigen = NAN;                 // misst der Speicher das Netz selbst (Anker): + Bezug, − Einspeisung
  void leeren() {
    da = false; produkt[0] = sn[0] = 0; netzEigen = NAN;
    for (int i = 0; i < F_ANZ; i++) f[i] = NAN;
    for (int i = 0; i < P_ANZ; i++) pk[i] = NAN;
    packs = wh = 0;
    for (Pack &p : pack) { for (float &x : p.v) x = NAN; p.sn[0] = 0; p.wh = 0; p.vollTag = -1; }
  }
  Werte() { leeren(); }
  bool hat(int i) const { return !isnan(f[i]); }
  float n2(int i) const { return isnan(pk[i]) ? 0 : pk[i]; }
  float n(int i) const { return isnan(f[i]) ? 0 : f[i]; }   // wie "?? 0" in der App
};

// ---------- kleiner JSON-Leser ----------
// Liest nur, was gebraucht wird: product, sn, alle Zahlen unter "properties"
// und je Eintrag von "packData". Alles andere wird überlesen.
struct JsonLeser {
  const char *s; Werte *w; bool fehler = false; int tiefe = 0, packNr = 0;
  // Schutz gegen tief verschachtelte Antworten fremder Geräte (Stapelüberlauf) – Prüfung 6.12.
  struct Ebene { int &t; Ebene(int &x) : t(x) { t++; } ~Ebene() { t--; } };
  enum { OBEN, EIGENSCH, PACKLISTE, PACK, SONST };
  void leer() { while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++; }
  bool zeichen(char c) { leer(); if (*s == c) { s++; return true; } return false; }
  void kette(char *ziel, int max) {
    int n = 0;
    if (*s != '"') { fehler = true; return; }
    s++;
    while (*s && *s != '"') {
      char c = *s++;
      if (c == '\\' && *s) { c = *s++; if (c == 'u') { for (int i = 0; i < 4 && *s; i++) s++; c = '?'; } }
      if (ziel && n < max - 1) ziel[n++] = c;
    }
    if (*s == '"') s++; else fehler = true;
    if (ziel) ziel[n] = 0;
  }
  void wert(int ort, const char *schluessel) {
    leer();
    if (*s == '{') {
      Ebene e(tiefe); if (tiefe > 12) { fehler = true; return; }
      s++;
      int innen = SONST;
      if (ort == OBEN && schluessel && !strcmp(schluessel, "properties")) innen = EIGENSCH;
      if (ort == PACKLISTE && packNr < PACK_MAX) { innen = PACK; w->packs = packNr + 1; }
      if (ort == -1) innen = OBEN;
      if (zeichen('}')) return;
      do {
        leer(); char k[32]; kette(k, sizeof k); if (fehler) return;
        if (!zeichen(':')) { fehler = true; return; }
        wert(innen, k); if (fehler) return;
      } while (zeichen(','));
      if (!zeichen('}')) fehler = true;
    } else if (*s == '[') {
      Ebene e(tiefe); if (tiefe > 12) { fehler = true; return; }
      s++;
      int innen = (ort == OBEN && schluessel && !strcmp(schluessel, "packData")) ? PACKLISTE : SONST;
      if (zeichen(']')) return;
      int i = 0;
      do { if (innen == PACKLISTE) packNr = i; wert(innen, "#"); i++; if (fehler) return; } while (zeichen(','));
      if (!zeichen(']')) fehler = true;
    } else if (*s == '"') {
      if (ort == OBEN && !strcmp(schluessel, "product")) kette(w->produkt, sizeof w->produkt);
      else if (ort == OBEN && !strcmp(schluessel, "sn")) kette(w->sn, sizeof w->sn);
      else if (ort == PACK && !strcmp(schluessel, "sn")) kette(w->pack[packNr].sn, sizeof w->pack[packNr].sn);
      else kette(nullptr, 0);
    } else {
      float v = NAN;
      if (!strncmp(s, "true", 4)) { v = 1; s += 4; }
      else if (!strncmp(s, "false", 5)) { v = 0; s += 5; }
      else if (!strncmp(s, "null", 4)) { s += 4; }
      else { char *e; v = strtof(s, &e); if (e == s) { fehler = true; return; } s = e; }
      if (!isfinite(v) || fabsf(v) > 1e7f) v = NAN;   // unsinnige Werte nicht zeichnen
      if (ort == EIGENSCH) {
        for (int i = 0; i < F_ANZ; i++) if (!strcmp(schluessel, FELD_NAMEN[i])) { w->f[i] = v; break; }
      } else if (ort == PACK) {
        for (int i = 0; i < P_ANZ; i++) if (!strcmp(schluessel, PACK_NAMEN[i])) { w->pack[packNr].v[i] = v; break; }
      }
    }
  }
};
// Alle Module eines Speichers zu einem Satz Werte: Zellen vom Modul mit der größten Spreizung,
// Temperatur unter 0 °C die kälteste, sonst die wärmste, Strom und Leistung addiert.
static void verdichte(Werte &w) {
  float spr = -1, warm = NAN, kalt = NAN; w.wh = 0;
  for (int i = 0; i < w.packs; i++) {
    Pack &p = w.pack[i]; const float *v = p.v;
    p.wh = packWh(p.sn, v[P_TYP], w.produkt); w.wh += p.wh;
    if (v[P_MAXVOL] - v[P_MINVOL] > spr) { spr = v[P_MAXVOL] - v[P_MINVOL]; w.pk[P_MAXVOL] = v[P_MAXVOL]; w.pk[P_MINVOL] = v[P_MINVOL]; w.pk[P_TOTALVOL] = v[P_TOTALVOL]; }
    else if (isnan(w.pk[P_TOTALVOL])) w.pk[P_TOTALVOL] = v[P_TOTALVOL];
    if (v[P_MAXTEMP] > 0) { warm = fmaxf(warm, v[P_MAXTEMP]); kalt = fminf(kalt, v[P_MAXTEMP]); }
    float a = v[P_BATCUR] > UM_VORZEICHEN16BITGRENZE ? v[P_BATCUR] - UM_VORZEICHEN16BITABZUG : v[P_BATCUR];
    if (!isnan(a)) w.pk[P_BATCUR] = w.n2(P_BATCUR) + a;
    if (!isnan(v[P_POWER])) w.pk[P_POWER] = w.n2(P_POWER) + v[P_POWER];
  }
  w.pk[P_MAXTEMP] = kalt < UM_TEMPOFFSETZEHNTELKELVIN ? kalt : warm;
  // Meldet der Speicher mehr Module als Einträge, zählen die übrigen mit der üblichen Größe
  if (w.n(F_PACKNUM) > w.packs && w.f[F_PACKNUM] <= 16) w.wh += ((int)w.f[F_PACKNUM] - w.packs) * 1920;
}
// true, wenn der Text ein Bericht eines Speichers war (mit "properties").
static bool leseBericht(const char *text, Werte &w) {
  w.leeren();
  JsonLeser j; j.s = text; j.w = &w;
  j.wert(-1, nullptr);
  bool eigensch = false;
  for (int i = 0; i < F_ANZ; i++) if (w.hat(i)) eigensch = true;
  w.da = !j.fehler && eigensch;
  if (w.da) verdichte(w);
  return w.da;
}

// AC-gekoppelte Speicher (2400 AC/AC+, 1600 AC+, Mix AC+) haben keinen Solareingang, melden die
// Felder aber trotzdem, immer mit 0 (2400 AC+, Bericht vom 18.12.2026). Dann so tun, als fehlten sie:
// kein leerer Solarzweig, und beim Zusammenrechnen nehmen sie den echten Eingängen keinen Platz weg.
// Meldet so ein Gerät doch einmal Solarleistung, bleibt alles stehen. Gleich acOhneSolar() in www/index.html.
static void acOhneSolar(Werte &w) {
  bool ac = false;
  for (const char *s = w.produkt; *s; s++) if ((s[0] | 32) == 'a' && (s[1] | 32) == 'c' && (s[2] | 32) != 'e') ac = true;
  if (!ac) return;
  for (int i = F_SOLAR; i <= F_PV6; i++) if (w.n(i) != 0) return;
  for (int i = F_SOLAR; i <= F_PV6; i++) w.f[i] = NAN;
}

// ---------- mehrere Speicher ----------
// Alle gewählten Speicher werden zu einem Bericht zusammengerechnet; Fluss, Zustand und Verlauf
// merken davon nichts. Gleiche Rechnung wie fasseZusammen() in www/index.html.
//  Leistungen: Summe, Laden und Entladen gegeneinander verrechnet
//  Ladestand und Grenzen in %: nach Größe (Wh) gewichtet
//  Temperatur, Zellen, Störung, WLAN: der kritischste Speicher
// da[i] = false: antwortet gerade nicht. Seine PV-Eingänge behalten ihren Platz (Strich statt Zahl),
// sonst würde PV3 plötzlich zu PV1. capWh = eingetragene Gesamtkapazität, 0 = aus den Packs.
static const int SP_MAX = 4;                              // JoJo hat vier 800 Plus (Forum 20.12.); gleich in www/index.html
// Ein SolarFlow 800 läuft auch ganz ohne Akku (Michael, 1.1.2027): packNum 0, Ladestand 0, dazu meist eine Störung, weil der Akku fehlt.
// Nur dieses Modell: Bei allen mit eingebautem Akku wäre das ein Defekt, die Störung muss dann stehen bleiben (Forum 36150). Gleich akkuLos() in www/index.html
static bool istSf800(const char *p) {                            // „solarFlow800“, Groß- und Kleinschreibung und Leerzeichen egal
  const char *m = "solarflow800";
  for (; *p; p++) { if (*p == ' ') continue; if ((*p >= 'A' && *p <= 'Z' ? *p + 32 : *p) != *m) return false; m++; }
  return !*m;
}
static bool akkuLos(const Werte &w) { return istSf800(w.produkt) && w.hat(F_PACKNUM) && w.f[F_PACKNUM] == 0 && !w.packs && !(w.n(F_SOC) > 0); }
static int fasseZusammen(const Werte *w, const bool *da, int n, float capWh, Werte &aus) {
  aus.leeren();
  int anz = 0; float summe = 0;
  auto groesse = [&](int i) { return (float)(akkuLos(w[i]) ? 0 : w[i].wh > 0 ? w[i].wh : 1920); };   // ohne Akku zählt sein Ladestand 0 % nicht mit
  for (int i = 0; i < n; i++) if (da[i]) { if (!anz++) { memcpy(aus.produkt, w[i].produkt, sizeof aus.produkt); memcpy(aus.sn, w[i].sn, sizeof aus.sn); } summe += groesse(i); aus.wh += w[i].wh; }
  if (!anz) return 0;
  aus.da = true;
  auto rechne = [&](int feld, char art) {
    float e = NAN, gew = 0;
    for (int i = 0; i < n; i++) if (da[i] && w[i].hat(feld) && !(feld == F_FAULT && akkuLos(w[i]))) {
      float v = w[i].f[feld], p = groesse(i);
      if (art == 'g') { e = (isnan(e) ? 0 : e) + v * p; gew += p; }
      else if (isnan(e)) e = v;
      else if (art == '+') e += v;
      else if (art == '>') e = fmaxf(e, v);
      else if (art == '<') e = fminf(e, v);
      else if (e != v) e = -1;                        // '=': uneinig
    }
    aus.f[feld] = art == 'g' ? (gew > 0 ? floorf(e / gew + 0.5f) : isnan(e) ? NAN : 0) : art == '=' && e == -1 ? NAN : e;
  };
  static const uint8_t SUMME[] = {F_SOLAR, F_HOME, F_GRID, F_LADEN, F_ENTLADEN, F_INLIMIT, F_OUTLIMIT, F_INVMAX, F_CHGMAX, F_PACKNUM, F_OFFPOWER}; for (int f : SUMME) rechne(f, '+');
  static const uint8_t MITTEL[] = {F_SOC, F_SOCSET, F_MINSOC}; for (int f : MITTEL) rechne(f, 'g');
  static const uint8_t HOECHST[] = {F_TEMP, F_FAULT, F_ISERR, F_HEAT, F_DERATE, F_FANMODE, F_FANSPEED, F_SOCSTATUS}; for (int f : HOECHST) rechne(f, '>');
  rechne(F_RSSI, '<'); rechne(F_OFFMODE, '<'); rechne(F_ACMODE, '=');   // Off-Grid gilt erst als aus (2), wenn alle Dosen aus sind
  // Ein Speicher lädt, der andere entlädt: es zählt, was unterm Strich bleibt
  float netto = aus.n(F_LADEN) - aus.n(F_ENTLADEN);
  if (aus.hat(F_LADEN)) aus.f[F_LADEN] = fmaxf(0, netto);
  if (aus.hat(F_ENTLADEN)) aus.f[F_ENTLADEN] = fmaxf(0, -netto);
  // PV-Eingänge durchzählen; passen nicht alle in PV1–PV6, bleibt nur die Summe
  int platz = 0;
  for (int i = 0; i < n; i++) {
    int letzter = -1;
    for (int k = 0; k < 6; k++) if (w[i].hat(F_PV1 + k)) letzter = k;
    for (int k = 0; k <= letzter; k++, platz++) if (platz < 6 && da[i]) aus.f[F_PV1 + platz] = w[i].f[F_PV1 + k];
  }
  if (platz > 6) for (int k = 0; k < 6; k++) aus.f[F_PV1 + k] = NAN;
  // Restzeit selbst rechnen: Inhalt über der Entladegrenze durch die gesamte Entladeleistung
  if (aus.n(F_ENTLADEN) > 0) {
    float wh = 0, mal = capWh > 0 && anz == n && summe > 0 ? capWh / summe : 1;
    for (int i = 0; i < n; i++) if (da[i]) wh += fmaxf(0, w[i].n(F_SOC) - w[i].n(F_MINSOC) / 10) / 100 * mal * groesse(i);
    aus.f[F_REST] = floorf(wh / aus.f[F_ENTLADEN] * 60);
  }
  // Zellen: der Pack mit der größten Spreizung. Packtemperatur: unter 0 °C die kälteste, sonst die wärmste
  float spr = -1, warm = NAN, kalt = NAN;
  for (int i = 0; i < n; i++) if (da[i]) {
    const float *p = w[i].pk;
    if (p[P_MAXVOL] - p[P_MINVOL] > spr) { spr = p[P_MAXVOL] - p[P_MINVOL]; static const uint8_t ZELLE[] = {P_MAXVOL, P_MINVOL, P_TOTALVOL}; for (int k : ZELLE) aus.pk[k] = p[k]; }
    if (!isnan(p[P_MAXTEMP]) && p[P_MAXTEMP] > 0) { warm = isnan(warm) ? p[P_MAXTEMP] : fmaxf(warm, p[P_MAXTEMP]); kalt = isnan(kalt) ? p[P_MAXTEMP] : fminf(kalt, p[P_MAXTEMP]); }
  }
  aus.pk[P_MAXTEMP] = kalt < UM_TEMPOFFSETZEHNTELKELVIN ? kalt : warm;
  return anz;
}

// ---------- Anker Solarbank 4 Pro (Modbus TCP, Eugen 21.12.) ----------
// Lokal nur über Modbus TCP, Port 502, Eingangsregister (Funktion 04), Geräteadresse 1. Registerliste aus der
// offiziellen Home-Assistant-Integration von Anker (anker-charging/ha-anker-solix-official), gleich für
// Solarbank 4 E5000 Pro, Max, Max AC, XE. INT32 mit dem höheren Wort zuerst. Nur lesen.
// In der Anker-App einschalten: Start (Haus) → Zahnrad → Einstellungen für externe Steuerung → Modbus TCP (stromspeicherguide.de, 12/2026).
static const int ANKER_PORT = 502;
static const uint16_t ANKER_A = 10000, ANKER_A_ANZ = 20;   // Status, PV, Akku, Haus, Netz, Ladestand
static const uint16_t ANKER_B = 10208, ANKER_B_ANZ = 44;   // AC-Ausgang (10208) … Nennkapazität (10250)
static const uint16_t ANKER_MODELL = 32768, ANKER_MODELL_ANZ = 5;
static const uint16_t ANKER_SN = 10100, ANKER_SN_ANZ = 12;
// Modell aus der Seriennummer: 17 Zeichen -> Stelle 4–7, 16 Zeichen -> Stelle 4–6. Zuordnung wie Ankers Anbindung (config/*.yaml, 21.12.2026),
// gleich ankerName() in DiscoveryPlugin.java. Unbekannt: nur „Anker Solarbank“.
static const char *ankerName(const uint16_t *r) {
  char sn[ANKER_SN_ANZ * 2 + 1]; int n = 0;
  for (int i = 0; i < ANKER_SN_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? r[i] & 255 : r[i] >> 8; if (z > 32 && z < 127) sn[n++] = z; }
  sn[n] = 0;
  static const char *const MOD[][2] = { { "DMWH", "Solarbank Max AC" }, { "DMXU", "Solarbank Max AC" }, { "E25H", "Solarbank Max AC" },
    { "DN7M", "Solarbank 4 Pro" }, { "DPM4", "Solarbank 4 Pro" }, { "DMY6", "Solarbank Max" }, { "DN9U", "Solarbank Max" }, { "DPTK", "Solarbank Max" },
    { "DNMT", "XE" }, { "DPP5", "XE" }, { "DNN4", "XE" }, { "DNMS", "XE AC" }, { "DPP4", "XE AC" }, { "DNN3", "XE AC" },
    { "DRE4", "XE" }, { "E3DS", "XE" }, { "DLSF", "Power Dock" }, { "DKL5", "Power Dock" }, { "DM4F", "Power Dock" } };   // Power Dock: dieselben Register, meldet die ganze Anlage (Eugen 31.12.)
  static char name[32];
  if (n == 17) for (auto &m : MOD) if (!strncmp(sn + 3, m[0], 4)) { snprintf(name, sizeof name, "Anker %s", m[1]); return name; }
  return "Anker Solarbank";
}
static inline int32_t ankerI32(const uint16_t *r) { return (int32_t)(((uint32_t)r[0] << 16) | r[1]); }
// a = 20 Register ab 10000, b = 44 ab 10208 (oder nullptr), modell = Text aus 32768 (oder nullptr)
static bool ankerWerte(const uint16_t *a, const uint16_t *b, const char *modell, Werte &w, const char *name = nullptr, bool ohneFremd = false) {
  w.leeren();
  // Fremd-PV (10004) weglassen, wenn sie schon als eigene Solarquelle gemessen wird, sonst zählt derselbe Strom doppelt
  // (Matthias, 29.12.: Smart Plug 71 W und 10004 = 80 W). Wann, sagt ankerOhneFremd() in pvmonitor.ino bzw. www/index.html.
  const int32_t pv = ankerI32(a + 2), fremd = ohneFremd ? 0 : ankerI32(a + 4), akku = ankerI32(a + 8), haus = ankerI32(a + 10), netz = ankerI32(a + 12);
  const int soc = a[14];
  auto ok = [](int32_t x) { return x > -100000 && x < 100000; };
  bool wert = false; for (int i = 0; i < ANKER_A_ANZ; i++) if (a[i]) wert = true;       // lauter 0: ein anderes Modbus-Gerät
  if (!wert || soc > 100 || !ok(pv) || !ok(fremd) || !ok(akku) || !ok(haus) || !ok(netz)) return false;   // kein solcher Speicher
  snprintf(w.produkt, sizeof w.produkt, "%s", name && *name ? name : "Anker Solarbank");
  if (modell && *modell) snprintf(w.sn, sizeof w.sn, "%s", modell);
  w.f[F_SOLAR] = (float)(pv > 0 ? pv : 0) + (fremd > 0 ? fremd : 0);
  w.f[F_PV1] = w.f[F_SOLAR];                           // nur die Summe, als ein Eingang
  w.f[F_SOC] = (float)soc;
  w.f[F_LADEN] = akku < 0 ? (float)-akku : 0;         // + Entladen, − Laden
  w.f[F_ENTLADEN] = akku > 0 ? (float)akku : 0;
  // Abgabe ans Haus: der AC-Ausgang, wenn gemeldet; sonst aus der Bilanz (Solar + Entladen − Laden)
  float ac = b ? (float)ankerI32(b) : NAN;
  if (b && !ok(ankerI32(b))) ac = NAN;
  // Der AC-Ausgang kommt ohne Vorzeichen: Max AC lädt mit 3530 W aus dem Netz und meldet +3530 (Bericht vom 26.12.). Die Richtung
  // ergibt sich aus der Bilanz des Geräts. Fremd-PV am Smart Meter zählt zu Solar, also auch zur Abgabe, sonst fehlt sie beim Haus.
  const float bilanz = (float)(pv > 0 ? pv : 0) + w.f[F_ENTLADEN] - w.f[F_LADEN];
  ac = (isnan(ac) ? bilanz : bilanz > 0 ? fabsf(ac) : -fabsf(ac)) + (fremd > 0 ? fremd : 0);
  w.f[F_HOME] = ac > 0 ? ac : 0;
  w.f[F_GRID] = ac < 0 ? -ac : 0;                      // lädt der Speicher aus dem Netz
  if (b) { uint32_t e = ((uint32_t)b[42] << 16) | b[43]; if (e > 0 && e < 2000) w.wh = (int)(e * 100); }   // ÷10 kWh
  // Netz misst die Solarbank über ihren Smart Meter; ohne Zähler steht dort 0 und Hausverbrauch wie Abgabe
  if (netz != 0 || haus > 0) w.netzEigen = (float)netz;
  if (ohneFremd) acOhneSolar(w);                       // reines AC-Gerät: dann ist es gar keine Solarquelle
  w.da = true;
  return true;
}
// Ladegrenzen (Ankers config/*.yaml, 27.12.; an keinem Gerät geprüft): Halteregister, Funktion 3, nur gelesen. Welche es gibt, sagt
// Eingangsregister 32775: Bit 0 Lade-, Bit 1 Entladegrenze, Bit 2 Notstromreserve, Bit 3 Reserve an/aus. koennen = 0xFFFF: nicht gemeldet.
static const uint16_t ANKER_KANN = 32775, ANKER_GRENZEN = 60000, ANKER_GRENZEN_ANZ = 4;   // laden bis, entladen bis, Reserve, Reserve an
static void ankerGrenzen(uint16_t koennen, const uint16_t *r, Werte &w) {
  if ((koennen & 2) && r[1] <= 50) {
    int unten = r[1]; if ((koennen & 12) == 12 && r[3] == 1 && r[2] > unten && r[2] <= 100) unten = r[2];   // Reserve an: bis dort wird entladen
    w.f[F_MINSOC] = unten * 10.0f;
  }
  if ((koennen & 1) && r[0] >= 50 && r[0] <= 100) w.f[F_SOCSET] = r[0] * 10.0f;
}
static bool istAnker(const char *produkt) { return produkt && !strncmp(produkt, "Anker", 5); }
// Das Power Dock fasst alle Anker-Speicher zusammen. Daneben noch einen davon zu wählen, zählte ihn doppelt.
static bool istDock(const char *produkt) { return produkt && !strcmp(produkt, "Anker Power Dock"); }

// ---------- Solakon ONE, FoxESS MQ2200 und Avocado 22 Pro (Modbus TCP, Eugen 31.12.) ----------
// Baugleiche Balkonspeicher. Port 502, Geräteadresse 1, Halteregister (Funktion 3), nur gelesen. Register und Vorzeichen nach
// openHAB (Binding modbus.foxinverter, an einem Solakon ONE geprüft), evcc, openWB und Solakons eigener Home-Assistant-Anbindung.
// An KEINEM Gerät mit PV-Monitor geprüft. Manche Register dazwischen lassen sich nicht lesen, darum kleine Blöcke.
// Gleich in DiscoveryPlugin.java (foxLesen) und index.html (foxRechnen).
static const uint16_t FOX_MODELL = 30000, FOX_MODELL_ANZ = 16;
enum { FX_PV, FX_AC, FX_NETZ, FX_DOSE, FX_AKKU, FX_TEIL, FX_SOC, FX_BLOECKE };
static const uint16_t FOX_BLOCK[FX_BLOECKE][2] = { {39118, 2}, {39134, 8}, {39168, 2}, {39216, 2}, {39237, 2}, {39279, 8}, {39424, 1} };
enum { FL_ZAEHLER, FL_GRENZEN, FL_GROESSE, FL_BLOECKE };                // ändert sich selten, höchstens einmal je Minute
static const uint16_t FOX_LANGSAM[FL_BLOECKE][2] = { {38801, 1}, {46609, 5}, {37635, 1} };
struct FoxRoh { uint16_t r[FX_BLOECKE][8], l[FL_BLOECKE][8]; uint8_t da = 0, lda = 0; };   // Bit = Block gelesen
// Name aus dem Modelltext (30000); nullptr = nicht diese Bauart, z. B. ein großer FoxESS-Hybridwechselrichter
static const char *foxName(const uint16_t *r) {
  char t[FOX_MODELL_ANZ * 2 + 1]; int n = 0;
  for (int i = 0; i < FOX_MODELL_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? r[i] & 255 : r[i] >> 8; if (z >= 'a' && z <= 'z') z -= 32; if (z > 32 && z < 127 && z != '-') t[n++] = z; }
  t[n] = 0;
  if (strstr(t, "WF3000") || strstr(t, "SOLAKONONEPRO")) return "Solakon ONE Pro";
  if (strstr(t, "SOLAKON")) return "Solakon ONE";
  if (strstr(t, "AVOCADO")) return "FoxESS Avocado 22 Pro";
  if (strstr(t, "MQ2200")) return "FoxESS MQ2200";
  return nullptr;
}
static bool istFox(const char *produkt) { return produkt && (!strncmp(produkt, "Solakon", 7) || !strncmp(produkt, "FoxESS", 6)); }
static bool istMarstek(const char *produkt) { return produkt && !strncmp(produkt, "Marstek", 7); }
static bool istHa(const char *produkt) { return produkt && !strcmp(produkt, "Home Assistant"); }         // Werte kommen aus Home Assistant (Eugen 1.1.2027)
static bool istEco(const char *produkt) { return produkt && !strncmp(produkt, "EcoFlow", 7); }
static bool istAecc(const char *produkt) { return produkt && !strcmp(produkt, "Speicher (AECC)"); }
static bool istInd(const char *produkt) { return produkt && !strncmp(produkt, "Indevolt", 8); }
static bool istSun(const char *produkt) { return produkt && !strncmp(produkt, "SunEnergyXT", 11); }
static bool istFremdSp(const char *produkt) { return istEco(produkt) || istAecc(produkt) || istInd(produkt) || istSun(produkt); }   // siehe fremd.h (Eugen 2.1.2027)
static bool istModbusSp(const char *produkt) { return istAnker(produkt) || istFox(produkt) || istMarstek(produkt) || istHa(produkt) || istFremdSp(produkt); }   // Speicher ohne Zendures Webserver

// ---------- Marstek Venus A, D und E 3.0 (Modbus TCP am LAN-Anschluss, Eugen 31.12.) ----------
// Port 502, Geräteadresse 1, Halteregister (Funktion 3), nur gelesen. Quellen: sphings79/marstek-modbus-suite (Registerliste gegen die Marstek-
// Firmware geprüft, an Venus A und D gemessen), ViperRNMC/marstek_venus_modbus, evcc. An KEINEM Gerät mit PV-Monitor geprüft. Regeln:
// - Nur diese Register, einzeln bzw. als dieser Block: Lücken und fremde Register können das Modbus des Speichers anhalten. 32302 nie als 32 Bit.
// - Der Speicher nimmt nur EINE Verbindung an. Hängt Home Assistant dauerhaft daran, bekommen wir keine Werte.
// - Alle fünf Minuten schweigt er für rund vier Sekunden (Firmware 150, Meldung an die Cloud); das ist kein Ausfall.
// - Er ruft sich jede Sekunde per UDP an Port 12345 aus: 0x01 0x02 "50|VNSD-0|…". So wird er erkannt, ohne ihn zu fragen.
// Lade- und Entladegrenze nennt er nicht, auch keinen Wert vom Zähler. Gleich in DiscoveryPlugin.java (venusLesen) und index.html (venusRechnen).
static const uint16_t MK_RUF = 12345, MK_MODELL = 31000, MK_MODELL_ANZ = 10;
enum { MK_DC, MK_AC, MK_SOC, MK_DOSE, MK_PV, MK_BLOECKE };               // MK_PV zuletzt, nur Venus A und D
static const uint16_t MK_BLOCK[MK_BLOECKE][2] = { {30001, 1}, {30006, 1}, {32104, 1}, {32302, 1}, {30037, 4} };
static const uint16_t MK_SOC_E3 = 34002;                                // Venus E 3.0: Zehntel-Prozent; bei A und D wäre das nur der erste Akku
enum { ML_GROESSE, ML_TEMP, ML_RSSI, ML_DOSE_V, ML_BLOECKE };           // ändert sich selten, höchstens einmal je Minute
static const uint16_t MK_LANGSAM[ML_BLOECKE][2] = { {32105, 1}, {35000, 1}, {30303, 1}, {32300, 1} };
struct VenusRoh { uint16_t r[MK_BLOECKE][4], l[ML_BLOECKE]; uint8_t da = 0, lda = 0; };
// Modellkennung aus 31000 oder dem Rundruf („VNSE3-0“); nullptr = nicht (sicher) lesbar, z. B. Venus C und E 2.0 am RS485-Adapter
static const char *venusName(const char *t) {
  return !strncmp(t, "VNSE3", 5) ? "Marstek Venus E 3.0" : !strncmp(t, "VNSA", 4) ? "Marstek Venus A" : !strncmp(t, "VNSD", 4) ? "Marstek Venus D" : nullptr;
}
static bool venusMitPv(const char *name) { return !strcmp(name, "Marstek Venus A") || !strcmp(name, "Marstek Venus D"); }
static const char *venusRuf(const uint8_t *p, int n) {                  // Rundruf auswerten
  if (n < 8 || p[0] != 1 || p[1] != 2) return nullptr;
  int i = 2; while (i < n && p[i] != '|') i++;
  char t[12]; int k = 0; for (i++; i < n && p[i] != '|' && k < 11; i++) t[k++] = p[i];
  t[k] = 0; return i < n && p[i] == '|' ? venusName(t) : nullptr;
}
static bool venusWerte(const VenusRoh &x, const char *name, Werte &w) {
  w.leeren();
  const bool pvDa = venusMitPv(name); const int muss = 1 << MK_DC | 1 << MK_AC | 1 << MK_SOC | (pvDa ? 1 << MK_PV : 0);
  if ((x.da & muss) != muss) return false;
  const float soc = strcmp(name, "Marstek Venus E 3.0") ? x.r[MK_SOC][0] : roundf(x.r[MK_SOC][0] / 10.0f); if (soc > 100) return false;
  const int ac = (int16_t)x.r[MK_AC][0]; float solar = 0;               // 30006: + gibt ab, − lädt aus dem Netz
  if (ac < -8000 || ac > 8000) return false;
  snprintf(w.produkt, sizeof w.produkt, "%s", name);
  if (pvDa) {
    for (int i = 0; i < 4; i++) { const uint16_t v = x.r[MK_PV][i]; const float p = v <= 20000 ? roundf(v / 10.0f) : 0; w.f[F_PV1 + i] = p; solar += p; }
    w.f[F_SOLAR] = solar;
  }
  // 30001 misst auf der Gleichstromseite Akku und Module zusammen, − fließt zum Wechselrichter. Der Akku allein: + lädt, − entlädt
  const float akku = (int16_t)x.r[MK_DC][0] + solar;
  w.f[F_SOC] = soc; w.f[F_LADEN] = akku > 0 ? akku : 0; w.f[F_ENTLADEN] = akku < 0 ? -akku : 0;
  w.f[F_HOME] = ac > 0 ? ac : 0; w.f[F_GRID] = ac < 0 ? -ac : 0;
  if (x.da >> MK_DOSE & 1) {                                            // Notstromausgang; ohne Spannung ist er aus
    const int d = (int16_t)x.r[MK_DOSE][0]; if (d > -8000 && d < 8000) { w.f[F_OFFPOWER] = d; w.f[F_OFFMODE] = (x.lda >> ML_DOSE_V & 1) && x.l[ML_DOSE_V] < 500 && !d ? 2 : 0; }
  }
  if ((x.lda >> ML_GROESSE & 1) && x.l[ML_GROESSE] >= 500) w.wh = x.l[ML_GROESSE];
  if (x.lda >> ML_TEMP & 1) { const int16_t t = (int16_t)x.l[ML_TEMP]; if (t > -400 && t < 1200) w.f[F_TEMP] = t + 2731; }
  if ((x.lda >> ML_RSSI & 1) && x.l[ML_RSSI] > 0 && x.l[ML_RSSI] < 110) w.f[F_RSSI] = -(float)x.l[ML_RSSI];
  w.da = true;
  return true;
}
static bool foxWerte(const FoxRoh &x, const char *name, Werte &w) {
  w.leeren();
  const int muss = 1 << FX_PV | 1 << FX_AKKU | 1 << FX_SOC; if ((x.da & muss) != muss) return false;
  auto ok = [](int32_t v) { return v > -20000 && v < 20000; };         // beim Start meldet das Gerät für die AC-Leistung −30000
  const int32_t pv = ankerI32(x.r[FX_PV]), akku = ankerI32(x.r[FX_AKKU]); const int soc = x.r[FX_SOC][0];
  if (!ok(pv) || !ok(akku) || soc > 100) return false;
  snprintf(w.produkt, sizeof w.produkt, "%s", name);
  const float solar = pv > 0 ? pv : 0, laden = akku > 0 ? akku : 0, entladen = akku < 0 ? -akku : 0;   // 39237: + lädt, − entlädt
  w.f[F_SOLAR] = solar; w.f[F_SOC] = soc; w.f[F_LADEN] = laden; w.f[F_ENTLADEN] = entladen;
  if (x.da >> FX_TEIL & 1) for (int i = 0; i < 4; i++) { const int32_t t = ankerI32(x.r[FX_TEIL] + 2 * i); w.f[F_PV1 + i] = ok(t) && t > 0 ? t : 0; }
  float dose = 0;                                                      // Notstromdose: + gibt ab, − nimmt auf, wie bei Zendure
  if (x.da >> FX_DOSE & 1 && ok(ankerI32(x.r[FX_DOSE]))) { dose = ankerI32(x.r[FX_DOSE]); w.f[F_OFFPOWER] = dose; w.f[F_OFFMODE] = (x.lda >> FL_GRENZEN & 1) && !x.l[FL_GRENZEN][4] && !dose ? 2 : 0; }
  // Die AC-Leistung kommt ohne Vorzeichen (openHAB), die Richtung ergibt sich aus der Bilanz wie bei Anker
  const float bilanz = solar + entladen - laden - dose; float ac = bilanz;
  if (x.da >> FX_AC & 1 && ok(ankerI32(x.r[FX_AC]))) { ac = fabsf((float)ankerI32(x.r[FX_AC])); if (bilanz < 0) ac = -ac; }
  w.f[F_HOME] = ac > 0 ? ac : 0; w.f[F_GRID] = ac < 0 ? -ac : 0;
  if (x.da >> FX_AC & 1) { const int16_t t = (int16_t)x.r[FX_AC][7]; if (t > -400 && t < 1200) w.f[F_TEMP] = t + 2731; }   // 39141, Zehntel °C
  if (x.lda >> FL_GRENZEN & 1) {
    const uint16_t *g = x.l[FL_GRENZEN]; const int unten = g[2] <= 100 && g[2] > g[0] ? g[2] : g[0];   // am Netz gilt die höhere der beiden Grenzen
    if (unten <= 100) w.f[F_MINSOC] = unten * 10.0f;
    if (g[1] >= 50 && g[1] <= 100) w.f[F_SOCSET] = g[1] * 10.0f;
  }
  if (x.lda >> FL_GROESSE & 1) {                                       // Zehner-Wh; der ONE Pro zählt jedes Modul mit 2,11 statt 2,64 kWh
    int wh = x.l[FL_GROESSE][0] * 10; if (!strcmp(name, "Solakon ONE Pro") && wh % 2110 == 0) wh = wh / 2110 * 2640;
    if (wh >= 500 && wh <= 60000) w.wh = wh;
  }
  // Eigener Zähler: + speist ein, − bezieht, bei uns andersherum. Ohne Zähler steht dort 0
  if (x.da >> FX_NETZ & 1 && ok(ankerI32(x.r[FX_NETZ]))) { const int32_t n = ankerI32(x.r[FX_NETZ]); if (n || ((x.lda >> FL_ZAEHLER & 1) && x.l[FL_ZAEHLER][0])) w.netzEigen = -(float)n; }
  w.da = true;
  return true;
}

// ---------- Smart Meter ----------
// Alle liefern die Netzleistung in W: + Bezug, − Einspeisung. Nur lesen.
//  Zendure 3CT/3CT-S/D0: gleicher Pfad wie der Speicher, flach, "total_power"
//  Shelly Pro 3EM / 3EM Gen3: EM.GetStatus, "total_act_power"
//  everHome EcoTracker: /v1/json, "power" (lokaler HTTP-Server muss an sein)
//  Shelly 3EM (1. Generation): /status, "total_power" neben "emeters"
// Weitere Zähler (21.12., Liste aus ZEN ONE von 3IUN): HomeWizard P1, Shelly EM mit EM1 (Pro EM, EM Gen3, Pro 3EM einphasig),
// Tasmota-Lesekopf (SML, z. B. Hichi) und Fronius-Wechselrichter mit Smart Meter. Alle ungetestet, + Bezug / − Einspeisung.
enum ZaehlerArt { Z_KEINE = -1, Z_ZENDURE, Z_SHELLY, Z_ECOTRACKER, Z_SHELLY3EM, Z_HOMEWIZARD, Z_SHELLYEM1, Z_TASMOTA, Z_FRONIUS, Z_ANKER, Z_ARTEN };   // Z_ANKER ohne Webserver, nur Modbus TCP
static const char *const ZAEHLER_PFAD[Z_ARTEN] = { ZENDURE_PFAD, "/rpc/EM.GetStatus?id=0", "/v1/json", "/status",
  "/api/v1/data", "/rpc/EM1.GetStatus?id=0", "/cm?cmnd=Status%2010", "/solar_api/v1/GetPowerFlowRealtimeData.fcgi", nullptr };
static const char *const ZAEHLER_ART[Z_ARTEN] = { "Zendure", "Shelly", "EcoTracker", "Shelly 3EM", "HomeWizard P1", "Shelly EM", "Tasmota", "Fronius", "Anker Smart Meter" };
// Bei mehreren Funden: Zendure und EcoTracker sitzen immer am Hauszähler, ein
// Shelly kann auch die PV oder eine Wallbox messen.
static const uint8_t ZAEHLER_RANG[Z_ARTEN] = { 3, 1, 2, 1, 2, 1, 2, 2, 2 };
// Anker Smart Meter Gen 2 und P1 Meter (Eugen 1.1.2027), Modbus TCP Funktion 4, Geräteadresse 1. Register nach Ankers Anbindung (ha-anker-solix-official,
// 21.12.2026), an KEINEM Gerät geprüft. 10644 = Netz in W, + Bezug (vermutet: wie an der Solarbank, 10012). Gleich in DiscoveryPlugin.java und index.html
static const uint16_t AZ_SN = 10702, AZ_SN_ANZ = 10, AZ_WATT = 10644;
static const char *ankerZaehlerName(const uint16_t *r) {          // Modell aus der Seriennummer wie ankerName(); nullptr = etwas anderes
  char sn[AZ_SN_ANZ * 2 + 1]; int n = 0;
  for (int i = 0; i < AZ_SN_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? r[i] & 255 : r[i] >> 8; if (z > 32 && z < 127) sn[n++] = z; }
  if (n != 17) return nullptr;
  auto ist = [&](const char *c) { return !strncmp(sn + 3, c, 4); };
  return ist("DNSL") || ist("DNSM") ? "Anker Smart Meter Gen 2" : ist("E33N") || ist("DMGU") ? "Anker P1 Meter" : nullptr;
}
static bool ankerZaehlerWatt(const uint16_t *r, float &tp) { const int32_t w = ankerI32(r); if (w < -100000 || w > 100000) return false; tp = w; return true; }

static bool leseZaehler(int art, const char *text, float &tp) {
  const char *feld = nullptr;
  switch (art) {
    case Z_ZENDURE:    if (!strstr(text, "\"properties\"")) feld = "\"total_power\""; break;
    case Z_SHELLY:     feld = "\"total_act_power\""; break;
    case Z_ECOTRACKER: if (strstr(text, "\"energyCounterIn\"") || strstr(text, "\"powerAvg\"")) feld = "\"power\""; break;
    case Z_SHELLY3EM:  if (strstr(text, "\"emeters\"")) feld = "\"total_power\""; break;
    case Z_HOMEWIZARD: if (strstr(text, "\"smr_version\"")) feld = "\"active_power_w\""; break;          // nur der P1-Zähler, keine Steckdose
    case Z_SHELLYEM1:  feld = "\"act_power\""; break;
    case Z_TASMOTA:    feld = strstr(text, "\"Power_curr\"") ? "\"Power_curr\"" : "\"Power_cur\""; break;   // nur Lesekopf (SML), keine Steckdose
    case Z_FRONIUS:    feld = "\"P_Grid\""; break;                                                       // ohne Smart Meter: null
  }
  const char *s = feld ? strstr(text, feld) : nullptr;
  if (!s) return false;
  s += strlen(feld);
  while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
  if (*s++ != ':') return false;
  char *ende; float v = strtof(s, &ende);
  if (ende == s || !(fabsf(v) <= 100000)) return false;   // fängt auch null, NaN und unendlich ab
  tp = v; return true;
}

// "solarFlow800Pro2" -> "SolarFlow 800 Pro 2", wie prodName() in der App
static void produktName(const char *p, char *aus, int max) {
  if (!p || !*p) { snprintf(aus, max, "SolarFlow"); return; }
  if (istModbusSp(p)) { snprintf(aus, max, "%s", p); return; }          // fertiger Name („FoxESS MQ2200“ bliebe sonst nicht ganz)
  int n = 0, i = 0;
  if (!strncmp(p, "solarFlow", 9) || !strncmp(p, "SolarFlow", 9)) {      // "SolarFlow" bleibt ein Wort
    memcpy(aus, "SolarFlow", 9); n = 9; i = 9;
    if (p[i]) aus[n++] = ' ';
  }
  for (; p[i] && n < max - 2; i++) {
    char c = p[i], v = i ? p[i - 1] : 0;
    if (i == 0 && c >= 'a' && c <= 'z') c -= 32;
    bool zahl = c >= '0' && c <= '9', vzahl = v >= '0' && v <= '9';
    bool gross = c >= 'A' && c <= 'Z', vklein = v >= 'a' && v <= 'z';
    bool vbuch = (v >= 'a' && v <= 'z') || (v >= 'A' && v <= 'Z');
    bool buch = gross || (c >= 'a' && c <= 'z');
    if (i > 0 && n > 0 && aus[n - 1] != ' ' && ((zahl && vbuch) || (buch && vzahl) || (gross && vklein))) aus[n++] = ' ';
    aus[n++] = c;
  }
  aus[n] = 0;
}

static inline float tempC(float roh) {
  return (isnan(roh) || roh == 0) ? NAN : (roh - UM_TEMPOFFSETZEHNTELKELVIN) / (float)UM_TEMPTEILER;
}

// Gefundener Smart Meter: Modell, wenn das Gerät es nennt, und der eigene Name aus der Shelly-App
struct ZFund { char ip[16] = ""; char modell[32] = ""; char name[32] = ""; int8_t art = Z_KEINE; };

// Textfeld "schl":"…" aus einer JSON-Antwort; false bei null oder wenn es fehlt
static bool textFeld(const char *text, const char *schl, char *ziel, int max) {
  char k[24]; snprintf(k, sizeof k, "\"%s\"", schl);
  const char *s = strstr(text, k); if (!s) return false;
  s += strlen(k);
  while (*s == ' ') s++;
  if (*s++ != ':') return false;
  while (*s == ' ') s++;
  if (*s != '"') return false;
  JsonLeser j; j.s = s; j.w = nullptr; j.kette(ziel, max);
  if (j.fehler) ziel[0] = 0;
  return ziel[0] != 0;
}
// ---------- Shelly als zweite Solarquelle (Alexander, ZenUser106TV48S, 20.12.) ----------
// Ein messender Shelly (1PM, Plug S …) vor einem fremden Wechselrichter. Nur lesen. Ob wirklich Solar daran hängt,
// weiß er nicht: der Nutzer tippt ihn an. Geprüft mit echten Antworten: Switch.GetStatus von 1PM und Plug S Gen3.
static const int SH_MAX = 4, SH_PFADE = 7, SH_EM = 3, SH_DTU = 4, SH_FRO = 5, SH_AHOY = 6;             // vier seit 22.12. (Jens, Forum); gleich in www/index.html
static const char *const SH_PFAD[SH_PFADE] = { "/rpc/Switch.GetStatus?id=0", "/rpc/PM1.GetStatus?id=0", "/meter/0", "/rpc/EM.GetStatus?id=0", "/api/livedata/status",
  "/solar_api/v1/GetPowerFlowRealtimeData.fcgi", "/api/index" };
// AhoyDTU: läuft oft auf einem ESP8266 und holt selbst nur alle 15 s neue Werte. Öfter fragen bringt nichts und belastet sie.
static const uint32_t AHOY_TAKT = 15000;                          // ms, gleich in www/index.html
// Dreiphasig (3EM-63 Gen3, Pro 3EM) vor einem Wechselrichter (Henry, Forum 21.12.): Leistung und Zählerstände kommen aus zwei
// Antworten. Die Zählerstände braucht nur die Richtung, sie werden einmal geholt und an jede Leistungsantwort angehängt.
// Als Smart Meter gewählt, ist er keine Solarquelle, und umgekehrt.
static const char *const SH_EM_ZAEHLER = "/rpc/EMData.GetStatus?id=0";
// Anker Smart Plug Gen 2 (Matthias, 27.12.) als Solarquelle: kein Webserver, nur Modbus TCP, Funktion 4. Steht als fünfte Bauart hinter den
// Shelly-Pfaden. 30029 an/aus, 30030 Leistung ÷10 W OHNE Vorzeichen: Beim Einspeisen meldet er den Betrag (NEP am Plug: 14,2 W, Zähler läuft mit).
// Ob er an einem Wechselrichter hängt, entscheidet deshalb allein der Nutzer. Erkannt wird er an der Seriennummer (16 Zeichen, Stelle 4–6 = QNA).
static const int SH_PLUG = SH_PFADE;                              // hinter allen Webpfaden
static const uint16_t PLUG_WERTE = 30029, PLUG_ANZ = 2, PLUG_SN = 30005, PLUG_SN_ANZ = 8;
static const char *const PLUG_NAME = "Anker Smart Plug", *const DTU_NAME = "OpenDTU", *const AHOY_NAME = "AhoyDTU", *const FRO_NAME = "Fronius";
// SMA-Wechselrichter über Modbus TCP (Manfred, Sunny Boy 3600TL-21, Bericht 30.12.; Frank), Funktion 3, nur lesen. Geräteadresse ab Werk 3, die
// eingestellte nennt Adresse 1 im Register 42109 + 3. 30051 = Geräteklasse, nur 8001 (Solar-Wechselrichter): Bei Geräten mit Akku mischte der
// Ausgang Solar- und Akkustrom. 30775 = AC-Leistung in W. SMA wünscht seltenes Fragen. Der Name ist bewusst eindeutig, „SMA“ könnte ein Shelly heißen.
static const int SH_SMA = SH_PLUG + 1;
static const uint32_t SMA_TAKT = 10000;                           // ms, gleich in www/index.html
static const uint16_t SMA_ADR = 42109, SMA_KLASSE = 30051, SMA_WATT = 30775;
static const char *const SMA_NAME = "SMA Modbus";
static bool smaWatt(const uint16_t *r, float &watt) {
  const uint32_t v = (uint32_t)r[0] << 16 | r[1];
  if (v == 0x80000000UL) { watt = 0; return true; }                // „kein Wert“: Der Wechselrichter schläft (nachts so gesehen)
  const int32_t w = (int32_t)v; if (w < -1000 || w > 200000) return false;
  watt = w < 3 ? 0 : w; return true;
}
// Huawei SUN2000 über den SDongle, Modbus TCP Funktion 3 (DerRenz, SUN2000-8KTL-M1, 31.12.: 684 W wie in FusionSolar). 32080 = AC-Leistung in W.
// Nur ohne Akku am Wechselrichter (37000 = 0): Sonst mischte der Ausgang Solar- und Akkustrom. Der Dongle verträgt nur eine Verbindung zugleich
// und antwortet erst rund 1,5 s nach dem Verbinden; App und Display wechseln sich ab, darum seltener fragen.
static const int SH_HUA = SH_SMA + 1;
static const uint32_t HUA_TAKT = 15000, HUA_PAUSE = 1500;         // ms, Takt gleich in www/index.html
static const uint16_t HUA_MODELL = 30000, HUA_NAME_ANZ = 15, HUA_WATT = 32080, HUA_AKKU = 37000;
static const char *const HUA_NAME = "Huawei Modbus";
static bool huaweiDa(const uint16_t *r) { return r[0] == ('S' << 8 | 'U') && r[1] >> 8 == 'N'; }   // Modell „SUN2000-…“ als Text
static bool huaweiWatt(const uint16_t *r, float &watt) {
  const uint32_t v = (uint32_t)r[0] << 16 | r[1];
  if (v == 0x7FFFFFFFUL) { watt = 0; return true; }                // „kein Wert“
  const int32_t w = (int32_t)v; if (w < -1000 || w > 200000) return false;
  watt = w < 3 ? 0 : w; return true;
}
// FoxESS H3 Smart (auch „-M“) und H3-Pro als Solarquelle, Modbus TCP Funktion 3, Geräteadresse 247 (HLP2, H3 Smart am LAN, 1.1.2027). Register nach
// evcc und nathanmarlor/foxess_modbus, an KEINEM Gerät mit PV-Monitor geprüft. 39134 = AC-Leistung in W. Nur ohne Akku am Wechselrichter: 37002 = 1
// heißt Akku verbunden; antwortet das nicht, zählt der Ladestand 37612. Die Balkonspeicher von FoxESS stehen oben bei FOX_MODELL.
static const int SH_FXW = SH_HUA + 1;
static const uint32_t FXW_TAKT = 10000;                           // ms, gleich in www/index.html
static const uint8_t FXW_ADR = 247;
static const uint16_t FXW_MODELL = 30000, FXW_NAME_ANZ = 15, FXW_WATT = 39134, FXW_MODUL = 39279, FXW_AKKUW = 39237, FXW_AKKU = 37002, FXW_SOC = 37612;
static const char *const FXW_NAME = "Fox Modbus";
static bool foxWrDa(const uint16_t *r) {                          // Modelltext, steht manchmal hinter einem Leerzeichen
  char t[FXW_NAME_ANZ * 2 + 1]; int n = 0;
  for (int i = 0; i < FXW_NAME_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? r[i] & 255 : r[i] >> 8; if (z >= 'a' && z <= 'z') z -= 32; if (z > 32 && z < 127) t[n++] = z; }
  t[n] = 0;
  auto ziffer = [](char c) { return c >= '0' && c <= '9'; };
  if ((t[0] == 'H' || t[0] == 'P') && !strncmp(t + 1, "3-PRO-", 6)) return ziffer(t[7]);
  if (!strncmp(t, "AXPLUS", 6) || !strncmp(t, "1K5-HI-", 7) || (!strncmp(t, "SK-HWR-", 7) && strstr(t, "SMART"))) return true;   // baugleich (A-TroniX, 1KOMMA5°, Sonnenkraft)
  if (strncmp(t, "H3-", 3) && strncmp(t, "P3-", 3)) return false;
  const char *p = t + 3; while (ziffer(*p) || *p == '.') p++;
  return p > t + 3 && (t[0] == 'P' ? !strncmp(p, "-SH", 3) : !strncmp(p, "-SMART", 6) || !strncmp(p, "-M", 2));
}
static bool foxWrAkku(bool zustandDa, uint16_t zustand, bool socDa, uint16_t soc) { return zustandDa ? zustand == 1 : socDa && soc >= 1 && soc <= 100; }
static bool foxWrWatt(const uint16_t *r, float &watt) {
  const int32_t w = (int32_t)((uint32_t)r[0] << 16 | r[1]); if (w < -1000 || w > 100000) return false;
  watt = w < 3 ? 0 : w; return true;
}
// Misst nichts als Solarstrom: DTU oder Wechselrichter selbst
static bool istWr(const char *t) { return !strcmp(t, DTU_NAME) || !strcmp(t, AHOY_NAME) || !strcmp(t, FRO_NAME) || !strcmp(t, SMA_NAME) || !strcmp(t, HUA_NAME) || !strcmp(t, FXW_NAME); }
static bool plugSn(const uint16_t *r) {
  char sn[PLUG_SN_ANZ * 2 + 1]; int n = 0;
  for (int i = 0; i < PLUG_SN_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? r[i] & 255 : r[i] >> 8; if (z > 32 && z < 127) sn[n++] = z; }
  return n == 16 && !strncmp(sn + 3, "QNA", 3);
}
static bool plugWatt(const uint16_t *r, float &watt) {
  if (r[0] > 1 || r[1] > 60000) return false;                      // 230 V × 16 A = 3680 W; 65535 = kein Wert
  watt = r[1] / 10.0f; if (watt < 3) watt = 0;                      // Eigenverbrauch des Wechselrichters, wie beim Shelly
  return true;
}
static const int SPERR_MAX = 8;          // Shellys mit Passwort, höchstens so viele in der Liste
struct ShFund { char ip[16] = ""; char modell[32] = ""; char name[32] = ""; float w = 0; bool speist = false; };
// Zahl hinter "schl": ab der Stelle s; NAN, wenn sie fehlt
static float zahlNach(const char *s, const char *schl) {
  s = s ? strstr(s, schl) : nullptr; if (!s) return NAN;
  s += strlen(schl); while (*s == ' ' || *s == ':') s++;
  char *ende; float v = strtof(s, &ende); return ende == s || !(fabsf(v) <= 1e9f) ? NAN : v;
}
// Energiezähler des Speichers seit der ersten Inbetriebnahme (Eugen 29.12.), Antwort auf Energy.GetLedger an /rpc: nur lesend, ab
// Netzwerk-Firmware 3.x. Je Kanal {"name":"outputHome","wattMinutes":"737880",…}, 60.000 Wattminuten = 1 kWh. Werte in kWh.
static const char *const GES_FRAGE = "{\"id\":1,\"method\":\"Energy.GetLedger\",\"params\":{}}";
struct Gesamt { float solar = NAN, haus = NAN, netz = NAN, rein = 0, raus = 0; bool da() const { return !isnan(haus); } static float n(float v) { return isnan(v) ? 0 : v; } };
static bool leseGesamt(const char *text, Gesamt &z) {
  auto weiter = [](const char *s) { while (*s == ' ' || *s == ':' || *s == '"') s++; return s; };
  z = Gesamt(); const char *p = strstr(text, "\"channels\""); const char *r = strstr(text, "\"ready\"");
  if (!p || !r || !strncmp(weiter(r + 7), "false", 5)) return false;
  float solar = 0, haus = NAN, netz = NAN;
  while ((p = strchr(p, '{'))) {
    const char *ende = strchr(p, '}'), *n = strstr(p, "\"name\""), *w = strstr(p, "\"wattMinutes\"");
    if (!ende) break;
    if (n && w && n < ende && w < ende) {
      n = weiter(n + 6); w = weiter(w + 13);
      char *e2; const float v = strtof(w, &e2) / 60000;
      auto ist = [&](const char *k) { const size_t l = strlen(k); return !strncmp(n, k, l); };
      if (e2 != w && v >= 0 && v < 1e6) {
        if (ist("solar")) { solar += v; z.rein += v; }
        else if (ist("gridInput")) { netz = v; z.rein += v; }
        else if (ist("offgridInput")) z.rein += v;
        else if (ist("outputHome")) { haus = v; z.raus += v; }
        else if (ist("offgridOutput")) z.raus += v;
      }
    }
    p = ende;
  }
  if (isnan(haus)) { z = Gesamt(); return false; }
  z.haus = haus; z.netz = netz; z.solar = solar > 0 ? solar : NAN;   // reine AC-Speicher haben keinen Solareingang
  return true;
}
// Erzeugung in W, nie negativ. Das Vorzeichen hängt vom Einbau ab: Ist fast alles Gezählte zurückgeflossen
// (ret_aenergy), heißt negativ Erzeugung. Nur der Betrag wäre falsch, nachts verbraucht der Wechselrichter selbst.
static bool leseShelly(const char *text, float &watt, bool &speist) {
  // OpenDTU (Henry, 27.12.): Summe aller Hoymiles-Wechselrichter, total.Power.v in W. Immer Erzeugung. "total" steht hinter den Wechselrichtern
  if (strstr(text, "\"inverters\"") && strstr(text, "\"YieldDay\"")) {
    const char *t = strstr(text, "\"total\""); t = t ? strstr(t, "\"Power\"") : nullptr;
    float p = zahlNach(t, "\"v\""); if (isnan(p) || p < -1000 || p > 100000) return false;
    watt = p < 3 ? 0 : p; speist = true; return true;
  }
  // AhoyDTU 0.8.x (Patrizia, 0.8.156, 28.12.): keine Summe, cur_pwr je Wechselrichter in W. Nur mit is_avail zählen: Schweigt einer
  // länger als 5 min, bleibt in cur_pwr die alte Zahl stehen. Alle weg (nachts) = 0 W. Ab 0.9 gibt es /api/index nicht mehr.
  if (strstr(text, "\"inverter\"") && strstr(text, "\"cur_pwr\"")) {
    float sum = 0;
    for (const char *s = text; (s = strstr(s, "\"cur_pwr\"")); s += 9) {
      float p = zahlNach(s, "\"cur_pwr\""); const char *a = strstr(s, "\"is_avail\"");
      if (isnan(p) || !a) return false;                              // abgeschnitten: lieber kein Wert als ein zu kleiner
      for (a += 10; *a == ' ' || *a == ':'; a++);
      if (!strncmp(a, "true", 4)) sum += p;
      if (!strchr(a, ']')) return false;                             // Liste nicht zu Ende
    }
    if (sum < -1000 || sum > 100000) return false;
    watt = sum < 3 ? 0 : sum; speist = true; return true;
  }
  // Fronius-Wechselrichter ohne Smart Meter (Volker, Symo 6.0-3-M, 27.12.): Site.P_PV in W, ohne Ertrag null. Immer Erzeugung.
  // Mit Akku am Wechselrichter ist P_PV nicht das, was ins Haus geht: dann nicht als Solarquelle nehmen.
  if (strstr(text, "\"P_PV\"") && strstr(text, "\"Site\"")) {
    if (!isnan(zahlNach(text, "\"P_Akku\""))) return false;
    float p = zahlNach(text, "\"P_PV\""); if (p < -1000 || p > 100000) return false;
    watt = isnan(p) || p < 3 ? 0 : p; speist = true; return true;
  }
  const bool em = strstr(text, "\"total_act_power\"");
  float p = zahlNach(text, em ? "\"total_act_power\"" : "\"apower\"");
  if (em && isnan(p)) return false;
  if (isnan(p)) { if (!strstr(text, "\"is_valid\"")) return false; p = zahlNach(text, "\"power\""); }   // 1. Generation: /meter/0
  if (isnan(p) || fabsf(p) > 100000) return false;
  float ges = zahlNach(strstr(text, "\"aenergy\""), "\"total\""), rueck = zahlNach(strstr(text, "\"ret_aenergy\""), "\"total\"");
  if (em) { ges = zahlNach(text, "\"total_act\""); rueck = zahlNach(text, "\"total_act_ret\""); }
  // aenergy zählt beide Richtungen zusammen, total_act beim 3EM nur die eine
  speist = !isnan(rueck) && (em ? (ges + rueck >= 1 ? rueck > ges : p < -5) : ges >= 1 ? rueck > ges / 2 : p < -5);
  watt = speist ? -p : p; if (watt < 3) watt = 0;
  return true;
}
// /shelly bleibt auch mit Passwort lesbar und sagt es dazu: auth_en (ab Gen2), auth (1. Generation)
static bool shellyGesperrt(const char *j) {
  static const char *const K[] = {"\"auth_en\"", "\"auth\""};
  for (const char *k : K) { const char *p = strstr(j, k); if (!p) continue; p += strlen(k); while (*p == ' ' || *p == ':') p++; if (!strncmp(p, "true", 4)) return true; }
  return false;
}
// Modellkennung aus /shelly -> Verkaufsname (Namen wie in aioshelly; gleich SHELLY_MODELL in index.html)
static const char *const SHELLY_M[][2] = {
    {"SHEM-3", "Shelly 3EM"}, {"SPEM-003CEBEU", "Shelly Pro 3EM"}, {"SPEM-003CEBEU120", "Shelly Pro 3EM"},
    {"SPEM-003CEBEU400", "Shelly Pro 3EM-400"}, {"SPEM-003CEBEU63", "Shelly Pro 3EM 3CT63"}, {"S3EM-003CXCEU63", "Shelly 3EM-63 Gen3"},
    {"S3PL-00112EU", "Shelly Plug S Gen3"}, {"S3PL-20112EU", "Shelly Outdoor Plug S Gen3"}, {"S3PL-30110EU", "Shelly Plug M Gen3"}, {"SNPL-00112EU", "Shelly Plus Plug S"},
    {"SHPLG-S", "Shelly Plug S"}, {"SHSW-PM", "Shelly 1PM"}, {"SNSW-001P16EU", "Shelly Plus 1PM"}, {"S3SW-001P16EU", "Shelly 1PM Gen3"}, {"S3SW-001P8EU", "Shelly 1PM Mini Gen3"}, {"S4SW-001P16EU", "Shelly 1PM Gen4"},
    {"SNPM-001PCEU16", "Shelly Plus PM Mini"}, {"S3PM-001PCEU16", "Shelly PM Mini Gen3"}};
static void shellyModell(const char *code, char *ziel, int max) {
  for (auto &m : SHELLY_M) if (!strcmp(code, m[0])) { snprintf(ziel, max, "%s", m[1]); return; }
  snprintf(ziel, max, code[0] ? "Shelly %s" : "Shelly", code);      // neues Modell: wenigstens die Kennung
}
// Beschriftung im Energiefluss: der eigene Name, sonst kurz die Art (berniewet, Eugen 30.12.). Modellnamen wie „Shelly Plug S Gen3“ und
// unbekannte Kennungen („Shelly S3XX-…“) sind kein eigener Name.
static const char *shKurz(const char *name) {
  if (!name || !name[0] || !strcmp(name, "Shelly")) return "Shelly";
  if (strstr(name, PLUG_NAME)) return "Plug";
  if (!strcmp(name, DTU_NAME) || !strcmp(name, AHOY_NAME)) return "DTU";
  if (!strcmp(name, SMA_NAME)) return "SMA";
  if (!strcmp(name, HUA_NAME)) return "Huawei";
  if (!strcmp(name, FXW_NAME)) return "Fox";
  for (auto &m : SHELLY_M) if (!strcmp(name, m[1])) return "Shelly";
  if (!strncmp(name, "Shelly S", 8)) { const char *p = name + 8; while ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')) p++; if (*p == '-') return "Shelly"; }
  return name;
}
// "Zendure-SmartMeter3CT-A1B2C3D4E5F6" (mDNS) -> "Smart Meter 3CT"; leer, wenn der Name anders aussieht
static void zendureModell(const char *host, char *ziel, int max) {
  ziel[0] = 0;
  if (strncmp(host, "Zendure-", 8)) return;
  const char *p = host + 8, *ende = nullptr;
  for (const char *q = p; *q; q++) if (*q == '-') ende = q;         // dahinter steht die Gerätenummer
  if (!ende) return;
  int n = 0;
  for (const char *q = p; q < ende && n < max - 2; q++) {
    char c = *q, v = q > p ? q[-1] : 0;
    if (q == p && c >= 'a' && c <= 'z') c -= 32;
    if (v >= 'a' && v <= 'z' && ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) ziel[n++] = ' ';
    ziel[n++] = c;
  }
  ziel[n] = 0;
  if (!strcmp(ziel, "Meter Reader")) snprintf(ziel, max, "Smart Meter D0");   // so meldet sich das D0 (Forum 19.12.)
}
// Welchen Zähler nehmen? Der eingetragene bleibt, wenn er noch antwortet. Sonst der mit dem
// höchsten Rang; stehen dort mehrere, wird nicht geraten (-1) – der Nutzer tippt ihn an.
// solar(ip): dieser Shelly misst eine Solaranlage, zählt hier also nicht mit.
// Antwortet der eingetragene nicht (Youri, 29.12.), ersetzt ihn nur der einzige andere derselben Art: Dann hat er wohl eine neue
// Adresse. bisherArt unbekannt (-1): nur ein Zendure. Gleich besterZaehler() in www/index.html
template <class F> static int waehleZaehler(const ZFund *z, int anz, const char *bisher, int bisherArt, F solar) {
  if (bisher[0]) for (int i = 0; i < anz; i++) if (!strcmp(z[i].ip, bisher) && !solar(z[i].ip)) return i;
  int best = -1; bool mehrere = false;
  for (int i = 0; i < anz; i++) {
    if (solar(z[i].ip)) continue;
    if (bisher[0] && z[i].art != (bisherArt < 0 ? (int)Z_ZENDURE : bisherArt)) continue;
    if (best < 0 || ZAEHLER_RANG[z[i].art] > ZAEHLER_RANG[z[best].art]) { best = i; mehrere = false; }
    else if (ZAEHLER_RANG[z[i].art] == ZAEHLER_RANG[z[best].art]) mehrere = true;
  }
  return mehrere ? -1 : best;
}

// ---------- wann war ein Akkumodul zuletzt voll? ----------
// Der Speicher meldet nur den Ladestand, nicht den Tag der letzten Vollladung (19.12.). Also merkt ihn sich der
// PV-Monitor je Modul. Feste Größe, wächst nicht; die Seriennummer steht nur als Prüfzahl darin.
// Voll ab 99 %: an der Ladegrenze 100 % bleibt der 800 Plus bei 99 % stehen (9.12.).
static const int VOLL_AB = 99, VOLL_MAX = SP_MAX * PACK_MAX;
struct VollListe {
  struct { uint32_t id, tag; } e[VOLL_MAX] = {};
  static uint32_t kennung(const char *sn) { uint32_t h = 2166136261u; for (; *sn; sn++) h = (h ^ (uint8_t)*sn) * 16777619u; return h ? h : 1; }
  uint32_t lies(const char *sn) const { uint32_t k = kennung(sn); for (auto &x : e) if (x.id == k) return x.tag; return 0; }
  // true, wenn sich etwas geändert hat (also höchstens einmal am Tag je Modul)
  bool merke(const char *sn, uint32_t tag) {
    uint32_t k = kennung(sn); int ziel = 0;
    for (int i = 0; i < VOLL_MAX; i++) { if (e[i].id == k) { if (e[i].tag >= tag) return false; e[i].tag = tag; return true; } if (e[i].tag < e[ziel].tag) ziel = i; }
    e[ziel].id = k; e[ziel].tag = tag; return true;                        // freier oder ältester Platz
  }
};
// Module eines Berichts eintragen und ihr Datum in den Bericht schreiben
static bool vollPruefen(Werte &w, VollListe &l, uint32_t heute) {
  bool neu = false;
  for (int i = 0; i < w.packs; i++) {
    Pack &p = w.pack[i]; if (!p.sn[0]) continue;                           // ohne Seriennummer nicht zuzuordnen
    if (heute && p.v[P_SOC] >= VOLL_AB && p.v[P_SOC] <= 100) neu |= l.merke(p.sn, heute);
    p.vollTag = l.lies(p.sn);
  }
  return neu;
}

// Hausverbrauch mit Smart Meter: Abgabe + Zähler − Netzladen. Deutlich negativ geht nur, wenn noch eine andere
// PV-Anlage einspeist, die wir nicht kennen: dann unbekannt (NAN, „–“) statt 0 (Eugen 18.12.). Bis −20 W ist es nur
// der Zeitversatz zwischen Speicher und Zähler, also echte 0. Gleich hausVerbrauch() in www/index.html.
// extra = zweite PV-Anlage am Shelly, speist neben dem Speicher ins Hausnetz.
static float hausVerbrauch(float abgabe, float zaehler, float netzladen, float extra = 0) {
  float h = abgabe + zaehler - netzladen + extra;
  return h < -20 ? NAN : fmaxf(0, h);
}

// Alles, was das Flussdiagramm zeigt - dieselben Rechnungen wie render() in der App.
struct Fluss {
  float solar, home, grid, laden, entladen, soc;
  float verlust;            // NAN = nichts anzeigen
  int pvAnz;                // 0 = AC-gekoppelt, kein Solarzweig
  float pv[6];              // NAN = Strich statt Zahl
  uint8_t pvNr[6] = {};     // Nummer am Gerät (PV3 bleibt PV3, auch wenn PV1 und PV2 nicht belegt sind); 0 = Shelly
  bool ohnePv;
  float batW; int batZustand;   // 0 ruht, 1 lädt, 2 entlädt
  bool hatOff; float offW; bool offBereit;
  float minSoc, maxSoc;
  int restMin;              // -1 = keine Angabe
};
static Fluss rechneFluss(const Werte &w) {
  Fluss f;
  f.solar = w.n(F_SOLAR); f.home = w.n(F_HOME); f.grid = w.n(F_GRID);
  f.laden = w.n(F_LADEN); f.entladen = w.n(F_ENTLADEN); f.soc = w.n(F_SOC);
  // Was im Gerät bleibt: hinein minus heraus. Unter 15 W Zufluss nur Rauschen.
  // Die Off-Grid-Dose zählt mit, sonst stand ihr Verbrauch als Verlust da (28.12.). Einspeisung über die Dose: 84 + 223 = 307 W (André)
  const float dose = w.n(F_OFFPOWER);
  float rein = f.solar + f.entladen + f.grid + fmaxf(0, -dose), raus = f.home + f.laden + fmaxf(0, dose);
  f.verlust = (rein >= 15 && rein - raus >= 1) ? roundf(rein - raus) : NAN;
  int letzter = -1;
  for (int i = 0; i < 6; i++) if (w.hat(F_PV1 + i)) letzter = i;
  f.ohnePv = letzter < 0 && !w.hat(F_SOLAR);
  f.pvAnz = f.ohnePv ? 0 : (letzter + 1 < 2 ? 2 : letzter + 1);
  float summe = 0; bool eins = false;
  for (int i = 0; i < f.pvAnz; i++) { summe += w.n(F_PV1 + i); if (w.hat(F_PV1 + i)) eins = true; }
  // Unter etwa 10 W je Eingang meldet das Gerät nur die Summe: Striche statt Nullen.
  bool stumm = eins && summe == 0 && f.solar > 2;
  for (int i = 0; i < 6; i++) f.pv[i] = (stumm || !w.hat(F_PV1 + i)) ? NAN : w.f[F_PV1 + i];
  f.batW = 0; f.batZustand = 0;
  if (f.laden > 0) { f.batW = f.laden; f.batZustand = 1; }
  else if (f.entladen > 0) { f.batW = f.entladen; f.batZustand = 2; }
  f.hatOff = w.hat(F_OFFPOWER) || w.hat(F_OFFMODE);
  f.offW = w.n(F_OFFPOWER); f.offBereit = w.n(F_OFFMODE) != 2;   // zenSDK: 0 Standard, 1 Sparbetrieb, 2 aus (Andre, Forum 20.12.)
  f.minSoc = (w.hat(F_MINSOC) ? w.f[F_MINSOC] : 100) / 10;
  f.maxSoc = (w.hat(F_SOCSET) ? w.f[F_SOCSET] : 1000) / 10;
  f.restMin = (f.entladen > 0 && w.n(F_REST) > 0 && w.n(F_REST) < 59000) ? (int)w.f[F_REST] : -1;
  return f;
}
