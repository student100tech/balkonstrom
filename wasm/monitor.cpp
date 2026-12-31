// Der PV-Monitor im Browser: derselbe Zeichencode wie auf dem Board
// (seiten.h, leinwand.h, daten.h), übersetzt nach WebAssembly.
// Die App liefert Bericht, Uhrzeit und Einstellungen, holt sich das Bild
// (480 × 480, RGBA) und gibt Berührungen weiter. Es gibt nur eine Quelle für
// das Aussehen: Ändert sich eine Monitorseite, ändert sie sich hier mit.
//
//   bash wasm/bauen.sh   →   www/monitor.wasm
#define LW_S 2                       // 960 x 960 statt 480 x 480, siehe leinwand.h
#include "seiten.h"
#include "demo.h"

#define EXPORT extern "C" __attribute__((visibility("default")))

static const int PX = 480 * LW_S;     // Bildpunkte je Kante
static uint16_t bild[PX * PX];       // Panel-Lage wie auf dem Board
static uint16_t basis[PX * PX];      // Seite ohne Striche
static uint32_t rgba[PX * PX];       // fürs Canvas, normale Lage
static uint16_t tanneBuf[TANNE_W * TANNE_H * LW_S * LW_S];   // fertig gemalte Weihnachtstanne
static char puffer[16384];           // Bericht bzw. Text von der App
static Einst e; static Lage g; static Verlauf v; static Oberflaeche o; static Leinwand L;
// Es hat sich etwas geändert: Beide Hälften zeichnen ihre Seite einmal neu, jede hakt es für sich ab. „basisNeu = true“ gilt für beide
struct Frisch { bool h[2]; void operator=(bool b) { h[0] = h[1] = b; } };
static Frisch basisNeu = {{true, true}};
// Zweite Seite für das Vollbild auf Tablets (Eugen 21.12.): Zustand neben dem Energiefluss, eigene Oberfläche, nur lesen
static uint16_t bild2[PX * PX], basis2[PX * PX]; static uint32_t rgba2[PX * PX]; static Oberflaeche o2; static Leinwand L2;
static inline uint32_t farbe32(uint16_t c) {
  uint32_t r = (c >> 11) << 3, gg = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
  r |= r >> 5; gg |= gg >> 6; b |= b >> 5;
  return 0xFF000000u | (b << 16) | (gg << 8) | r;
}
// Rechteck (Bildpunkte) fürs Canvas umrechnen; in Kacheln, weil die Leinwand gedreht im Speicher liegt
static void nachRgba(const uint16_t *q, uint32_t *z, int x0, int y0, int x1, int y1) {
  const int F = 32;
  for (int ky = y0; ky < y1; ky += F) for (int kx = x0; kx < x1; kx += F)
    for (int y = ky; y < ky + F && y < y1; y++) for (int x = kx; x < kx + F && x < x1; x++)
      z[y * PX + x] = farbe32(q[(PX - 1 - x) * PX + y]);
}

// Beispieltag für den Verlauf – die App hat keine echten Wochendaten
static void musterVerlauf() {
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
  g.verlauf = &v; g.verlTage = 1;
}

