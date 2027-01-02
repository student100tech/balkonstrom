#pragma once
// Speicher mit eigener Schnittstelle im WLAN, ohne Cloud und ohne Broker (Eugen 2.1.2027): EcoFlow STREAM 5000, AC 5000 und 3000, Speicher mit
// AECC-Technik (Sunpura, Lunergy, AEG Solarcube …), Indevolt, SunEnergyXT 500. Nur lesen. An KEINEM Gerät mit PV-Monitor geprüft.
// Hier wird gerechnet, geholt wird in pvmonitor.ino und Fremd.java. Gleiche Rechnung in www/index.html (fremdRechnen).
// Quellen: EcoFlow-oasis-official/ha-EcoFlow-official und gsdevme/ecoflow-stream-manager, StekkerDeal/aecc-battery-local (echte Antworten von
// Sunpura, AFERIY, JET), evcc, raymondjstone/HomePower, SunEnergyXT/SunEnergyXT-500-Series (Hersteller).
#include "daten.h"

struct FremdW {
  float solar = NAN, pv[4] = {NAN, NAN, NAN, NAN}, akku = NAN, ac = NAN, dose = NAN, netz = NAN, soc = NAN;   // akku + lädt; ac + gibt ab; netz + Bezug
  int wh = 0, unten = -1, oben = -1; float temp = NAN;
};
static bool fremdSetz(const FremdW &x, const char *name, Werte &w) {
  w.leeren();
  auto ganz = [](float v) { return floorf(v + 0.5f); };
  auto ok = [](float v) { return v > -50000 && v < 50000; };
  if (!(x.soc >= 0 && x.soc <= 100) || !ok(x.akku)) return false;
  snprintf(w.produkt, sizeof w.produkt, "%s", name);
  const float solar = ok(x.solar) && x.solar > 0 ? ganz(x.solar) : 0, akku = ganz(x.akku), dose = ok(x.dose) ? ganz(x.dose) : 0;
  if (ok(x.solar)) {
    w.f[F_SOLAR] = solar;
    for (int i = 0; i < 4; i++) if (ok(x.pv[i])) w.f[F_PV1 + i] = x.pv[i] > 0 ? ganz(x.pv[i]) : 0;
  }
  const float ac = ok(x.ac) ? ganz(x.ac) : solar - akku - dose;
  w.f[F_SOC] = ganz(x.soc); w.f[F_LADEN] = akku > 0 ? akku : 0; w.f[F_ENTLADEN] = akku < 0 ? -akku : 0;
  w.f[F_HOME] = ac > 0 ? ac : 0; w.f[F_GRID] = ac < 0 ? -ac : 0;
  if (ok(x.dose)) { w.f[F_OFFPOWER] = dose; w.f[F_OFFMODE] = dose ? 0 : 2; }
  if (x.unten >= 0 && x.unten <= 100) w.f[F_MINSOC] = x.unten * 10.0f;
  if (x.oben >= 50 && x.oben <= 100) w.f[F_SOCSET] = x.oben * 10.0f;
  if (x.temp > -40 && x.temp < 120) w.f[F_TEMP] = ganz(x.temp * 10) + 2731;
  if (x.wh >= 500 && x.wh <= 120000) w.wh = x.wh;
  if (ok(x.netz)) w.netzEigen = ganz(x.netz);
  return w.da = true;
}

// Zahl hinter "schl": – auch als Text ("100"); NAN bei null oder wenn sie fehlt
static float fremdZahl(const char *s, const char *schl) {
  char k[40]; snprintf(k, sizeof k, "\"%s\"", schl);
  auto leer = [&]() { while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++; };
  for (;; ) {                                                        // ohne Doppelpunkt dahinter ist es ein Wert, kein Name
    s = s ? strstr(s, k) : nullptr; if (!s) return NAN;
    s += strlen(k); leer(); if (*s == ':') { s++; leer(); break; }
  }
  if (*s == '"') s++;
  char *ende; const float v = strtof(s, &ende); return ende == s || !(fabsf(v) <= 1e9f) ? NAN : v;
}

