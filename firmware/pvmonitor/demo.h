// Demomodus (dreimal auf Logo/PV-Monitor tippen): eine erfundene, größere Anlage für Vorführung und Erklärvideo
// (Eugen 22.12.). Ein Code für Display und App. Zwei Speicher mit je zwei Akkumodulen, Smart Meter, eine
// Dachanlage am Shelly, Off-Grid-Dose. Vier Situationen; ein einzelner Tipp aufs Logo schaltet weiter.
// Die Anlage steht in einer eigenen Einst: Im Demomodus lässt sich alles antippen, die echte Anlage bleibt unberührt.
#pragma once
#include "seiten.h"

static const int DEMO_SZENEN = 4;
static const char *const DEMO_IP[] = {"192.168.1.21", "192.168.1.22", "192.168.1.30", "192.168.1.41", "192.168.1.42"};
static const char *const DEMO_PRODUKT[] = {"solarFlow800Pro2", "solarFlow2400AC+"};

struct DemoSzene {
  int pv[3];            // 800 Pro 2, PV1–PV3 (PV4 ist nicht belegt)
  int abgabe1, dose;    // 800 Pro 2 ins Haus und an der Off-Grid-Dose
  int akku2;            // 2400 AC+: + lädt aus dem Hausnetz, − gibt ab
  int dach, haus;       // Dachanlage am Shelly, Hausverbrauch
  int soc1, soc2, zelleMax, zelleMin;
  float sonne;          // Lauf der Sonne am oberen Rand, < 0 = Nacht
};
static const DemoSzene DEMO[DEMO_SZENEN] = {
  {{160, 140, 90}, 560, 85, -640, 310, 1800, 64, 58, 331, 329, 0.78f},     // bewölkt, es wird gekocht: Solar, Akku und Netz zugleich
  {{430, 410, 380}, 500, 70, 1330, 2650, 620, 47, 52, 335, 333, 0.45f},    // Mittag: beide Speicher laden, Rest wird eingespeist
  {{390, 360, 330}, 800, 70, 240, 2350, 540, 96, 95, 346, 341, 0.60f},     // kurz vor voll: höchste Zelle statt Restzeit
  {{0, 0, 0}, 240, 75, -690, 0, 920, 46, 51, 328, 326, -1},                // Abend: die Akkus versorgen das Haus
};

// Die Beispielanlage. Was nicht zur Anlage gehört (WLAN, Sprache, Land …), kommt aus den echten Einstellungen.
static void demoGemeinsam(Einst &ziel, const Einst &q) {
  memcpy(ziel.ssid, q.ssid, sizeof ziel.ssid); memcpy(ziel.pass, q.pass, sizeof ziel.pass); memcpy(ziel.plz, q.plz, sizeof ziel.plz);
  ziel.nachtHell = q.nachtHell; ziel.zone = q.zone; ziel.sprache = q.sprache; ziel.lage = q.lage;
}
static void demoAnlage(Einst &d, const Einst &echt) {
  d = Einst(); demoGemeinsam(d, echt);
  snprintf(d.ip, sizeof d.ip, "%s", DEMO_IP[0]); snprintf(d.produkt, sizeof d.produkt, "%s", DEMO_PRODUKT[0]);
  d.peaks[0] = d.peaks[1] = d.peaks[2] = 500; d.peaks[3] = 0; d.gesetzt = 0x0F;
  snprintf(d.mehr[0].ip, sizeof d.mehr[0].ip, "%s", DEMO_IP[1]); snprintf(d.mehr[0].produkt, sizeof d.mehr[0].produkt, "%s", DEMO_PRODUKT[1]);
  d.mehrAnz = 1;
  snprintf(d.zaehler, sizeof d.zaehler, "%s", DEMO_IP[2]);
  d.shTippe(DEMO_IP[3], "Shelly Pro 3EM"); d.sh[0].wp = 3200; d.sh[0].ges = 1;
}

