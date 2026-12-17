// Rendert alle Monitor-Seiten am PC als Bilder - mit genau dem Zeichencode,
// der auch auf dem Board läuft.
//   g++ -O2 -std=c++17 -I firmware/pvmonitor tools/vorschau.cpp -o /tmp/vorschau && /tmp/vorschau /tmp/vorschau
#include <cstdio>
#include <cstdlib>
#include <string>
#include "seiten.h"

static uint16_t bild[480 * 480];

static void sichern(const std::string &pfad) {
  FILE *f = fopen(pfad.c_str(), "wb");
  fprintf(f, "P6\n480 480\n255\n");
  for (int y = 0; y < 480; y++) for (int x = 0; x < 480; x++) {
    uint16_t c = bild[(479 - x) * 480 + y];            // Panel-Lage zurück ins Bild
    uint8_t r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
    r |= r >> 5; g |= g >> 6; b |= b >> 5;
    fputc(r, f); fputc(g, f); fputc(b, f);
  }
  fclose(f);
}

// Bericht wie Szene "alles" der App-Demo (800 Pro 2, zwei Packs, Off-Grid-Dose)
static const char *PRO2 = R"({"timestamp":1764000000,"messageId":1,"sn":"HOA1NAN9N123456","product":"solarFlow800Pro2",
 "properties":{"solarInputPower":690,"solarPower1":210,"solarPower2":180,"solarPower3":160,"solarPower4":140,
 "outputHomePower":800,"packInputPower":180,"outputPackPower":0,"gridInputPower":0,"electricLevel":64,
 "remainOutTime":320,"hyperTmp":3121,"BatVolt":5120,"acMode":2,"inputLimit":0,"outputLimit":800,"socSet":1000,
 "minSoc":150,"inverseMaxPower":800,"chargeMaxLimit":1200,"rssi":-58,"packNum":2,"packState":2,"faultLevel":1,
 "is_error":0,"heatState":0,"derateFlag":0,"gridOffMode":1,"gridOffPower":120,"Fanmode":1,"Fanspeed":2},
 "packData":[{"sn":"x","maxTemp":2891,"maxVol":331,"minVol":329,"totalVol":4965,"batcur":65509,"power":180,"socLevel":64,"softVersion":4354,"state":1},
 {"maxTemp":2884,"maxVol":331,"minVol":329,"totalVol":4962,"batcur":65512,"power":180,"socLevel":64}]})";
// 800 Plus mittags: lädt mit Sonne, Netzladen aus
static const char *PLUS = R"({"sn":"P1","product":"solarFlow800Plus","properties":{"solarInputPower":1210,
 "solarPower1":620,"solarPower2":590,"outputHomePower":430,"packInputPower":0,"outputPackPower":760,
 "gridInputPower":0,"electricLevel":78,"hyperTmp":3221,"acMode":2,"outputLimit":430,"socSet":1000,"minSoc":100,
 "inverseMaxPower":800,"chargeMaxLimit":1000,"rssi":-71,"packNum":1,"heatState":0},
 "packData":[{"maxTemp":2981,"maxVol":334,"minVol":330,"totalVol":5000,"batcur":152,"power":760}]})";