// Echter Verlauf, solange die App läuft (Vollbild auf dem Tablet, Eugen 21.12.): eine Woche, gleiche Buchung wie
// am Board (Buchung in seiten.h). Die App sichert die Woche als Bytes (mon_woche) und lädt sie beim Start zurück.
static const int WOCHE = TAGE_MAX;              // ein Monat (Eugen 21.12.)
static Verlauf woche[WOCHE]; static Verlauf heuteLeer; static Buchung buchung; static uint32_t buchTag = 0, heuteTag = 0;
static bool echt = false;                       // mindestens ein Tag mit echten Daten
static bool tagGueltig(uint32_t t) { return t >= 20240101 && t <= 20991231 && t % 100 >= 1 && t % 100 <= 31 && t / 100 % 100 >= 1 && t / 100 % 100 <= 12; }
EXPORT char *mon_woche() { return (char *)woche; }
EXPORT int mon_woche_groesse() { return (int)sizeof woche; }
EXPORT int mon_woche_geladen() {                // nach dem Zurückschreiben durch die App: Unsinniges verwerfen
  echt = false;
  for (Verlauf &d : woche) {
    if (!tagGueltig(d.tag) || !(d.whSolar >= 0 && d.whSolar < 1e6f) || !(d.whHaus >= 0 && d.whHaus < 1e6f)) { d.leeren(0); continue; }
    for (int i = 0; i < SLOTS; i++) if (d.soc[i] < -1 || d.soc[i] > 100) d.soc[i] = -1;
    echt = true;
  }
  buchTag = 0; basisNeu = true; return echt;
}
EXPORT int mon_echt() { return echt; }
EXPORT void mon_heute(int tag) { if ((uint32_t)tag != heuteTag) { heuteTag = tag; g.datum = tag; basisNeu = true; } }
// Ein Bericht ist da: in den heutigen Tag buchen. Nur echte, frische Daten aller gewählten Speicher (wie am Board).
EXPORT int mon_buche(int tag, int hh, int mm, uint32_t ms, int vollstaendig) {
  if (g.demo || !g.w.da || !vollstaendig || !tagGueltig(tag)) return 0;
  mon_heute(tag);
  Verlauf *d = nullptr, *frei = nullptr;
  for (Verlauf &x : woche) { if (x.tag == (uint32_t)tag) d = &x; if (!frei || x.tag < frei->tag) frei = &x; }   // leer oder ältester
  if (!d) { d = frei; d->leeren(tag); }
  if (buchTag != (uint32_t)tag) { buchung.neu(); buchTag = tag; }
  float extra = 0; for (int i = 0; i < e.shAnz && i < SH_MAX; i++) if (!isnan(g.shW[i])) extra += g.shW[i];
  buchung.buche(*d, hh, mm, ms, g.w, g.zaehler, extra);
  echt = true; if (o.seite == S_VERLAUF || o2.seite == S_VERLAUF) basisNeu = true;
  return 1;
}
// Verlauf-Seite: heute zuerst, dann die gespeicherten Tage, neueste zuerst. Ohne echte Daten der Beispieltag.
// verlTag der Oberfläche, die gleich zeichnet (links o, im Vollbild rechts o2).
static void tagWaehlen(const Oberflaeche &ob) {
  if (!echt) { g.verlauf = &v; g.verlTage = 1; return; }
  Verlauf *liste[WOCHE + 1]; int k = 0;
  bool heuteDa = false; for (Verlauf &x : woche) if (x.tag && x.tag == heuteTag) heuteDa = true;
  if (!heuteDa) { heuteLeer.leeren(heuteTag); liste[k++] = &heuteLeer; }
  for (int n = 0; n < WOCHE; n++) {             // absteigend einsortieren
    Verlauf *b = nullptr; for (Verlauf &x : woche) if (x.tag) { bool schon = false; for (int i = 0; i < k; i++) if (liste[i] == &x) schon = true; if (!schon && (!b || x.tag > b->tag)) b = &x; }
    if (!b) break; liste[k++] = b;
  }
  if (k > WOCHE) k = WOCHE;
  g.verlTage = k; int i = ob.verlTag < 0 ? 0 : ob.verlTag >= k ? k - 1 : ob.verlTag;
  g.verlauf = liste[i];
}