static int32_t demoTagVor(int32_t heute, int n) {      // Datum n Tage vor heute
  int j = heute / 10000, m = heute / 100 % 100, t = heute % 100;
  while (n-- > 0) if (--t < 1) {
    if (--m < 1) { m = 12; j--; }
    t = m == 2 ? (j % 4 == 0 && (j % 100 || j % 400 == 0) ? 29 : 28) : m == 4 || m == 6 || m == 9 || m == 11 ? 30 : 31;
  }
  return j * 10000 + m * 100 + t;
}

// Leistung der Dachanlage und Smart Meter zu einer Szene; schwanken leicht, damit sich etwas bewegt.
static float demoWelle(uint32_t ms, float s, float ph) { return sinf((ms / 3000) * 3.0f / s + ph); }
struct DemoWerte { int pv[3], solar, abgabe1, dose, akku1, netz2, abgabe2, akku2, dach, zaehler; };
static DemoWerte demoRechne(int szene, uint32_t ms) {
  const DemoSzene &z = DEMO[szene]; DemoWerte r;
  r.solar = 0; for (int i = 0; i < 3; i++) { r.pv[i] = z.pv[i] + (int)lroundf(z.pv[i] * 0.04f * demoWelle(ms, 7 + 2 * i, i)); r.solar += r.pv[i]; }
  r.abgabe1 = z.abgabe1; r.dose = z.dose + (int)lroundf(4 * demoWelle(ms, 5, 1)); r.akku2 = z.akku2;
  r.akku1 = r.solar - r.abgabe1 - r.dose - 18;                          // + lädt, − entlädt; 18 W bleiben im Gerät
  r.netz2 = z.akku2 > 0 ? z.akku2 + z.akku2 / 20 : 0; r.abgabe2 = z.akku2 < 0 ? -z.akku2 + z.akku2 / 25 : 0;
  r.dach = z.dach + (int)lroundf(z.dach * 0.03f * demoWelle(ms, 9, 2));
  const int haus = z.haus + (int)lroundf(z.haus * 0.03f * demoWelle(ms, 6, 0));
  r.zaehler = haus - r.abgabe1 - r.abgabe2 - r.dach + r.netz2;
  return r;
}
// Berichte wie vom echten Gerät: i = 0 der 800 Pro 2 mit AB2000X und AB2000L, 1 der 2400 AC+ mit eingebautem Akku und AB3000L
static void demoBericht(int i, int szene, const DemoWerte &r, int32_t heute, Werte &w) {
  const DemoSzene &z = DEMO[szene]; static char j[1400], solar[160];
  const int akku = i ? r.akku2 : r.akku1, lad = akku > 0 ? akku : 0, ent = akku < 0 ? -akku : 0, soc = i ? z.soc2 : z.soc1;
  if (i) solar[0] = 0;
  else snprintf(solar, sizeof solar, "\"solarInputPower\":%d,\"solarPower1\":%d,\"solarPower2\":%d,\"solarPower3\":%d,\"solarPower4\":0,"
                "\"gridOffMode\":0,\"gridOffPower\":%d,", r.solar, r.pv[0], r.pv[1], r.pv[2], r.dose);
  const int wh = i ? 5280 : 3840, rest = ent ? (soc - 10) * wh * 6 / 10 / ent : 0;
  snprintf(j, sizeof j,
    "{\"sn\":\"DEMO%d\",\"product\":\"%s\",\"properties\":{%s"
    "\"outputHomePower\":%d,\"gridInputPower\":%d,\"outputPackPower\":%d,\"packInputPower\":%d,\"electricLevel\":%d,"
    "\"remainOutTime\":%d,\"hyperTmp\":%d,\"BatVolt\":5010,\"acMode\":%d,\"inputLimit\":%d,\"outputLimit\":%d,"
    "\"socSet\":1000,\"minSoc\":100,\"inverseMaxPower\":%d,\"chargeMaxLimit\":%d,\"rssi\":%d,\"packNum\":2,"
    "\"packState\":%d,\"faultLevel\":0,\"is_error\":0,\"heatState\":0,\"derateFlag\":0,\"Fanmode\":1,\"Fanspeed\":%d},"
    "\"packData\":[{\"sn\":\"%s\",\"maxTemp\":%d,\"maxVol\":%d,\"minVol\":%d,\"totalVol\":%d,\"batcur\":%d,\"power\":%d,\"socLevel\":%d},"
    "{\"sn\":\"%s\",\"maxTemp\":%d,\"maxVol\":%d,\"minVol\":%d,\"totalVol\":%d,\"batcur\":%d,\"power\":%d,\"socLevel\":%d}]}",
    i + 1, DEMO_PRODUKT[i], solar,
    i ? r.abgabe2 : r.abgabe1, i ? r.netz2 : 0, lad, ent, soc,
    rest, i ? 3051 : 3021, i && lad ? 1 : 2, i ? 2400 : 0, i ? 2400 : 800,
    i ? 2400 : 800, i ? 2400 : 1000, i ? -63 : -54,
    lad ? 1 : ent ? 2 : 0, i ? 2 : 1,
    i ? "JO0ADEMO00000001" : "CO4EDEMO00000001", 2951, z.zelleMax, z.zelleMin, (z.zelleMax + z.zelleMin) * 8, (65536 + akku / 10) % 65536, abs(akku) / 2, soc + 1,
    i ? "GO0ADEMO00000002" : "CO4ADEMO00000002", 2941, z.zelleMax - 1, z.zelleMin, (z.zelleMax - 1 + z.zelleMin) * 8, (65536 + akku / 10) % 65536, abs(akku) - abs(akku) / 2, soc - 1);
  leseBericht(j, w);
  for (int k = 0; k < w.packs; k++) w.pack[k].vollTag = heute ? demoTagVor(heute, 4 + 2 * i) : -1;
}