// ---------- EcoFlow: Modbus TCP, Port 502, Geräteadresse 1, Halteregister, Adresse = Nummer + 40001 ----------
// Ab Firmware 1.1.7.28, in der App unter „Steuerung durch Dritte“ einzuschalten, „nur anzeigen“ genügt. EcoFlows eigene Anbindung schreibt alle 20 s ein
// Lebenszeichen (0x025F); wir schreiben nie, das Lesen geht laut ecoflow-stream-manager auch ohne. Die Werte gelten für die ganze Anlage.
enum { EF_FLUSS, EF_PV, EF_BLOECKE }; enum { EL_GROESSE, EL_GRENZEN, EL_ZAHL, EL_BLOECKE };
static const uint16_t EF_NR = 40004, EF_MARKE = 40015, EF_TEXT_ANZ = 8;
static const uint16_t EF_BLOCK[EF_BLOECKE][2] = { {40519, 9}, {48453, 8} };                     // Verbrauch, Netz, Solar, Akku (je FLOAT), Ladestand · PV1–4
static const uint16_t EF_LANGSAM[EL_BLOECKE][2] = { {40552, 2}, {48705, 2}, {44097, 1} };      // Größe in Wh · untere, obere Grenze · Zahl der Geräte
struct EcoRoh { uint16_t r[EF_BLOECKE][9], l[EL_BLOECKE][2]; uint8_t da = 0, lda = 0; };
static void regText(const uint16_t *r, int n, char *t) { int k = 0; for (int i = 0; i < 2 * n; i++) { const char z = i & 1 ? r[i / 2] & 255 : r[i / 2] >> 8; if (z > 32 && z < 127) t[k++] = z; } t[k] = 0; }
static const char *ecoName(const char *nr, const char *marke) {                                  // nullptr = kein EcoFlow
  if (!strncmp(nr, "ES21", 4)) return "EcoFlow STREAM 5000";
  if (!strncmp(nr, "ES22", 4)) return "EcoFlow STREAM AC 5000";
  const char *e = "ecoflow"; for (int i = 0; i < 7; i++) if ((marke[i] | 32) != e[i]) return nullptr;
  return "EcoFlow";
}
static bool ecoWerte(const EcoRoh &x, const char *name, Werte &w) {
  w.leeren(); if (!(x.da >> EF_FLUSS & 1)) return false;
  auto fl = [](const uint16_t *r) { union { uint32_t u; float f; } z; z.u = (uint32_t)r[0] << 16 | r[1]; return z.f; };
  const uint16_t *r = x.r[EF_FLUSS]; const float last = fl(r), netz = fl(r + 2);
  FremdW f; f.solar = fl(r + 4); f.akku = fl(r + 6); f.soc = r[8];                              // Akku: + lädt, − entlädt
  if (!(f.solar > -50000 && f.solar < 50000)) return false;
  if (strstr(name, " AC ") && f.solar < 3) f.solar = NAN;                                        // ohne eigenen Solareingang
  if (x.da >> EF_PV & 1 && !isnan(f.solar)) {                                                    // PV1–4 nennt nur dieses Gerät; nur zeigen, wenn sie die ganze Solarleistung sind
    float s = 0, t[4]; for (int i = 0; i < 4; i++) { t[i] = fl(x.r[EF_PV] + 2 * i); if (!(t[i] >= 0 && t[i] < 20000)) t[i] = 0; s += t[i]; }
    if (fabsf(s - f.solar) <= 20 + f.solar * 0.1f) for (int i = 0; i < 4; i++) f.pv[i] = t[i];
  }
  // Beim Netz widersprechen sich die Quellen im Vorzeichen: Die Richtung ergibt sich aus Verbrauch und Abgabe
  if (fabsf(netz) < 50000 && (netz != 0 || last > 0)) {
    const float fehlt = last - ((isnan(f.solar) ? 0 : f.solar) - f.akku);
    f.netz = last > 0 ? (fehlt < 0 ? -fabsf(netz) : fabsf(netz)) : netz;
  }
  if (x.lda >> EL_GROESSE & 1) { const uint32_t wh = (uint32_t)x.l[EL_GROESSE][0] << 16 | x.l[EL_GROESSE][1]; const int n = (x.lda >> EL_ZAHL & 1) && x.l[EL_ZAHL][0] > 1 && x.l[EL_ZAHL][0] < 20 ? x.l[EL_ZAHL][0] : 1; if (wh < 120000) f.wh = wh * n; }
  if (x.lda >> EL_GRENZEN & 1) { f.unten = x.l[EL_GRENZEN][0]; f.oben = x.l[EL_GRENZEN][1]; }
  return fremdSetz(f, name, w);
}

// ---------- AECC: TCP, Port 8080, je Zeile ein JSON ----------
// Ein Gerät nimmt nur EINE Verbindung an: offen lassen statt ständig neu verbinden. Nie Modbus an diesen Port: Manche Firmware bricht dann ab,
// was der Akku gerade tut. Den TSUN PowerTrunk lassen wir weg, er vergibt seine Verbindung nur kurz nach einem Neustart.
static const uint16_t AECC_PORT = 8080;
static const char *const AECC_NAME = "Speicher (AECC)", *const AECC_FRAGE = "{\"Get\":\"EnergyParameter\",\"SerialNumber\":%d,\"CommandSource\":\"HA\"}\n";
static bool aeccWerte(const char *t, Werte &w) {
  w.leeren(); const char *s = strstr(t, "\"SSumInfoList\""); if (!s) return false;
  FremdW f; f.solar = fremdZahl(s, "TotalPVPower"); f.ac = fremdZahl(s, "TotalGridOutputPower"); f.soc = fremdZahl(s, "AverageBatteryAverageSOC");
  f.dose = fremdZahl(s, "TotalBackUpPower") * 10;                                                // in 10 W (am JET gemessen)
  if (isnan(f.ac) || isnan(f.soc)) return false;
  f.akku = (isnan(f.solar) ? 0 : f.solar) - f.ac - (isnan(f.dose) ? 0 : f.dose);
  return !(f.soc == 0 && fabsf(f.akku) > 100) && fremdSetz(f, AECC_NAME, w);                     // 0 % trotz Leistung ist ein bekannter Aussetzer
}