static Einst eDemo; static Lage gDemo; static Verlauf vDemo; static int demoSzene = 0; static bool demoGesucht = false;
static uint32_t demoMs = 0, demoTakt = 0;
// Die Lage, die gezeichnet und angetippt wird
static const Lage &sicht(const Oberflaeche &ob) {
  if (!g.demo) { tagWaehlen(ob); return g; }
  demoGemeinsam(eDemo, e); gDemo = g; demoFuellen(gDemo, eDemo, demoSzene, demoMs, demoGesucht);
  if (ob.seite == S_VERLAUF) demoVerlauf(vDemo, g.datum, ob.verlTag, ob.verlTag || !g.uhr ? SLOTS : (g.hh * 60 + g.mm) / 5);
  gDemo.verlauf = &vDemo; gDemo.verlTage = TAGE_MAX;
  return gDemo;
}

EXPORT void mon_start() {
  tannePuffer = tanneBuf;
  L.init(bild, 0, 0, 480, 480);
  o.e = &e; o.einrichtung = false; o.seite = S_FLUSS;
  L2.init(bild2, 0, 0, 480, 480); o2.e = &e; o2.einrichtung = false; o2.seite = S_ZUSTAND; o2.ohneEinst = true;
  musterVerlauf();
  g.build = FW_STAND;                             // Updates der App selbst stehen im Reiter Info
  basisNeu = true;
}
EXPORT char *mon_puffer() { return puffer; }
EXPORT int mon_bericht(int n) {                 // Bericht des Speichers (JSON) steht im Puffer
  puffer[n < (int)sizeof puffer ? n : (int)sizeof puffer - 1] = 0;
  bool ok = leseBericht(puffer, g.w);
  if (ok && !e.produkt[0] && g.w.produkt[0]) snprintf(e.produkt, sizeof e.produkt, "%s", g.w.produkt);
  basisNeu = true; return ok;
}
// PV-Anlage ohne Speicher: Es gibt keinen Bericht, alle Speicherwerte sind 0; Zähler und Solarquellen kommen wie gewohnt dazu
EXPORT void mon_ohne() { g.w.leeren(); g.w.da = true; basisNeu = true; }
// Akku-Größe aus den Modulen: der zusammengerechnete Bericht enthält die einzelnen Module nicht mehr
EXPORT void mon_wh(int wh) { if (wh > 0) g.w.wh = wh; basisNeu = true; }
// Anderer Speicher gewählt: nichts vom alten stehen lassen. Modellname des neuen im Puffer, leer = noch unbekannt
EXPORT void mon_leer() { g.w.leeren(); for (Gesamt &z : g.ges) z = Gesamt(); for (Werte &w : g.einzel) w.leeren(); snprintf(e.produkt, sizeof e.produkt, "%s", puffer); g.alterS = -1; basisNeu = true; }
EXPORT void mon_zeit(int hh, int mm, int ss, int alterS, int okHH, int okMM, int okSS) {
  // Nicht jede Sekunde neu zeichnen (Eugen 30.12.: alte Tablets werden warm), nur wenn man es sieht: Minute, „Stand“, warten, offline, Striche halten an
  auto stufe = [](int a) { return a < 0 ? 0 : a <= 10 && a <= g.altAb ? 1 : a <= g.altAb ? 2 : a <= 10 ? 3 : 4; };
  if (!g.uhr || g.hh != hh || g.mm != mm || (g.demo && g.ss != ss) || stufe(g.alterS) != stufe(alterS) || g.okHH != okHH || g.okMM != okMM || g.okSS != okSS) basisNeu = true;
  g.uhr = true; g.hh = hh; g.mm = mm; g.ss = ss; g.alterS = alterS; g.okHH = okHH; g.okMM = okMM; g.okSS = okSS;
}
EXPORT void mon_datum(int monat, int tag) { if (g.monat != monat || g.tag != tag) basisNeu = true; g.monat = monat; g.tag = tag; }
EXPORT void mon_wlan(int ok, int rssi) { if (g.wlanOk != (ok != 0) || g.wlanRssi != rssi) basisNeu = true; g.wlanOk = ok; g.wlanRssi = rssi; }
EXPORT void mon_sonne(float f) { g.sonneF = f; }
EXPORT void mon_zaehler(float w) { g.zaehler = w; basisNeu = true; }   // NAN = keiner
// Demomodus: Beispielanlage aus demo.h mit eigenen Einstellungen, wie am Board; die Berichte der App laufen in g weiter
EXPORT void mon_demo(int d) {
  if (g.demo == (d != 0)) return;
  g.demo = d; if (d) { demoAnlage(eDemo, e); demoSzene = 0; demoGesucht = false; }
  o.e = o2.e = d ? &eDemo : &e; o.zustNr = o2.zustNr = 0; basisNeu = true;
}
EXPORT void mon_sprache(int s) { sprache = e.sprache = s; basisNeu = true; }
EXPORT void mon_einst(int p0, int p1, int p2, int p3, int cap, int zone, int gesetzt) {
  e.peaks[0] = p0; e.peaks[1] = p1; e.peaks[2] = p2; e.peaks[3] = p3; e.cap = cap; e.zone = zone;
  e.gesetzt = (uint8_t)gesetzt; basisNeu = true;
}
// Texte (WLAN-Name, IP, PLZ, Smart Meter): Wert steht im Puffer
EXPORT void mon_text(int was) {
  if (was == 4) {                                  // weitere Speicher: IPs mit Komma
    e.mehrAnz = 0;
    for (char *a = puffer; *a && e.mehrAnz < SP_MAX - 1;) {
      char *k = strchr(a, ','); if (k) *k = 0;
      if (*a) { Fund &f = e.mehr[e.mehrAnz++]; f = Fund(); snprintf(f.ip, sizeof f.ip, "%s", a); }
      if (!k) break; a = k + 1;
    }
    basisNeu = true; return;
  }
  char *z = was == 0 ? e.ssid : was == 1 ? e.ip : was == 2 ? e.plz : e.zaehler;
  int n = was == 0 ? sizeof e.ssid : was == 1 ? sizeof e.ip : was == 2 ? sizeof e.plz : sizeof e.zaehler;
  snprintf(z, n, "%s", puffer); basisNeu = true;
}
// Einstellungen zurück an die App (nach W_SICHERN): 0-3 Module, 4 Akku, 5 Land, 6 Sprache
EXPORT int mon_e(int i) { return i < 4 ? e.peaks[i] : i == 4 ? e.cap : i == 5 ? e.zone : e.sprache; }
// Modulleistung je Speicher s (0 = erster): k 0–3 Wp, 4 = Bits wie Einst::gesetzt
EXPORT int mon_m(int s, int k) { return s < 0 || s >= SP_MAX ? 0 : k < 4 ? e.wp(s)[k] : e.ges(s); }
EXPORT void mon_modul(int s, int p0, int p1, int p2, int p3, int ges) {
  if (s < 1 || s >= SP_MAX) return;
  int *w = e.wp(s); w[0] = p0; w[1] = p1; w[2] = p2; w[3] = p3; e.ges(s) = (uint8_t)ges; basisNeu = true;
}
EXPORT char *mon_plz() { return e.plz; }
// Speichersuche der App in die Suchseite des Monitors
EXPORT void mon_suche(int laeuft) { g.sucheLaeuft = laeuft; if (laeuft) { g.fundAnz = 0; g.zfundAnz = 0; g.shfundAnz = 0; g.sucheMdns = -1; } basisNeu = true; }
EXPORT void mon_fund(int i) {                    // Puffer: "host\tip\tprodukt"
  if (i < 0 || i >= 6) return;
  Fund &f = g.funde[i]; char *a = puffer, *b = strchr(a, '\t'); if (!b) return; *b++ = 0;
  char *c = strchr(b, '\t'); if (!c) return; *c++ = 0;
  snprintf(f.host, sizeof f.host, "%s", a); snprintf(f.ip, sizeof f.ip, "%s", b); snprintf(f.produkt, sizeof f.produkt, "%s", c);
  if (g.fundAnz < i + 1) g.fundAnz = i + 1; basisNeu = true;
}
EXPORT void mon_suche_fertig(int geraete) { g.sucheLaeuft = false; g.sucheMdns = geraete; g.suchePort = 0; g.sucheAntwort = geraete; basisNeu = true; }
EXPORT void mon_zfund(int i) {                   // Smart Meter, Puffer: "ip\tmodell\tname"
  if (i < 0 || i >= 4) return;
  ZFund &z = g.zfunde[i]; char *a = puffer, *b = strchr(a, '\t'); if (!b) return; *b++ = 0;
  char *c = strchr(b, '\t'); if (!c) return; *c++ = 0;
  snprintf(z.ip, sizeof z.ip, "%s", a); snprintf(z.modell, sizeof z.modell, "%s", b); snprintf(z.name, sizeof z.name, "%s", c);
  if (g.zfundAnz < i + 1) g.zfundAnz = i + 1; basisNeu = true;
}
// Shellys mit Messung: gefundene (Puffer "ip\tmodell\tname"), gewählte (Puffer "ip\tname") und ihre Erzeugung (NAN = schweigt)
EXPORT void mon_shfund(int i, float w, int speist) {
  if (i < 0 || i >= 12) return;
  ShFund &f = g.shfunde[i]; char *a = puffer, *b = strchr(a, '\t'); if (!b) return; *b++ = 0;
  char *c = strchr(b, '\t'); if (!c) return; *c++ = 0;
  snprintf(f.ip, sizeof f.ip, "%s", a); snprintf(f.modell, sizeof f.modell, "%s", b); snprintf(f.name, sizeof f.name, "%s", c);
  f.w = w; f.speist = speist; if (g.shfundAnz < i + 1) g.shfundAnz = i + 1; basisNeu = true;
}
EXPORT void mon_sperre(int i) {                  // Shellys mit Passwort, Puffer: "ip\tmodell\tname"; -1 = neu anfangen
  if (i < 0) { g.sperrAnz = 0; basisNeu = true; return; }
  char *a = puffer, *b = strchr(a, '\t'); if (i >= SPERR_MAX || !b) return; *b++ = 0;
  char *c = strchr(b, '\t'); if (!c) return; *c++ = 0;
  ZFund &f = g.sperr[i]; snprintf(f.ip, sizeof f.ip, "%s", a); snprintf(f.modell, sizeof f.modell, "%s", b); snprintf(f.name, sizeof f.name, "%s", c);
  g.sperrAnz = i + 1; basisNeu = true;
}
EXPORT void mon_sh(int i, int wp, int ges) {     // i = 0 fängt die Auswahl neu an, i < 0: keine
  if (i <= 0) e.shAnz = 0;
  char *b = strchr(puffer, '\t'); if (i < 0 || !b) { basisNeu = true; return; }
  *b++ = 0; if (e.shNr(puffer) < 0 && e.shTippe(puffer, b)) {   // doppelt in der Liste: shTippe nähme sie sonst wieder heraus
    e.sh[e.shAnz - 1].wp = wp; e.sh[e.shAnz - 1].ges = (uint8_t)ges; } basisNeu = true;
}
static bool shSpeist = false;
EXPORT float mon_shlies() { float w; shSpeist = false; return leseShelly(puffer, w, shSpeist) ? w : NAN; }   // Antwort im Puffer -> Erzeugung
EXPORT int mon_shspeist() { return shSpeist; }
EXPORT int mon_shanz() { return e.shAnz; }
EXPORT char *mon_ship(int i) { static char leer[1] = ""; return i >= 0 && i < e.shAnz ? e.sh[i].ip : leer; }
EXPORT char *mon_shname(int i) { static char leer[1] = ""; return i >= 0 && i < e.shAnz ? e.sh[i].name : leer; }
EXPORT int mon_shwp(int i) { return i >= 0 && i < e.shAnz ? e.sh[i].wp : 0; }
EXPORT int mon_shges(int i) { return i >= 0 && i < e.shAnz ? e.sh[i].ges : 0; }
EXPORT void mon_shw(int i, float w) { if (i >= 0 && i < SH_MAX) { g.shW[i] = w; basisNeu = true; } }
EXPORT char *mon_zip() { return e.zaehler; }
EXPORT char *mon_ip() { return e.ip; }
EXPORT char *mon_mehr(int i) { static char leer[1] = ""; return i >= 0 && i < e.mehrAnz ? e.mehr[i].ip : leer; }
EXPORT void mon_einzel(int i, int n) {           // Bericht eines einzelnen Speichers; n = 0: antwortet nicht
  if (i < 0 || i >= SP_MAX) return;
  if (n <= 0) { g.einzel[i].da = false; basisNeu = true; return; }
  puffer[n < (int)sizeof puffer ? n : (int)sizeof puffer - 1] = 0; leseBericht(puffer, g.einzel[i]); basisNeu = true;
}
EXPORT void mon_gesamt(int i, int n) {           // Antwort des Energiezählers (Energy.GetLedger) von Speicher i; n = 0: gibt es nicht
  if (i < 0 || i >= SP_MAX) return;
  puffer[n < 0 ? 0 : n < (int)sizeof puffer ? n : (int)sizeof puffer - 1] = 0; Gesamt z; if (n > 0) leseGesamt(puffer, z); g.ges[i] = z; basisNeu = true;
}
EXPORT void mon_einzelwh(int i, int wh) { if (i >= 0 && i < SP_MAX && wh > 0) g.einzel[i].wh = wh; basisNeu = true; }   // Anker: Größe steht nicht im Bericht
EXPORT void mon_da(int n) { g.spDa = n; basisNeu = true; }                // so viele Speicher antworten gerade
// Börsenpreis über dem Netzkreis: geht = in diesem Land verfügbar, an = eingeschaltet, ct = aktueller Preis oder NAN
EXPORT void mon_preis(int geht, int an, float ct) {
  if (g.preisGeht == (geht != 0) && g.preisAn == (an != 0) && (g.preis == ct || (isnan(g.preis) && isnan(ct)))) return;
  g.preisGeht = geht; g.preisAn = an; g.preis = ct; basisNeu = true;
}
EXPORT void mon_preis_zu() { if (o.preisInfo || o2.preisInfo) { o.preisInfo = o2.preisInfo = false; basisNeu = true; } }   // Sprechblase dazu nach 5 s schließen
EXPORT int mon_seite() { return o.seite; }
EXPORT void mon_gehe(int s) { o.gehe((Seite)s); basisNeu = true; }
EXPORT int mon_tabs() { return o.tabs; }
EXPORT void mon_tabs_aus() { if (o.tabs) { o.tabs = false; basisNeu = true; } }