int main(int argc, char **argv) {
  std::string ziel = argc > 1 ? argv[1] : "/tmp/vorschau";
  static Einst e; static Lage g; static Verlauf v; static Oberflaeche o;
  e.peaks[0] = 450; e.peaks[1] = 450; e.peaks[2] = 400; e.peaks[3] = 400;
  snprintf(e.ssid, sizeof e.ssid, "FRITZ!Box 7590 OG"); snprintf(e.ip, sizeof e.ip, "192.168.178.52");
  snprintf(e.produkt, sizeof e.produkt, "solarFlow800Pro2"); snprintf(e.plz, sizeof e.plz, "40210");
  o.e = &e;
  g.uhr = true; g.hh = 18; g.mm = 54; g.ss = 14; g.alterS = 2; g.okHH = 18; g.okMM = 54; g.okSS = 12; g.wlanOk = true; g.wlanRssi = -61; g.sonneF = 0.62f; g.build = 8;
  if (!leseBericht(PRO2, g.w)) { printf("Bericht nicht gelesen!\n"); return 1; }
  // Verlauf: ein Tag mit Sonne und Abendverbrauch, wie im Entwurf
  v.leeren(20261124);
  for (int i = 0; i < 18 * 12 + 11; i++) {
    float h = i / 12.0f, sonne = fmaxf(0, sinf((h - 8.2f) / 8.6f * (float)M_PI));
    v.solar[i] = (int16_t)(820 * sonne);
    v.haus[i] = (int16_t)(180 + 40 * sinf(i * 0.7f) + (h > 6.9f && h < 7.6f ? 520 : 0) + (h > 11.5f && h < 12.2f ? 1050 : 0) + (h > 17.8f ? 760 : 0));
    v.laden[i] = (int16_t)fmaxf(0, v.solar[i] - v.haus[i]);
    v.soc[i] = (int16_t)(h < 9.5f ? 62 - h * 4.2f : h < 15 ? 22 + (h - 9.5f) * 13 : 93 - (h - 15) * 4.5f);
    v.whSolar += v.solar[i] / 12.0f; v.whHaus += v.haus[i] / 12.0f;
  }
  v.whNetz = 380;
  g.verlauf = &v;
  // Netze und Funde für die Einrichtung
  const char *ss[] = {"FRITZ!Box 7590 OG", "FRITZ!Box 7590 Keller", "Balkonstrom-Gast", "Telekom-5A21C9", "Nachbar", "Vodafone-1234"};
  int rs[] = {-48, -62, -70, -80, -85, -88};
  for (int i = 0; i < 6; i++) { snprintf(g.netze[i].ssid, 33, "%s", ss[i]); g.netze[i].rssi = rs[i]; g.netze[i].offen = i == 2; }
  g.netzAnz = 6;
  g.fundAnz = 2;
  snprintf(g.funde[0].host, 48, "Zendure-SolarFlow800Pro2-A1B2C3D4E5F6"); snprintf(g.funde[0].ip, 16, "192.168.178.52");
  snprintf(g.funde[0].produkt, 32, "solarFlow800Pro2");
  snprintf(g.funde[1].host, 48, "Zendure-SolarFlow800Plus-112233445566"); snprintf(g.funde[1].ip, 16, "192.168.178.61");
  snprintf(g.funde[1].produkt, 32, "solarFlow800Plus");

  Leinwand L; L.init(bild, 0, 0, 480, 480);
  struct { const char *name; Seite s; int spr; } liste[] = {
    {"fluss", S_FLUSS, 0}, {"zustand", S_ZUSTAND, 0}, {"verlauf", S_VERLAUF, 0}, {"einst", S_EINST, 0},
    {"netze", S_NETZE, 0}, {"tastatur", S_TASTATUR, 0}, {"speicher", S_SPEICHER, 0}, {"zahl", S_ZAHL, 0},
    {"fluss_ru", S_FLUSS, 1}, {"zustand_ru", S_ZUSTAND, 1}, {"verlauf_ru", S_VERLAUF, 1}, {"einst_ru", S_EINST, 1},
    {"fluss_en", S_FLUSS, 2}, {"zustand_en", S_ZUSTAND, 2}, {"verlauf_en", S_VERLAUF, 2}, {"einst_en", S_EINST, 2},
    {"fluss_fr", S_FLUSS, 3}, {"zustand_fr", S_ZUSTAND, 3}, {"verlauf_fr", S_VERLAUF, 3}, {"einst_fr", S_EINST, 3},
    {"netze_fr", S_NETZE, 3}, {"speicher_fr", S_SPEICHER, 3}, {"start_fr", S_START, 3}, {"anlage_fr", S_ANLAGE, 3}, {"update_fr", S_UPDATE, 3}, {"reset_fr", S_RESET, 3}, {"tastatur_fr", S_TASTATUR, 3},
    {"fluss_es", S_FLUSS, 4}, {"zustand_es", S_ZUSTAND, 4}, {"verlauf_es", S_VERLAUF, 4}, {"einst_es", S_EINST, 4},
    {"netze_es", S_NETZE, 4}, {"speicher_es", S_SPEICHER, 4}, {"start_es", S_START, 4}, {"anlage_es", S_ANLAGE, 4}, {"update_es", S_UPDATE, 4}, {"reset_es", S_RESET, 4}, {"tastatur_es", S_TASTATUR, 4},
  };
  for (auto &l : liste) {
    sprache = l.spr; o.seite = l.s;
    if (l.s == S_TASTATUR) { snprintf(o.eingabe, sizeof o.eingabe, "Sonnenschein42!"); snprintf(o.zielSsid, 33, "FRITZ!Box 7590 OG"); }
    if (l.s == S_ZAHL) { o.zahlFeld = 0; snprintf(o.eingabe, sizeof o.eingabe, "450"); }
    o.zeichne(L, g);
    // Striche zu einem festen Zeitpunkt dazu, wie sie auf dem Board laufen
    for (int i = 0; i < o.drahtAnz; i++) Oberflaeche::striche(L, o.draht[i], 400);
    sichern(ziel + "_" + l.name + ".ppm");
  }
  // 800 Plus
  sprache = 0; leseBericht(PLUS, g.w); o.seite = S_FLUSS; o.zeichne(L, g);
  for (int i = 0; i < o.drahtAnz; i++) Oberflaeche::striche(L, o.draht[i], 400);
  sichern(ziel + "_fluss_plus.ppm");
  intro(L, 30); sichern(ziel + "_intro.ppm");
  { Oberflaeche d; d.gehe(S_DANKE); d.zeichne(L, g); sichern(ziel + "_danke.ppm"); sprache = 1; d.zeichne(L, g); sichern(ziel + "_danke_ru.ppm"); sprache = 0; }
  o.seite = S_ZUSTAND; o.zeichne(L, g); sichern(ziel + "_zustand_plus.ppm");
  o.seite = S_FLUSS; g.w.leeren(); g.alterS = -1; o.zeichne(L, g); sichern(ziel + "_fluss_leer.ppm");
  sprache = 0; o.seite = S_FLUSS; o.tabs = true; leseBericht(PRO2, g.w); o.zeichne(L, g);
  for (int i = 0; i < o.drahtAnz; i++) Oberflaeche::striche(L, o.draht[i], 400);
  sichern(ziel + "_fluss_reiter.ppm"); o.tabs = false;
  g.updBuild = 11; g.updGeprueft = true; g.updZeit = 1795000000; o.seite = S_EINST; o.zeichne(L, g); sichern(ziel + "_einst_upd.ppm");
  o.seite = S_UPDATE; o.zeichne(L, g); sichern(ziel + "_update.ppm");
  o.seite = S_RESET; o.resetScharf = 0; o.zeichne(L, g); sichern(ziel + "_reset.ppm");
  o.resetScharf = 2; o.zeichne(L, g); sichern(ziel + "_reset2.ppm");
  g.updStatus = 2; g.updProzent = 45; o.zeichne(L, g); sichern(ziel + "_update_laedt.ppm");
  g.updStatus = 0;
  o.zeigeMeldung("Verbindung fehlgeschlagen. Bitte das Passwort prüfen.", true); o.zeichne(L, g); sichern(ziel + "_meldung.ppm");
  // Suchkreis (6.12.)
  o.seite = S_SPEICHER; g.sucheLaeuft = true; g.fundAnz = 0; o.zeichne(L, g); sichern(ziel + "_speicher_suche.ppm"); g.sucheLaeuft = false;
  o.seite = S_NETZE; g.scanLaeuft = true; o.zeichne(L, g); sichern(ziel + "_netze_suche.ppm"); g.scanLaeuft = false;
  { Einst e2 = e; e2.plz[0] = 0; Oberflaeche s2; s2.e = &e2; s2.einrichtung = true; s2.gehe(S_START); s2.zeichne(L, g); sichern(ziel + "_start.ppm");
    sprache = 1; s2.zeichne(L, g); sichern(ziel + "_start_ru.ppm"); sprache = 0;
    leseBericht(PRO2, g.w); s2.gehe(S_ANLAGE); s2.zeichne(L, g); sichern(ziel + "_anlage.ppm"); }
  g.updBuild = 99; g.build = 35; g.updStatus = 0; o.seite = S_EINST; o.zeichne(L, g); sichern(ziel + "_einst_upd2.ppm");
  sprache = 1; o.zeichne(L, g); sichern(ziel + "_einst_upd2_ru.ppm"); sprache = 0;
  g.updStatus = 1; o.zeichne(L, g); sichern(ziel + "_einst_pruefe.ppm"); g.updStatus = 0;
  { Oberflaeche s3; s3.e = &e; s3.einrichtung = true; s3.gehe(S_SPEICHER); g.sucheLaeuft = true; g.fundAnz = 1; g.zfundAnz = 0;
    s3.zeichne(L, g); Oberflaeche::suchPunkte(L, 500); sichern(ziel + "_speicher_live.ppm");
    snprintf(g.zfunde[0].ip, 16, "192.168.178.60"); snprintf(g.zfunde[0].modell, 32, "Smart Meter 3CT"); g.zfundAnz = 1; snprintf(e.zaehler, 16, "192.168.178.60"); g.sucheLaeuft = false; g.sucheMdns = 1; s3.zeichne(L, g); sichern(ziel + "_speicher_fertig.ppm"); g.zfundAnz = 0; }
  { // Zurück-Knopf hervorgehoben, wie beim Antippen am Board
    Seite sn[] = {S_UPDATE, S_NETZE, S_ZAHL, S_TASTATUR, S_RESET, S_SPEICHER}; const char *nm[] = {"upd", "netze", "zahl", "tast", "reset", "speicher"};
    for (int i = 0; i < 6; i++) { Oberflaeche s4; s4.e = &e; s4.gehe(sn[i]); g.updStatus = 0; s4.zeichne(L, g);
      int k = s4.treffer(20, 30); if (k >= 0) L.hauch(s4.kn[k].x, s4.kn[k].y, s4.kn[k].w, s4.kn[k].h, 11, C_TEXT, 70);
      sichern(ziel + "_zurueck_" + nm[i] + ".ppm"); }
  }
  { Oberflaeche s5; s5.e = &e; s5.gehe(S_UPDATE); g.build = 34; g.updBuild = 40; g.updStatus = 0; g.neuAnz = 0; g.neuMehr = 0;
    FILE *fp = fopen("firmware/AENDERUNGEN.txt", "r"); char z[600];
    while (fp && fgets(z, sizeof z, fp) && g.neuAnz < Lage::NEU_MAX) {
      if (z[0] == '#' || z[0] < '0') continue; z[strcspn(z, "\n")] = 0;
      int b = atoi(z); if (b <= g.build) continue;
      char *p = strchr(z, '|'); for (int k = 0; k < 3 && p; k++) { char *e = strchr(p + 1, '|'); int n = e ? e - p - 1 : strlen(p + 1); snprintf(g.neuText[g.neuAnz][k], Lage::NEU_LEN, "%.*s", n, p + 1); p = e; }
      g.neuNr[g.neuAnz++] = b; }
    if (fp) fclose(fp);
    s5.zeichne(L, g); sichern(ziel + "_update_neu.ppm");
    s5.gehe(S_NEU); s5.zeichne(L, g); sichern(ziel + "_neu1.ppm"); s5.neuSeite = 1; s5.zeichne(L, g); sichern(ziel + "_neu2.ppm");
    sprache = 1; s5.neuSeite = 0; s5.zeichne(L, g); sichern(ziel + "_neu_ru.ppm"); sprache = 0; g.neuAnz = 0; }
  { Oberflaeche s6; s6.e = &e; s6.gehe(S_SPEICHER); g.zfundAnz = 0;
    g.sucheLaeuft = false; g.sucheMdns = 1; g.fundAnz = 1; s6.zeichne(L, g); sichern(ziel + "_liste_ohne_zaehler.ppm");
    g.fundAnz = 0; s6.zeichne(L, g); sichern(ziel + "_liste_nichts.ppm"); g.fundAnz = 1; }
  { // Smart Meter anderer Hersteller, mit Modell, eigenem Namen und Auswahl (17.12.)
    Oberflaeche s7; s7.e = &e; s7.gehe(S_SPEICHER); g.fundAnz = 1; g.zfundAnz = 1; g.zfunde[0] = ZFund();
    auto z = [&](int i, const char *ip, const char *m, const char *n) { snprintf(g.zfunde[i].ip, 16, "%s", ip); snprintf(g.zfunde[i].modell, 32, "%s", m); snprintf(g.zfunde[i].name, 32, "%s", n); };
    z(0, "192.168.178.60", "Shelly Pro 3EM", "Keller"); s7.zeichne(L, g); sichern(ziel + "_zaehler1.ppm");
    z(0, "192.168.178.160", "Shelly Pro 3EM 3CT63", "Zählerschrank"); z(1, "192.168.178.161", "Shelly 3EM", ""); g.zfundAnz = 2;
    e.zaehler[0] = 0; s7.zeichne(L, g); sichern(ziel + "_zaehler2.ppm");
    snprintf(e.zaehler, 16, "192.168.178.160"); s7.zeichne(L, g); sichern(ziel + "_zaehler3.ppm");
    const char *sn[] = {"_ru", "_en", "_fr", "_es"}; for (int i = 1; i < 5; i++) { sprache = i; s7.zeichne(L, g); sichern(ziel + "_zaehler3" + sn[i - 1] + ".ppm"); } sprache = 0;
    e.zaehler[0] = 0; g.zfundAnz = 0; }
  printf("fertig\n");
  return 0;
}