// ---------- Indevolt: HTTP, Port 8080 ----------
// Die Schnittstelle muss in der App auf „HTTP“ stehen. Höchstens eine Frage je Sekunde, empfohlen alle 5 s.
static const char *const IND_WER = ":8080/rpc/Sys.GetConfig";
static const char *const IND_PFAD = ":8080/rpc/Indevolt.GetData?config=%7B%22t%22%3A%5B1501%2C1664%2C1665%2C1666%2C1667%2C2101%2C2108%2C667%2C6000%2C6001%2C6002%2C6105%2C142%2C11005%2C7600%5D%7D";
static bool indName(const char *t, char *name, int max) {                                        // Antwort auf Sys.GetConfig; false = kein Indevolt
  char typ[24] = ""; const char *d = strstr(t, "\"device\""); if (!d || !textFeld(d, "type", typ, sizeof typ) || isnan(fremdZahl(d, "fw")) && !strstr(d, "\"fw\"")) return false;
  const char *z = typ; int zahl = 0;                                                             // „CMS-SF2000“, „YZ-E3000“, „BK1600“
  for (; *z; z++) { int v = 0; while (*z >= '0' && *z <= '9') v = v * 10 + *z++ - '0'; if (v > zahl) zahl = v; if (!*z) break; }
  if (strstr(typ, "G2-SE")) zahl = 1200;
  const char *reihe = strstr(typ, "SF") ? " SolidFlex" : strstr(typ, "PF") ? " PowerFlex" : "";
  if (zahl >= 1000 && zahl <= 9999) snprintf(name, max, "Indevolt%s %d", reihe, zahl); else snprintf(name, max, "Indevolt%s", reihe);
  return true;
}
static bool indWerte(const char *t, const char *name, Werte &w) {
  w.leeren(); auto z = [&](const char *k) { return fremdZahl(t, k); };
  FremdW f; const float p = z("6000"), rein = z("2101"), raus = z("2108"); f.soc = z("6002"); if (isnan(p)) return false;
  f.solar = z("1501"); static const char *const PV[4] = {"1664", "1665", "1666", "1667"}; for (int i = 0; i < 4; i++) f.pv[i] = z(PV[i]);
  if (!isnan(rein) || !isnan(raus)) f.ac = (isnan(raus) ? 0 : raus) - (isnan(rein) ? 0 : rein);
  // Das Vorzeichen von 6000 ist je nach Quelle verschieden, den Zustand nennt 6001: 1000 ruht, 1001 lädt, 1002 entlädt. Fehlt er, hilft die Bilanz
  const float st = z("6001"), b = (isnan(f.solar) ? 0 : f.solar) - (isnan(f.ac) ? 0 : f.ac);
  f.akku = st == 1001 ? fabsf(p) : st == 1002 ? -fabsf(p) : st == 1000 ? 0 : b < 0 ? -fabsf(p) : fabsf(p);
  f.dose = z("667"); const float kwh = z("142"); if (kwh > 0 && kwh < 120) f.wh = (int)(kwh * 1000 + 0.5f);
  const float u = z("6105"); if (u >= 0 && u <= 100) f.unten = (int)u;
  f.temp = z("11005"); if (isnan(f.temp)) f.temp = z("7600");
  return fremdSetz(f, name, w);
}

// ---------- SunEnergyXT 500 und 500 Pro: HTTP, GET /read ----------
// GP und LP sind die Leistung am Netz- und am Inselanschluss des Speichers. evcc liest GP dagegen als Hausanschluss, darum rechnen wir die Abgabe aus Solar und Akku.
static const char *const SUN_PFAD = "/read";
static bool sunWerte(const char *t, Werte &w) {
  w.leeren(); const char *s = strstr(t, "\"reported\""); if (!s || !strstr(s, "\"SC\"") || !strstr(s, "\"BP\"") || !strstr(s, "\"PK\"")) return false;
  auto z = [&](const char *k) { return fremdZahl(s, k); };
  FremdW f; f.solar = z("PV"); f.akku = z("BP"); f.soc = z("SC"); f.dose = z("LP");               // BP: + lädt, − entlädt
  static const char *const PV[4] = {"PV1", "PV2", "PV3", "PV4"}; for (int i = 0; i < 4; i++) f.pv[i] = z(PV[i]);
  const float n = z("ON"), u = z("SI"), o = z("SA"); f.wh = n >= 1 && n <= 6 ? (int)n * 5000 : 5000;   // jeder Akku 5 kWh
  if (u >= 0 && u <= 100) f.unten = (int)u; if (o >= 0 && o <= 100) f.oben = (int)o;
  return fremdSetz(f, z("PK") == 2 ? "SunEnergyXT 500 Pro" : "SunEnergyXT 500", w);
}