// Berührung wie in pvmonitor.ino: auf Hauptseiten blendet ein Tipp ins Leere
// die Reiterleiste ein, ein Tipp auf einen Knopf wirkt sofort.
// Rückgabe: Wünsche an die „Hardware“ (W_…), die die App ausführt oder übergeht.
EXPORT int mon_tippe(int x, int y) {
  bool direkt = !(o.hauptseite() && !o.tabs) || o.treffer(x, y) >= 0;
  if (!direkt) { if (o.tippNr >= 0) o.tippNr = -1; else o.tabs = true; basisNeu = true; return 0; }   // Erklärung offen: nur schließen
  o.wuensche = 0; o.tippe(x, y, g.demo ? sicht(o) : g);
  if (g.demo) { demoNachTipp(o, eDemo, e, demoGesucht); if (o.wuensche & W_LOGO) demoSzene = (demoSzene + 1) % DEMO_SZENEN; }
  basisNeu = true;
  int w = (int)o.wuensche; o.wuensche = 0; return w;
}
// Zweite Hälfte des Vollbilds (Eugen 21.12.): ein zweiter Monitor mit Fluss, Zustand oder Verlauf, eigene Reiter.
// Einstellungen und Einrichtung bleiben links: rechts hat die Reiterleiste nur Fluss, Zustand, Verlauf.
// Tipp auf den Solarkreis zeigt auch hier die Eingänge (Patrizia, 27.12.), aber nur zum Ansehen: Dort wirkt nur „Zurück“.
static bool seite2Erlaubt(Seite s) { return s == S_FLUSS || s == S_ZUSTAND || s == S_VERLAUF || s == S_MODULE; }
EXPORT int mon_tippe2(int x, int y) {          // wie links: ins Leere blendet die Reiter ein, ein Knopf wirkt sofort
  const Seite vorher = o2.seite;
  bool direkt = !(o2.hauptseite() && !o2.tabs) || o2.treffer(x, y) >= 0;
  basisNeu.h[1] = true;
  if (!direkt) { if (o2.tippNr >= 0) o2.tippNr = -1; else o2.tabs = true; return 0; }
  o2.wuensche = 0; o2.tippe(x, y, g.demo ? sicht(o2) : g); const int w = (int)o2.wuensche & W_PREIS; o2.wuensche = 0;   // rechts nur den Preis umschalten, sonst nichts
  if (!seite2Erlaubt(o2.seite)) o2.gehe(vorher);
  return w;
}
EXPORT int mon_seite2() { return o2.seite; }
EXPORT void mon_gehe2(int s) { if (seite2Erlaubt((Seite)s)) o2.gehe((Seite)s); basisNeu.h[1] = true; }
EXPORT int mon_tabs2() { return o2.tabs; }
EXPORT void mon_tabs2_aus() { if (o2.tabs) { o2.tabs = false; basisNeu.h[1] = true; } }