// Alles in die Lage schreiben, was die Seiten zeigen. e = Beispielanlage (dort kann etwas abgewählt sein), gesucht = Suche war dran
static void demoFuellen(Lage &g, const Einst &e, int szene, uint32_t ms, bool gesucht) {
  szene %= DEMO_SZENEN; const DemoWerte r = demoRechne(szene, ms);
  g.demo = true; if (g.alterS < 0) g.alterS = 0;
  g.sonneF = DEMO[szene].sonne;
  const int n = e.ip[0] ? 1 + e.mehrAnz : 0; bool da[SP_MAX] = {}; g.spDa = 0;
  for (int i = 0; i < n && i < SP_MAX; i++) {
    const char *ip = i ? e.mehr[i - 1].ip : e.ip; g.einzel[i].leeren(); g.ges[i] = Gesamt();
    for (int k = 0; k < 2; k++) if (!strcmp(ip, DEMO_IP[k])) { demoBericht(k, szene, r, g.datum, g.einzel[i]); da[i] = g.einzel[i].da; g.spDa += da[i];
      Gesamt &z = g.ges[i]; if (k == 0) { z.solar = 612.4f; z.netz = 18.7f; z.haus = 536.2f; } else { z.netz = 384.6f; z.haus = 312.9f; }
      z.rein = z.n(z.solar) + z.netz; z.raus = z.haus; }
  }
  if (n == 1) g.w = g.einzel[0]; else if (n) fasseZusammen(g.einzel, da, n, e.cap == 1920 ? 0 : e.cap, g.w); else g.w.leeren();
  g.zaehler = e.zaehler[0] ? r.zaehler : NAN;
  for (int i = 0; i < SH_MAX; i++) g.shW[i] = i < e.shAnz && !strcmp(e.sh[i].ip, DEMO_IP[3]) ? r.dach : i < e.shAnz && !strcmp(e.sh[i].ip, DEMO_IP[4]) ? r.dach / 8 : NAN;
  g.sucheLaeuft = false; g.fundAnz = g.zfundAnz = g.shfundAnz = 0; g.sucheMdns = -1;
  if (!gesucht) return;
  for (int k = 0; k < 2; k++) { Fund &f = g.funde[k]; f = Fund(); snprintf(f.ip, sizeof f.ip, "%s", DEMO_IP[k]); snprintf(f.produkt, sizeof f.produkt, "%s", DEMO_PRODUKT[k]); }
  g.fundAnz = 2;
  g.zfunde[0] = ZFund(); snprintf(g.zfunde[0].ip, sizeof g.zfunde[0].ip, "%s", DEMO_IP[2]); snprintf(g.zfunde[0].modell, sizeof g.zfunde[0].modell, "Smart Meter 3CT"); g.zfundAnz = 1;
  static const char *const SHM[2] = {"Shelly Pro 3EM", "Shelly Plug S Gen3"};
  for (int k = 0; k < 2; k++) { ShFund &f = g.shfunde[k]; f = ShFund(); snprintf(f.ip, sizeof f.ip, "%s", DEMO_IP[3 + k]); snprintf(f.modell, sizeof f.modell, "%s", SHM[k]); f.w = k ? r.dach / 8 : r.dach; f.speist = true; }
  g.shfundAnz = 2; g.sucheMdns = 5; g.suchePort = 0; g.sucheAntwort = 5;
}