// Ein Bild: Seite (nur wenn nötig) neu, dann die laufenden Striche zur Zeit ms.
// Zwischen zwei neuen Seiten ändern sich nur Striche, Suchpunkte und Weihnachtslichter: Nur diese Rechtecke werden
// zurückgesetzt, neu gezeichnet und umgerechnet, sonst wäre die doppelte Auflösung für ältere Geräte zu viel.
struct Kasten { int x, y, w, h; };
static Kasten felder[2][80]; static int felderAnz[2] = {0, 0};     // je Hälfte; Anzahl −1 = das ganze Bild ist neu
static void feld(int h2, int x, int y, int w, int h) {
  if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 480) w = 480 - x; if (y + h > 480) h = 480 - y;
  if (w > 0 && h > 0 && felderAnz[h2] < 80) felder[h2][felderAnz[h2]++] = {x * LW_S, y * LW_S, w * LW_S, h * LW_S};
}
// Welche Stellen des Canvas die App nach mon_bild/mon_bild2 ausgeben muss: −1 = alles, 0 = nichts, sonst so viele Rechtecke
EXPORT int mon_felder(int h2) { return felderAnz[h2 & 1]; }
EXPORT int mon_feld(int h2, int i, int k) { const Kasten &f = felder[h2 & 1][i]; return k == 0 ? f.x : k == 1 ? f.y : k == 2 ? f.w : f.h; }
EXPORT void mon_neu() { basisNeu = true; }                        // Canvas leer oder neu im Bild: alles ausgeben
EXPORT int mon_px() { return PX; }
static uint32_t *haelfte(int h2, Oberflaeche &ob, Leinwand &Lw, uint16_t *bi, uint16_t *ba, uint32_t *ziel, uint32_t ms) {
  demoMs = ms;
  if (g.demo && ms / 3000 != demoTakt) { demoTakt = ms / 3000; basisNeu = true; }   // neue Werte alle 3 s, wie am Board
  static int tippAlt[2] = {-1, -1}; static uint32_t tippSeit[2];      // Erklärung zu einem Wort: nach 3 s zu, wie in pvmonitor.ino
  if (ob.tippNr != tippAlt[h2]) { tippAlt[h2] = ob.tippNr; tippSeit[h2] = ms; }
  else if (ob.tippNr >= 0 && ms - tippSeit[h2] > Oberflaeche::TIPP_MS) { ob.tippNr = tippAlt[h2] = -1; ob.neu = true; }
  const bool ganz = basisNeu.h[h2] || ob.neu;
  if (ganz) {
    ob.zeichne(Lw, sicht(ob)); memcpy(ba, bi, sizeof bild); basisNeu.h[h2] = false; ob.neu = false;
  }
  int &anz = felderAnz[h2]; Kasten *fe = felder[h2]; anz = 0;
  const bool fluss = ob.seite == S_FLUSS, laeuft = fluss && (g.demo || g.alterS <= 10);          // offline: keine laufenden Striche
  const bool licht = !h2 && fluss && ob.weihnacht == 1 && Oberflaeche::weihnachtszeit(g) && (g.demo || g.w.da);
  if (ob.suchAnim) feld(h2, Oberflaeche::PKT_X, Oberflaeche::PKT_Y, Oberflaeche::PKT_W, Oberflaeche::PKT_H);
  if (laeuft) for (int i = 0; i < ob.drahtAnz; i++) if (ob.draht[i].an) { int x, y, w, h; Oberflaeche::drahtRahmen(ob.draht[i], x, y, w, h); feld(h2, x, y, w, h); }
  if (licht) for (int i = 0; i < Oberflaeche::funkelAnz(); i++) { int x, y, w, h; Oberflaeche::funkelRahmen(i, ob.sternX, ob.sternY, x, y, w, h); feld(h2, x, y, w, h); }
  if (!ganz) for (int i = 0; i < anz; i++) { const Kasten &f = fe[i];
    for (int x = f.x; x < f.x + f.w; x++) memcpy(bi + (PX - 1 - x) * PX + f.y, ba + (PX - 1 - x) * PX + f.y, f.h * 2); }
  if (ob.suchAnim) {                                  // Suchpunkte wie am Board
    Lw.flaeche(Oberflaeche::PKT_X, Oberflaeche::PKT_Y, Oberflaeche::PKT_W, Oberflaeche::PKT_H, C_BG);
    Oberflaeche::suchPunkte(Lw, ms);
  }
  if (fluss) {
    if (ob.tabs) Lw.beschnitt(0, 0, 480, 400);        // wie am Board: nicht über die Reiterleiste
    if (laeuft) for (int i = 0; i < ob.drahtAnz; i++) Oberflaeche::striche(Lw, ob.draht[i], ms);
    if (licht) Oberflaeche::funkeln(Lw, ms, ob.sternX, ob.sternY);   // Stern und Lichter wie am Board
    Lw.beschnitt(0, 0, 480, 480);
  }
  if (ganz) { nachRgba(bi, ziel, 0, 0, PX, PX); anz = -1; }
  else for (int i = 0; i < anz; i++) nachRgba(bi, ziel, fe[i].x, fe[i].y, fe[i].x + fe[i].w, fe[i].y + fe[i].h);
  return ziel;
}
EXPORT uint32_t *mon_bild(uint32_t ms) { return haelfte(0, o, L, bild, basis, rgba, ms); }
// Rechts sitzt alles auf derselben Höhe wie links, nur die Kopfzeile fehlt (Eugen 22.12.)
EXPORT uint32_t *mon_bild2(uint32_t ms) {
  if (!seite2Erlaubt(o2.seite)) { o2.gehe(S_ZUSTAND); basisNeu.h[1] = true; }
  o2.ohneKopf = true;
  return haelfte(1, o2, L2, bild2, basis2, rgba2, ms);
}