// Verlauf der Beispielanlage: vor = 0 heute (bis jetzt), 1 gestern …; Wetter je Tag anders, aber immer gleich
static void demoVerlauf(Verlauf &v, int32_t heute, int vor, int bisSlot) {
  static const uint8_t WETTER[] = {92, 74, 100, 38, 61, 96, 22, 85, 55, 100, 70};      // Sonne in %
  const int wt = WETTER[vor % 11]; float soc = 34 + (vor * 7) % 11;
  v.leeren(demoTagVor(heute > 0 ? heute : 20261222, vor)); v.whEinsp = 0;
  for (int i = 0; i < SLOTS && i <= bisSlot; i++) {
    const float h = i / 12.0f, sonne = h > 7.6f && h < 18.4f ? sinf((h - 7.6f) / 10.8f * (float)M_PI) : 0;
    const float wolke = 1 - (wt < 90 ? 0.35f : 0.06f) * (0.5f + 0.5f * sinf(i * 0.9f + vor) * sinf(i * 0.23f + 2 * vor));
    const float s = 3900 * wt / 100 * sonne * sonne * wolke;
    float haus = 260 + 45 * sinf(i * 0.7f + vor);
    if (h > 6.7f && h < 7.5f) haus += 620;                               // Frühstück
    if (h > 10.5f && h < 12.0f && vor % 3 != 1) haus += 900;             // Waschmaschine
    if (h > 17.8f && h < 19.0f) haus += 1700; else if (h >= 19.0f && h < 23.0f) haus += 380;
    float ueber = s - haus, akku = 0;                                    // + lädt, − entlädt
    if (ueber > 0 && soc < 100) akku = fminf(ueber, soc > 95 ? 700 : 3000);
    if (ueber < 0 && soc > 10) akku = fmaxf(ueber, -1400);
    soc += akku / 12 / 9120 * 100; if (soc > 100) soc = 100; if (soc < 10) soc = 10;
    const float netz = haus + akku - s, bezug = fmaxf(0, netz);
    v.solar[i] = (int16_t)lroundf(s); v.haus[i] = (int16_t)lroundf(haus); v.laden[i] = (int16_t)lroundf(fmaxf(0, akku));
    v.netz[i] = (int16_t)lroundf(bezug); v.soc[i] = (int16_t)lroundf(soc);
    v.whSolar += s / 12; v.whHaus += (haus - bezug) / 12; v.whNetz += bezug / 12; v.whEinsp += fmaxf(0, -netz) / 12;
  }
}

// Nach jedem Tipp im Demomodus: Gemeinsames zurück in die echten Einstellungen, Wünsche an die Anlage bleiben in der Demo
static void demoNachTipp(Oberflaeche &o, const Einst &demo, Einst &echt, bool &gesucht) {
  demoGemeinsam(echt, demo);
  if (o.wuensche & W_SUCHE) gesucht = true;
  // Zurücksetzen in der Demo löscht nichts Echtes (Prüfung 26.12.); vorher traf es den Verlauf des Monitors
  if (o.wuensche & W_RESET_ALLES) o.gehe(S_FLUSS);
  o.wuensche &= ~(uint32_t)(W_SUCHE | W_GERAET | W_ZAEHLER | W_RESET_VERLAUF | W_RESET_ALLES);
}
