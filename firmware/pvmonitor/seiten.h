#pragma once
// Alle Bildschirme des Monitors. Ohne Arduino-Abhängigkeit: Die Seiten bekommen
// eine Leinwand und den aktuellen Stand (Lage) und zeichnen. Was angetippt werden
// kann, tragen sie dabei als Knopf ein. Die Hardware-Seite (pvmonitor.ino) liest
// die Wünsche der Oberfläche (WLAN suchen, verbinden, Speicher suchen, ...) aus
// und erledigt sie im Netz-Task.
//
// Maße: Flussdiagramm = App-Koordinaten mal 480/350, alle anderen Seiten nach
// den Entwürfen im Design-Canvas (je 480 x 480).

#include <time.h>
#include "leinwand.h"
#include "ikonen.h"
#include "daten.h"

// Einheiten (W, kWh, %, …) etwa 70 % so groß wie die Zahl, gleiche Familie (Eugen 8.12.)
static const Schrift *einheitKlein(const Schrift &f) {
  if (&f == &S261) return &S180;
  if (&f == &S233) return &S160;
  if (&f == &S220) return &S150;
  if (&f == &S200) return &S140;
  if (&f == &S180) return &S125;
  if (&f == &S160) return &S115;
  if (&f == &S150) return &S105;
  if (&f == &B219) return &B150;
  if (&f == &R200 || &f == &R190) return &R140;
  if (&f == &R180 || &f == &R171) return &E125;   // Einheiten bleiben Manrope
  if (&f == &R165 || &f == &R160) return &R115;
  if (&f == &R150 || &f == &R140 || &f == &R135) return &E105;
  if (&f == &M178 || &f == &M171) return &M125;
  return nullptr;                                 // kleinere Schriften bleiben, wie sie sind
}
static struct EinheitStart { EinheitStart() { Leinwand::einheitSchrift = einheitKlein; } } einheitStart;
#include "texte.h"
#if LW_S == 1
#include "muetze.h"
#else
#include "muetze2.h"
#endif

// Firmware-Name aus der Nummer (Eugen 11.12.): ab 2026-12-11 zählt die Firmware
// nach Datum, Nummer JJJJMMTTNN (NN = wievielter Bau am Tag). Angezeigt wird
// nur das Datum, ein zweiter Bau am selben Tag bekommt .2 usw. Kleine Zahlen
// sind alte Builds (bis 49) oder das App-Build in der Vorschau.
static void fwName(char *b, size_t n, int nr) {
  if (nr < 1000000000) { snprintf(b, n, "Build %d", nr); return; }
  int t = nr / 100, k = nr % 100;
  if (k > 1) snprintf(b, n, "%04d-%02d-%02d.%d", t / 10000, t / 100 % 100, t % 100, k);
  else snprintf(b, n, "%04d-%02d-%02d", t / 10000, t / 100 % 100, t % 100);
}

// Glitzerpunkte auf der Tanne (Weihnachten, Eugen 13.12.: viele). Plätze nur dort, wo bei 800 Plus und Pro 2
// (auch mit 4-stelligen Werten und Off-Grid) mindestens 7 px rundum frei ist; Abstand untereinander >= 21 px.
// Außerhalb der Struktur, weil der Kern 2.0.14 statische Feld-Mitglieder sonst nicht verlinkt.
static const int16_t GLITZER[][2] = {{243, 84},{203, 181},{272, 187},{251, 190},{223, 191},{183, 195},{295, 202},{261, 209},{213, 217},{195, 228},{273, 228},{250, 230},{308, 239},{173, 240},{213, 240},{325, 254},{163, 261},{152, 290},{329, 297},{350, 307},{215, 312},{281, 313},{140, 314},{116, 318},{255, 318},{187, 320},{301, 321},{165, 325},{325, 325},{227, 331},{145, 335},{208, 340},{279, 340},{178, 343},{251, 344},{347, 345},{303, 346},{326, 348},{155, 355},{223, 359},{281, 362},{131, 364},{183, 364},{354, 365},{312, 368},{333, 368},{379, 368},{261, 371},{88, 377},{115, 378},{203, 380},{146, 382}};
static const int GLITZER_ANZ = sizeof(GLITZER) / sizeof(GLITZER[0]);

static const uint16_t C_TANNE = rgb(0x123826);

// Fertig gemalte Tanne (Eugen 13.12.: Monitor hing). Die Tanne aus Vielecken kostet am Board weit über eine
// Sekunde Rechenzeit – bei jedem Neuzeichnen (Bericht alle 3 s, jeder Tipp). Deshalb einmal in diesen Puffer
// malen und danach nur kopieren. Den Puffer stellt der Aufrufer (Board: PSRAM, App: statisch); ohne Puffer
// wird wie bisher direkt gemalt.
static const int TANNE_X = 40, TANNE_Y = 56, TANNE_W = 400, TANNE_H = 384;
static uint16_t *tannePuffer = nullptr;   // TANNE_W * TANNE_H Pixel
static volatile bool tanneMalt = false;   // wird gerade im Hintergrund gemalt (Board)
static volatile bool tanneFertig = false;   // Weihnachtstanne: kräftiger als der Grund, aber noch Hintergrund

// ---------- Farben (dunkles Thema der App) ----------
// Variante F ("Nacht & Gold") seit 25.11.2026 - dieselben Werte wie das
// dunkle Thema der App. Kreisgrund und Ringspur sind die Knotenfarbe zu 10 bzw.
// 25 % auf dem Grund (Haus 8/20 %, weil es fast weiß ist).
static const uint16_t C_BG = rgb(0x0B0D12), C_CARD = rgb(0x14171E), C_CARD2 = rgb(0x1A1E26),
  C_LINE = rgb(0x20242D), C_LINE2 = rgb(0x1A1E26), C_LINE3 = rgb(0x2A2F3A),
  C_TEXT = rgb(0xF2F4F8), C_MUTED = rgb(0xA3AAB7), C_MUTED2 = rgb(0xBFC5D0), C_DIM = rgb(0x646B7A),
  C_SOLAR = rgb(FARBE_DUNKEL_SOLAR), C_HOME = rgb(FARBE_DUNKEL_HOME), C_BAT = rgb(FARBE_DUNKEL_BAT),
  C_GRID = rgb(FARBE_DUNKEL_GRID), C_OK = C_BAT, C_WARN = rgb(0xF87171), C_HEAT = rgb(0xF0954F),
  C_WAHL = rgb(0x54B892),                                        // Rahmen um alles Ausgewählte und Eingeschaltete, dezent (Eugen 30.12.), die Schrift dazu in C_BAT (31.12.); gleich --gewaehlt in index.html
  C_LIMLO = C_WARN, C_LIMHI = rgb(0x6FA8FF),
  C_SOLARBG = rgb(0x22200F), C_SOLARLN = rgb(0x412E1B), C_GRIDBG = rgb(0x181B21), C_GRIDLN = rgb(0x2C3343),
  C_HOMEBG = rgb(0x1E2025), C_HOMELN = rgb(0x3A3C42), C_BATBG = rgb(0x111B1C), C_BATLN = rgb(0x1E4136),
  C_ONBAT = rgb(0x06261B), C_NACHT = rgb(0x12151C), C_TASTE = rgb(0x1A1E26), C_SONDER = rgb(0x20242D),
  C_NAV = rgb(0x14171E), C_TABON = rgb(0x20242D);

// ---------- Zustand, den die Hardware liefert ----------
struct Netz { char ssid[33]; int rssi; bool offen; };
struct Fund { char host[48]; char ip[16]; char produkt[32]; };

static const int SLOTS = 288;            // 5-Minuten-Werte eines Tages
static const int TAGE_MAX = 31;               // Verlauf: so viele Tage (mit heute) am Display und in der App – ein Monat
struct Verlauf {
  uint32_t tag = 0;                      // JJJJMMTT, 0 = leer
  int16_t solar[SLOTS], haus[SLOTS], laden[SLOTS], netz[SLOTS];   // -1 = keine Daten
  float whSolar = 0, whHaus = 0, whNetz = 0, whEinsp = -1;         // whEinsp -1 = nicht messbar (kein Zähler)
  // Ab Firmware 46 (Eugen 9.12.): Ladestand je 5 Minuten in %, zweite Skala rechts.
  // Steht am Ende, damit Tagesdateien des alten Formats (ohne soc) lesbar bleiben.
  int16_t soc[SLOTS];
  void leeren(uint32_t t) {
    tag = t; whSolar = whHaus = whNetz = 0; whEinsp = -1;
    for (int i = 0; i < SLOTS; i++) solar[i] = haus[i] = laden[i] = netz[i] = soc[i] = -1;
  }
};
// Buchen in den Tagesverlauf: 5-Minuten-Mittel je Kurve, Tagesenergie integriert. Ein Code für Display und App
// (die App bucht, solange sie läuft, z. B. im Vollbild auf einem Tablet – Eugen 21.12.).
struct Buchung {
  int slotAkt = -1; float sumS = 0, sumH = 0, sumL = 0, sumN2 = 0; int sumN = 0, sumHn = 0;
  uint32_t letzte = 0;                   // ms der letzten Buchung, 0 = keine
  void neu() { slotAkt = -1; letzte = 0; }
  // v muss schon für den Tag stehen (v.tag); hh:mm Ortszeit, ms laufende Uhr, z Smart Meter (NAN = keiner), extra = Shellys
  void buche(Verlauf &v, int hh, int mm, uint32_t ms, const Werte &w, float z, float extra) {
    int slot = (hh * 60 + mm) / 5; if (slot < 0 || slot >= SLOTS) return;
    if (slot != slotAkt) { slotAkt = slot; sumS = sumH = sumL = sumN2 = 0; sumN = sumHn = 0; }
    float solar = w.n(F_SOLAR) + extra, haus = w.n(F_HOME), laden = w.n(F_LADEN), netz = w.n(F_GRID), einsp = 0;
    float xRest = extra - fminf(extra, netz);   // lädt der Speicher über AC, kommt das zuerst von der zweiten Anlage
    float eigen = haus + xRest;   // Eigenverbrauch = was vom Speicher im Haus bleibt (ohne Zähler: die ganze Abgabe)
    // Mit Smart Meter wie in der App: Haus = Abgabe + Zähler − Netzladen, Netz = Bezug, dazu Einspeisung
    if (!isnan(z)) { haus = hausVerbrauch(haus, z, netz, extra); netz = fmaxf(0, z); einsp = fmaxf(0, -z); eigen = fmaxf(0, eigen - einsp); if (v.whEinsp < 0) v.whEinsp = 0; }
    else { netz -= extra - xRest; haus += xRest; }
    sumS += solar; if (!isnan(haus)) { sumH += haus; sumHn++; } sumL += laden; sumN2 += netz; sumN++;
    v.solar[slot] = (int16_t)lroundf(sumS / sumN);
    if (sumHn) v.haus[slot] = (int16_t)lroundf(sumH / sumHn);   // unbekannt: Lücke in der Kurve
    v.laden[slot] = (int16_t)lroundf(sumL / sumN);
    v.netz[slot] = (int16_t)lroundf(sumN2 / sumN);
    { float soc = w.f[F_SOC]; if (!isnan(soc) && soc >= 0 && soc <= 100) v.soc[slot] = (int16_t)lroundf(soc); }   // Rohwert: fehlend bleibt NaN, nicht 0 %
    if (letzte) {
      // Lücke über 45 s (Speicher weg, WLAN weg; nachts fragt das Display alle 20 s, ein Aussetzer darf sein): gar nicht integrieren, der erste Wert danach ist nur der neue
      // Startpunkt (Copilot 13.12.: vorher wurden 30 s mit diesem Wert hochgerechnet, bei 600 W 5 Wh zu viel)
      uint32_t d = ms - letzte;
      if (d <= 45000) {
        float h = d / 3600000.0f;
        // whHaus ist die Kachel Eigenverbrauch: mit Zähler nicht der ganze Hausverbrauch samt Netzbezug (Copilot 13.12.)
        v.whSolar += solar * h; v.whHaus += eigen * h; v.whNetz += netz * h;
        if (!isnan(z)) v.whEinsp += einsp * h;
      }
    }
    letzte = ms ? ms : 1;
  }
};

// Größe einer Tagesdatei vor Firmware 46 (alles vor soc)
static const unsigned VERLAUF_ALT = (unsigned)__builtin_offsetof(Verlauf, soc);

static const uint8_t SOLAR_AUS = 0x20;
static const uint8_t FREMD_PV = 0x40;      // Bit 6: eine Dachanlage, die niemand misst, hat sich durch Überschuss verraten (Igbert, Frank, 23.12.)
struct Einst {
  char ssid[33] = "", pass[65] = "", ip[16] = "", host[48] = "", produkt[32] = "";
  // Weitere Speicher, deren Werte dazugerechnet werden (Eugen 17.12.)
  Fund mehr[SP_MAX - 1] = {}; int mehrAnz = 0;
  char plz[6] = "";                      // Postleitzahl für Sonnenauf- und -untergang
  char zaehler[16] = "";                 // IP des Smart Meters (Zendure, Shelly, EcoTracker), leer = keiner
  int peaks[4] = {200, 200, 200, 200};
  int cap = 0;                           // Wh, 0 = aus der Zahl der Packs
  // Bit 0–3 PV1–PV4, Bit 4 Akku: vom Nutzer eingetragen oder aus der App mitgeflasht (grün), sonst Vorgabe der
  // Firmware (gelb) – Eugen 14.12.
  // Bit 5 (SOLAR_AUS): Solar ausgeblendet, Speicher ohne Module (DerRenz, Forum 20.12.)
  uint8_t gesetzt = 0;
  // Dasselbe für die weiteren Speicher (Bit 0–3 und 5). Gehört zum Speicher: spWeg()/spDazu() nehmen es mit (Eugen 20.12.)
  int mehrWp[SP_MAX - 1][4]; uint8_t mehrGes[SP_MAX - 1];
  void mehrLeer(int i) { for (int &x : mehrWp[i]) x = 200; mehrGes[i] = 0; }
  // Shellys, an denen eine weitere Solaranlage hängt. In wp()/ges() stehen sie hinter den Speichern (ab SP_MAX).
  struct Sh { char ip[16]; char name[24]; int wp; uint8_t ges; } sh[SH_MAX] = {}; int shAnz = 0;
  Einst() { for (int i = 0; i < SP_MAX - 1; i++) mehrLeer(i); }
  int *wp(int s) { return s >= SP_MAX ? &sh[s - SP_MAX].wp : s ? mehrWp[s - 1] : peaks; }
  uint8_t &ges(int s) { return s >= SP_MAX ? sh[s - SP_MAX].ges : s ? mehrGes[s - 1] : gesetzt; }
  int shNr(const char *ip) const { for (int i = 0; i < shAnz; i++) if (!strcmp(sh[i].ip, ip)) return i; return -1; }
  // an- oder abwählen; false = schon SH_MAX gewählt
  bool shTippe(const char *ip, const char *name) {
    int i = shNr(ip);
    if (i >= 0) { for (; i + 1 < shAnz; i++) sh[i] = sh[i + 1]; shAnz--; return true; }
    if (shAnz >= SH_MAX) return false;
    Sh &s = sh[shAnz++]; snprintf(s.ip, sizeof s.ip, "%s", ip); snprintf(s.name, sizeof s.name, "%s", name); s.wp = 800; s.ges = 0; return true;
  }
  // PV-Anlage ohne Speicher (Eugen 28.12.): Smart Meter und mindestens eine Solarquelle, aber kein Speicher gewählt. Kein eigener
  // Schalter: Wer später einen Speicher auswählt, hat damit wieder die gewohnte Anzeige. Gleich ohneSp() in www/index.html.
  bool ohneSp() const { return !ip[0] && zaehler[0] && shAnz > 0; }
  int nachtHell = 20;                    // Prozent
  int zone = 0;
  int sprache = 0;
  int lage = 0;                          // 0 = 3D-Ständer (Board 90° gedreht), 1 = Halterung (Board gerade), 2 und 3 = jeweils andersherum, siehe bildlage.h
};

struct Lage {
  // Börsenpreis in ct/kWh über dem Netzkreis, ein Tipp auf den Kreis schaltet ihn um (Matthias/Eugen 27.12.). Nur diese eine Zahl, keine eigene Seite.
  bool preisGeht = false, preisAn = false; float preis = NAN;   // preisGeht: in diesem Land zu haben; NAN = noch keiner da
  Werte w;
  Werte einzel[SP_MAX];                  // bei mehreren: jeder Speicher für sich (Zustand), .da = antwortet gerade
  Gesamt ges[SP_MAX];                    // Energiezähler je Speicher, nur wo es sie gibt (Zustand, „Gesamt seit Inbetriebnahme“)
  uint8_t haStand = 0;                   // Home Assistant: 0 = noch nicht verbunden, 1 = verbunden, aber nichts ausgewählt, 2 = Auswahl da
  int spDa = 1;                          // so viele der gewählten Speicher antworten gerade
  int alterS = -1;                       // Sekunden seit dem letzten Bericht, -1 = noch keiner
  int altAb = 10;                        // ab so vielen Sekunden offline; am Display nachts mehr, weil es dann seltener fragt
  bool uhr = false; int hh = 0, mm = 0, ss = 0;
  int32_t datum = 0;                     // heute als JJJJMMTT, 0 = Uhr noch nicht gestellt
  int monat = 0, tag = 0;                // Datum (für die Weihnachtsmütze im Dezember)
  int okHH = 0, okMM = 0, okSS = 0;      // Uhrzeit des letzten guten Berichts
  bool wlanOk = false; int wlanRssi = 0; // WLAN des Monitors selbst
  float sonneF = -1;                     // Tageslauf 0..1 zwischen Auf- und Untergang, <0 = nachts/unbekannt
  Netz netze[24]; int netzAnz = 0; bool scanLaeuft = false;
  Fund funde[6]; int fundAnz = 0; bool sucheLaeuft = false;
  ZFund zfunde[4]; int zfundAnz = 0;     // bei der letzten Suche gefundene Smart Meter
  ZFund sperr[SPERR_MAX]; int sperrAnz = 0;   // Shellys mit Passwort: nennen nur Modell und Namen (Mave242, Forum 30.12.)
  ShFund shfunde[12]; int shfundAnz = 0; // gefundene Shellys mit Messung (nicht die Smart Meter)
  float shW[SH_MAX] = {NAN, NAN, NAN, NAN};        // Erzeugung an den gewählten Shellys, NAN = antwortet nicht
  int verbinden = 0;                     // 0 nichts, 1 läuft, 2 ok, 3 Fehler
  int build = 0;
  bool demo = false;                     // Demomodus: Beispielanlage aus demo.h
  float zaehler = NAN;                   // Smart Meter, Netzleistung (+ Bezug, − Einspeisung), NAN = keiner
  Verlauf *verlauf = nullptr;
  int verlTage = 1;                      // gespeicherte Tage (mit heute), höchstens TAGE_MAX
  // Update über WLAN
  int updBuild = 0;                      // neuestes Build auf GitHub, 0 = unbekannt
  // Neuerungen der noch nicht installierten Builds (aus aenderungen.txt), neuestes zuerst
  static const int NEU_MAX = 8, NEU_LEN = 240;   // je Build Punkte mit „;“ getrennt
  int neuAnz = 0, neuMehr = 0; int neuNr[NEU_MAX] = {}; char neuText[NEU_MAX][5][NEU_LEN] = {};
  int updStatus = 0;                     // 0 nichts, 1 prüft, 2 lädt, 3 fertig, 4 Fehler
  int updProzent = 0; bool updGeprueft = false; char updFehler[64] = "";
  time_t updZeit = 0;                    // Zeitpunkt der letzten erfolgreichen Prüfung
  // Ergebnis der letzten Speichersuche, -1 = noch keine
  int sucheMdns = -1, suchePort = -1, sucheAntwort = -1;
};

// ---------- Knöpfe ----------
enum KnopfId {
  K_NETZ = 1, K_WEITERE, K_NAME, K_TASTE, K_ZEIGEN, K_VERBINDEN, K_ZURUECK,
  K_GERAET, K_NEU_SUCHEN, K_IP, K_SP_AENDERN, K_WLAN_AENDERN, K_FELD, K_SPRACHE, K_SERIENNR,
  K_REGLER, K_ZAHL, K_OK, K_NOCHMAL, K_NEU_NETZE, K_UPDATE, K_UPD_PRUEFEN, K_UPD_INSTALL, K_TAB, K_LOGO, K_VERL_TAG, K_RESET_SEITE, K_RESET, K_SPAETER, K_LAND, K_DANKE_ZU, K_DREHEN, K_WEITER_START, K_FERTIG, K_NEU_AUF, K_NEU_BL, K_NEU_ZU, K_HAUS, K_SP_FERTIG, K_ZUST_SP, K_MODUL, K_SOLAR, K_MODULE, K_SHELLY, K_SH_BL, K_SH_WEITER, K_PREIS, K_OHNE_SP, K_KURVE, K_TIPP
};
// PV-Monitor auf seinem Ständer – Linie für Linie aus der Vorlage (wie App-
// und Reiter-Icon, assets/pvmonitor-icon.svg). Kachel 24 x 24.
static const float PVM_P[] = {
    9.34f, 17.23f, 9.15f, 17.22f, 8.93f, 17.12f,
    8.87f, 17.07f, 8.38f, 17.07f,
    18.78f, 13.19f, 18.96f, 12.68f, 18.96f, 12.21f, 17.17f, 2.84f, 17.05f, 2.52f, 16.84f, 2.34f, 16.1f, 2.26f,
    9.38f, 17.27f, 9.49f, 17.96f, 10.17f, 21.05f, 10.22f, 21.42f, 10.2f, 21.72f,
    4.3f, 17.04f, 4.65f, 17.19f, 7.94f, 19.37f, 8.21f, 19.45f, 8.39f, 19.39f, 8.47f, 19.22f, 8.47f, 19.04f, 8.15f, 17.47f, 8.17f, 17.23f, 8.32f, 17.09f,
    7.66f, 15.12f, 7.66f, 14.85f, 6.06f, 6.63f, 6.03f, 6.29f, 6.15f, 5.9f, 6.27f, 5.75f, 6.87f, 5.46f, 14.98f, 2.09f, 15.53f, 2.0f, 15.9f, 2.08f, 16.05f, 2.22f,
    4.25f, 16.98f, 4.33f, 16.68f, 4.46f, 16.56f, 7.11f, 15.33f, 7.61f, 15.17f,
    18.74f, 13.23f, 18.28f, 13.38f, 10.06f, 17.05f, 9.42f, 17.23f,
    8.93f, 17.06f, 8.96f, 16.76f, 8.89f, 16.21f, 7.08f, 6.95f, 7.08f, 6.55f, 7.15f, 6.32f, 7.29f, 6.15f, 7.47f, 6.03f, 15.93f, 2.49f, 16.05f, 2.3f,
    10.18f, 21.72f, 9.75f, 21.6f, 4.2f, 17.84f, 4.06f, 17.65f, 4.04f, 17.44f, 4.12f, 17.15f, 4.21f, 17.04f,
    10.21f, 21.75f, 10.35f, 21.94f, 10.48f, 22.0f, 11.01f, 21.89f, 19.3f, 18.12f, 19.83f, 17.83f, 19.92f, 17.7f, 19.96f, 17.44f, 19.23f, 13.8f, 19.11f, 13.41f, 18.79f, 13.24f,
    8.33f, 17.03f, 7.96f, 16.45f, 7.74f, 15.32f, 7.67f, 15.18f,
    16.12f, 3.54f, 15.9f, 3.54f, 15.53f, 3.66f, 8.78f, 6.47f, 8.31f, 6.7f, 8.16f, 6.87f, 8.1f, 7.13f, 8.15f, 7.68f, 9.68f, 15.56f, 9.83f, 15.8f, 10.04f, 15.84f, 10.19f, 15.82f, 11.03f, 15.48f, 17.65f, 12.54f, 17.81f, 12.44f, 17.92f, 12.29f, 17.97f, 12.1f, 17.94f, 11.81f, 16.49f, 4.12f, 16.39f, 3.75f, 16.32f, 3.65f, 16.15f, 3.55f};
static const uint8_t PVM_ANF[] = {0, 3, 5, 12, 17, 27, 38, 43, 47, 57, 64, 75, 79};
static const uint8_t PVM_ANZ[] = {3, 2, 7, 5, 10, 11, 5, 4, 10, 7, 11, 4, 22};
static void pvmZeichnung(Leinwand &L, float x, float y, float k, float strich, uint16_t c) {
  float p[64];
  for (unsigned j = 0; j < sizeof PVM_ANZ; j++) {
    const float *q = PVM_P + 2 * PVM_ANF[j];
    for (int i = 0; i < PVM_ANZ[j]; i++) { p[2 * i] = x + q[2 * i] * k; p[2 * i + 1] = y + q[2 * i + 1] * k; }
    L.polylinie(p, PVM_ANZ[j], strich, c, false);
  }
}
// Sprachen der Einstellungsseite: weitere hier anhängen (und in texte.h) –
// geblättert wird mit ‹ ›, egal wie viele es sind.
static const char *const SPRACHEN[] = {"Deutsch", "Русский", "English", "Français", "Español"};   // Index wie TEXTE[]
static const int SPRACHEN_ANZ = sizeof SPRACHEN / sizeof SPRACHEN[0];
// Reihenfolge beim Blättern: Deutsch, English, Русский (Eugen 7.12.)
static const int SPRACH_REIHE[] = {0, 2, 4, 3, 1};   // Deutsch, English, Español, Français, Русский

struct Knopf { int16_t x, y, w, h; uint8_t id; int16_t arg; };

enum Seite { S_FLUSS, S_ZUSTAND, S_VERLAUF, S_EINST, S_NETZE, S_TASTATUR, S_SPEICHER, S_ZAHL, S_MELDUNG, S_UPDATE, S_RESET, S_DANKE, S_START, S_ANLAGE, S_NEU, S_MODULE, S_SHELLY };

// Wünsche an die Hardware
enum { W_SCAN = 1, W_VERBINDEN = 2, W_SUCHE = 4, W_SICHERN = 8, W_GERAET = 16, W_HELL = 32, W_ZONE = 64,
       W_UPD_PRUEFEN = 128, W_UPD_LADEN = 256, W_LOGO = 512, W_VERL_TAG = 1024,
       W_RESET_VERLAUF = 2048, W_RESET_ALLES = 4096, W_LAGE = 8192, W_ZAEHLER = 16384, W_PREIS = 32768 };

// Eine Leitung im Flussdiagramm mit ihren laufenden Strichen
struct Draht { float x0, y0, x1, y1; uint16_t farbe[3]; int anz; bool rueck; bool an; float dicke; };

static const float K = 480.0f / 350.0f;
static const float OFFGRID_MAX_W = 1000;   // Dauerleistung der Off-Grid-Dose
static inline float AX(float x) { return x * K; }
// Spreizung (Zählung in 10 mV) bewerten: kurz vor voll laufen die Zellen normal auseinander (Foren, André 21.12.)
// höchste Zelle ab 3,40 V: bis 50 mV gut, bis 150 mV normal, darüber auffällig; darunter wie bisher bis 30 / 70 mV
static inline uint16_t spreizFarbe(float mx, int s) {
  if (mx >= 340) return s <= 5 ? C_OK : s <= 15 ? C_TEXT : C_WARN;
  return s <= 3 ? C_OK : s <= 7 ? C_TEXT : C_WARN;
}
static float FLUSS_DY = 0;                         // Energiefluss ohne Solarzweig rückt nach oben (DerRenz, 21.12.)
static inline float AY(float y) { return (y + 60 + FLUSS_DY) * K; }

// ---------- Hilfen ----------
// Einheiten in der gewählten Sprache: nur Russisch schreibt sie anders (Eugen 25.12.). A und °C sehen gleich aus.
static const char *eW() { return sprache == 1 ? "Вт" : "W"; }
static const char *eV() { return sprache == 1 ? "В" : "V"; }
static const char *eMV() { return sprache == 1 ? "мВ" : "mV"; }
static void fmtW(char *b, int n, float w) {
  if (isnan(w)) snprintf(b, n, "– %s", eW()); else snprintf(b, n, "%d %s", (int)lroundf(w), eW());
}
// Zahl mit Komma, Minus als echtes Minuszeichen
static void fmtKomma(char *b, int n, float v, int stellen) {
  char t[24]; snprintf(t, sizeof t, "%.*f", stellen, fabsf(v));
  if (sprache != 2) for (char *p = t; *p; p++) if (*p == '.') *p = ',';   // nur Englisch: Dezimalpunkt
  snprintf(b, n, "%s%s", v < 0 && lroundf(v * powf(10, stellen)) != 0 ? "\xE2\x88\x92" : "", t);
}
static void ikone(Leinwand &L, const float *ik, float dx, float dy, float s, float strich, uint16_t c, bool fuellen = false) {
  int teile = (int)ik[0], i = 1;
  static float pts[512];
  for (int t = 0; t < teile; t++) {
    int n = (int)ik[i], zu = (int)ik[i + 1]; i += 2;
    int m = n < 256 ? n : 256;
    for (int k = 0; k < m; k++) { pts[2 * k] = dx + ik[i + 2 * k] * s; pts[2 * k + 1] = dy + ik[i + 2 * k + 1] * s; }
    i += 2 * n;
    if (fuellen) L.vieleck(pts, m, c); else L.polylinie(pts, m, strich, c, zu);
  }
}

struct Oberflaeche {
  Seite seite = S_FLUSS;
  int zustNr = 0, zustAnz = 1;           // Zustand: gezeigte Seite (bei mehreren Speichern 0 = Gesamt) und Zahl der Seiten
  bool snVoll = false;                   // Akku-Einzelseite: ganze Seriennummer nach Tippen (Energy4Me, Forum 29.12.), beim Verlassen wieder kurz
  bool modAendern = false;               // von dort weiter zum Ändern: zurück geht es erst wieder zur Anzeige
  bool modVonFluss = false;              // Seite Modulleistung über den Solarkreis geöffnet: zurück geht es dorthin
  int zustModul = -1;                    // angetipptes Akkumodul, -1 = Übersicht, -2 = Gesamt seit Inbetriebnahme
  bool ohneKopf = false, ohneEinst = false;                 // Kopfzeile samt Sonne weglassen (App, Vollbild rechts)
  uint8_t verlAus = 0, verlDa = 15;      // Verlauf: ausgeblendete und vorhandene Kurven, Bit 0 Solar, 1 Haus, 2 Netz, 3 Akku (Matthias/Eugen 28.12.); bis zum Neustart
  int verlTag = 0;                       // Verlauf: 0 = heute, 1 = gestern … TAGE_MAX − 1
  int resetScharf = 0;                   // Zurücksetzen: 1/2 = erster Tipp erfolgt, zweiter löst aus
  Knopf kn[96]; int knAnz = 0;
  bool preisInfo = false;                // Sprechblase zum Börsenpreis, einige Sekunden nach dem Einschalten
  uint32_t wuensche = 0;
  Einst *e = nullptr;
  Draht draht[8]; int drahtAnz = 0;
  bool neu = true;                    // ganze Seite neu zeichnen

  // Einrichtung und Eingaben
  int netzSeite = 0;                  // Blättern in der Netzliste
  char eingabe[65] = ""; bool zeigen = true;
  int tastModus = 0;                  // 0 klein, 1 groß, 2 Zeichen, 3 Zeichen 2
  int tastZweck = 0;                  // 0 Passwort, 1 Netzname
  char zielSsid[33] = "";
  // Einrichtung: Auswahl der Speicher, gilt erst mit dem Bestätigen. wahlDa = für diese Suche schon vorbelegt
  char wahl[SP_MAX][16] = {}; int wahlAnz = 0; bool wahlDa = false, dtuVor = false;
  int zahlFeld = 0; int zahlSp = 0;                   // 0..3 PV, 4 Kapazität, 5 IP
  Seite zahlZurueck = S_EINST;        // wohin nach der Zahleneingabe
  int neuSeite = 0, neuGezeigt = 0;   // Fenster „Neu seit Build“: Blattseite, zuletzt gezeigt für Build
  bool suchAnim = false;              // Suchpunkte laufen (zeichnet die Hardware als Teilbild)
  char meldung[96] = ""; bool meldungFehler = false;
  bool einrichtung = false;           // erster Start: Schritte 1-3

  void knopf(float x, float y, float w, float h, uint8_t id, int arg = 0) {
    if (knAnz < 96) kn[knAnz++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id, (int16_t)arg};
  }
  void gehe(Seite s) { snVoll = false; tippNr = -1; if (seite != S_ZUSTAND || s != S_ZUSTAND) zustModul = -1; if (s == S_VERLAUF && seite != S_VERLAUF) verlTag = 0; seite = s; neu = true; }

  // ===================== gemeinsame Teile =====================
  bool tabs = false;                  // Reiterleiste eingeblendet (setzt die Hardware)
  // Weihnachten (Eugen 13.12.): Haus antippen schaltet reihum 0 = nur Mütze -> 1 = Tanne, Stern, Glitzer -> 2 = nichts -> 0
  uint8_t weihnacht = 0;
  float sternX = -1, sternY = 0;      // Platz des Sterns auf der gezeichneten Seite (für das Teilbild)

  // WLAN-Stufe wie in der App: ab -55 dBm vier Balken, -67 drei, -75 zwei, sonst einer
  static int rssiStufe(int r) { return !r ? 0 : r >= -55 ? 4 : r >= -67 ? 3 : r >= -75 ? 2 : 1; }
  // Vier Balken 6/10/14/18 hoch, 4 breit, 3 Abstand (mal m); unten bei yu.
  // aus = true: alle rot, wie ohne WLAN.
  void wlanBalken(Leinwand &L, float x, float yu, int stufe, float m, bool aus) {
    for (int i = 0; i < 4; i++) {
      float h = (6 + 4 * i) * m;
      L.rund(x + i * 7 * m, yu - h, 4 * m, h, 2 * m, aus ? C_WARN : i < stufe ? C_OK : C_LINE3);
    }
  }
  // Logo der App, Kantenlänge s px: der PV-Monitor (wie das App-Icon)
  void logo(Leinwand &L, float x, float y, float s) {
    L.rund(x, y, s, s, 13 * s / 42, C_CARD2);
    float k = s * 0.92f / 24;
    pvmZeichnung(L, x + s * 0.04f, y + s * 0.04f, k, fmaxf(1.0f, 0.9f * k), C_BAT);
  }
  // Kopfreihe wie im Flussdiagramm der App (dort y = -37): winziges Logo und
  // "PV-Monitor" links, WLAN des Monitors und "Stand" rechts. Darüber hat die
  // Sonne ihre eigene Spur am oberen Rand.
  void kopf(Leinwand &L, const Lage &g) {
    if (ohneKopf) return;                          // zweite Hälfte des Vollbilds: Logo, Uhr, WLAN und Sonne stehen schon links (Eugen 26.12.)
    if (weihnacht == 1 && weihnachtszeit(g)) sternMerken(g); else sonne(L, g);
    float yb = AY(-37);
    logo(L, 14, AY(-52), 17 * K);
    L.text(14 + 17 * K + 5, yb, "PV-Monitor", M178, C_MUTED);
    char t[40];
    bool offline = g.alterS > g.altAb;
    if (g.demo) snprintf(t, sizeof t, "Demo  %02d:%02d:%02d", g.hh, g.mm, g.ss);   // zwei Leerzeichen: Manrope-Leerzeichen ist schmal (Eugen 9.12.)
    else if (!g.uhr || g.alterS < 0) snprintf(t, sizeof t, "%s", T(T_WARTE_KURZ));
    else if (offline) snprintf(t, sizeof t, "%s  %02d:%02d", T(T_OFFLINE), g.okHH, g.okMM);
    else snprintf(t, sizeof t, "%s  %02d:%02d:%02d", T(T_STAND), g.okHH, g.okMM, g.okSS);
    // WLAN-Balken in der Ecke (25 breit, bis x 466), "Stand" links davor
    wlanBalken(L, 466 - 25, yb, rssiStufe(g.wlanRssi), 1, !g.wlanOk);
    L.text(466 - 25 - 8, yb, t, M142, g.demo ? C_SOLAR : offline ? C_WARN : C_MUTED, 2, true);
    knopf(0, 0, 200, 50, K_LOGO);          // dreimal tippen: Demomodus an/aus; im Demomodus einmal: nächste Situation   // 20 % kleiner als die Kopfreihe
  }
  // Sonne am oberen Rand: halbe Scheibe, Strahlen nach unten, wandert zwischen
  // Auf- und Untergang von links nach rechts. Nachts nicht zu sehen.
  void sonne(Leinwand &L, const Lage &g) {
    if (g.sonneF < 0 || g.sonneF > 1) return;
    float cx = AX(14 + 322 * g.sonneF), r = 6 * K;
    float pt[2 * 14];
    for (int i = 0; i < 14; i++) { float w = (float)M_PI * i / 13; pt[2 * i] = cx + r * cosf(w); pt[2 * i + 1] = r * sinf(w); }
    L.vieleck(pt, 14, C_SOLAR);
    static const float STR[5][4] = {{0, 9.7f, 0, 12.5f}, {5.7f, 7.8f, 7.4f, 10.1f}, {-5.7f, 7.8f, -7.4f, 10.1f},
                                    {9.2f, 3.0f, 11.9f, 3.9f}, {-9.2f, 3.0f, -11.9f, 3.9f}};
    for (auto &st : STR) L.linie(cx + st[0] * K, st[1] * K, cx + st[2] * K, st[3] * K, 1.7f * K, C_SOLAR);
  }
  // ---------- Weihnachten (Eugen 13.12.): einmal aufs Haus tippen ----------
  // Tanne als Hintergrund des Flusses, Mütze aufs Haus, Stern statt Sonne. Stern und Lichter
  // funkeln – sie stehen nicht im Seitenbild, sondern werden wie die Striche als kleine
  // Teilbilder über die Seite gelegt (funkeln()).
  void sternMerken(const Lage &g) {
    sternX = (g.sonneF >= 0 && g.sonneF <= 1) ? AX(14 + 322 * g.sonneF) : 240;   // nachts oben in der Mitte
    sternY = 13;
  }
  static const int STERN_W = 56, STERN_H = 38, LICHT_W = 12;
  static int funkelAnz() { return 1 + GLITZER_ANZ; }
  static void funkelRahmen(int i, float sx, float sy, int &x, int &y, int &w, int &h) {
    if (i == 0) { x = (int)sx - STERN_W / 2; y = 0; w = STERN_W; h = STERN_H; }
    else { x = GLITZER[i - 1][0] - LICHT_W / 2; y = GLITZER[i - 1][1] - LICHT_W / 2; w = h = LICHT_W; }
    if (x < 0) x = 0; if (x + w > 480) x = 480 - w;
  }
  // Stern: Größe und Glanz schwanken, 2,4 s je Runde
  static void sternZeichnen(Leinwand &L, uint32_t ms, float sx, float sy) {
    float f = 0.5f + 0.5f * sinf(ms * (2 * (float)M_PI / 2400));
    float ra = 11 + 2.5f * f, ri = ra * 0.42f, l = 15 + 7 * f;
    uint16_t glanz = mische(C_SOLAR, C_BG, 90 + (int)(90 * f));
    L.linie(sx - l, sy, sx + l, sy, 1.2f, glanz);
    L.linie(sx, sy - l, sx, sy + l, 1.2f, glanz);
    float pt[20];
    for (int i = 0; i < 10; i++) {
      float w = -(float)M_PI / 2 + i * (float)M_PI / 5, rr = (i & 1) ? ri : ra;
      pt[2 * i] = sx + rr * cosf(w); pt[2 * i + 1] = sy + rr * sinf(w);
    }
    L.vieleck(pt, 10, C_SOLAR);
    L.scheibe(sx, sy, 2.2f + 1.2f * f, mische(C_TEXT, C_SOLAR, 160));
  }
  // Glitzerpunkt i: ein weißer Blitz, nur an oder aus, ohne Ein- und Ausblenden (Eugen 13.12.: spart Rechenzeit,
  // das Überblenden sieht man am Board ohnehin nicht). Jeder Punkt eigener Takt, an für 220 ms.
  static bool glitzerAn(uint32_t ms, int i) { return (ms + (uint32_t)i * 733u) % (1300u + 97u * (i % 11)) < 220u; }
  static void glitzerPunkt(Leinwand &L, int i) {
    float x = GLITZER[i][0], y = GLITZER[i][1];
    L.scheibe(x, y, 2.2f, C_TEXT);
    L.linie(x - 5, y, x + 5, y, 1.0f, C_TEXT);
    L.linie(x, y - 5, x, y + 5, 1.0f, C_TEXT);
  }
  static void lichtZeichnen(Leinwand &L, uint32_t ms, int i) { if (glitzerAn(ms, i)) glitzerPunkt(L, i); }
  // Teilbild i (0 = Stern, 1.. = Glitzerpunkte) – am Board je Rechteck nur sein Element (spart Rechenzeit)
  static void funkelTeil(Leinwand &L, uint32_t ms, int i, float sx, float sy) {
    if (i == 0) sternZeichnen(L, ms, sx, sy); else lichtZeichnen(L, ms, i - 1);
  }
  // alles auf einmal (App-Vorschau)
  static void funkeln(Leinwand &L, uint32_t ms, float sx, float sy) {
    for (int i = 0; i < funkelAnz(); i++) funkelTeil(L, ms, i, sx, sy);
  }
  void tanne(Leinwand &L) {
    if (tanneMalt) return;                          // erscheint, sobald sie fertig ist
    bool ganz = L.ganz();
    if (!tannePuffer || !ganz) { tanneMalen(L); return; }
    Leinwand T; T.init(tannePuffer, TANNE_X, TANNE_Y, TANNE_W, TANNE_H);
    if (!tanneFertig) { T.fuellen(C_BG); tanneMalen(T); tanneFertig = true; }
    // Die Seite ist an dieser Stelle noch leer (Grund), also ganze Spalten kopieren
    for (int x = TANNE_X * LW_S; x < (TANNE_X + TANNE_W) * LW_S; x++) memcpy(L.an(x, TANNE_Y * LW_S), T.an(x, TANNE_Y * LW_S), TANNE_H * LW_S * 2);
  }
  // Tanne vorab in den Puffer malen (Eugen 13.12.: das erste Einblenden dauerte am Board sehr lange). Seit 21.12.
  // nicht mehr bei jedem Start, sondern im Hintergrund, sobald die Uhr steht und Weihnachtszeit ist.
  void tanneVorbereiten() {
    if (!tannePuffer || tanneFertig) return;
    Leinwand T; T.init(tannePuffer, TANNE_X, TANNE_Y, TANNE_W, TANNE_H);
    T.fuellen(C_BG); tanneMalen(T); tanneFertig = true;
  }
  void tanneMalen(Leinwand &L) {
    const float cx = 240;
    // sechs Etagen; die Unterkante jeder Etage hängt in weichen Bögen durch (Zweige), keine spitzen Zacken
    static const float ET[6][3] = {{58, 128, 46}, {92, 172, 76}, {130, 222, 106}, {170, 276, 136}, {214, 334, 166}, {258, 396, 198}};
    for (int e = 0; e < 6; e++) {
      float yt = ET[e][0], yb = ET[e][1], hw = ET[e][2];
      int boegen = 2 + e / 2, N = 6 * boegen;            // je Bogen sechs Punkte
      float pt[2 * 64]; int n = 0;
      pt[n++] = cx; pt[n++] = yt;
      for (int i = 0; i <= N; i++) {
        float t = (float)i / N, x = cx + hw - 2 * hw * t;
        float u = fmodf(t * boegen, 1.0f);                // Lage im Bogen 0..1
        float y = yb - 7 * sinf((float)M_PI * u);         // Bogen nach oben, Spitzen unten
        pt[n++] = x; pt[n++] = y;
      }
      L.vieleck(pt, n / 2, C_TANNE);
    }
    L.flaeche((int)cx - 20, 392, 40, 44, rgb(0x4A3220));
  }
  // Weihnachtsmütze nach Eugens Vorlage (Bild in muetze.h), über das obere Drittel des Hauskreises gezogen,
  // schief nach rechts. Darf Beschriftung oder Einheit verdecken.
  void muetze(Leinwand &L) {
    int x0 = (int)lroundf(AX(304) * LW_S + MZ_DX), y0 = (int)lroundf(AY(142) * LW_S + MZ_DY);   // beide Randecken auf dem Kreis
    for (int j = 0; j < MZ_H; j++)
      for (int i = 0; i < MZ_W; i++) {
        int d = MZ_DECKUNG[j * MZ_W + i];
        if (d) L.misch(x0 + i, y0 + j, MZ_FARBE[j * MZ_W + i], d + (d >> 7));
      }
  }
  // Mütze im Dezember und am Neujahrstag
  static bool weihnachtszeit(const Lage &g) { return g.monat == 12 || (g.monat == 1 && g.tag == 1); }
  // Reiterleiste wie in der App: Fluss, Zustand, Verlauf, Einstellungen
  void reiter(Leinwand &L) {
    if (!tabs) return;
    const float X = 16, Y = 400, W = 448, H = 68;
    L.karte(X, Y, W, H, 16, C_NAV, C_LINE);
    static const float *IK[4] = {IK_FLUSS, IK_ZUSTAND, IK_VERLAUF, IK_ZAHNRAD};
    static const int TX[4] = {T_TAB_FLUSS, T_ZUSTAND, T_TAB_VERLAUF, T_EINSTELLUNGEN};
    const int n = ohneEinst ? 3 : 4;              // Vollbild rechts in der App: ohne Einstellungen (Eugen 21.12.)
    float bw = (W - 12 - 3 * 6) / 4;              // immer vier Plätze: rechts gleich große Knöpfe, der vierte Platz bleibt leer (Eugen 22.12.)
    for (int i = 0; i < n; i++) {
      float bx = X + 6 + i * (bw + 6);
      bool an = (int)seite == i || (i == 3 && seite == S_EINST);
      if (an) L.rund(bx, Y + 6, bw, H - 12, 12, C_TABON);
      ikone(L, IK[i], bx + bw / 2 - 11, Y + 13, 22 / 24.0f, 2 * 22 / 24.0f, an ? C_BAT : C_MUTED);
      // wie in der App: Punkt oben rechts am Zahnrad, solange ein Update bereitliegt
      if (i == 3 && updDa) { L.scheibe(bx + bw / 2 + 13, Y + 13, 5.5f, C_NAV); L.scheibe(bx + bw / 2 + 13, Y + 13, 4.5f, C_SOLAR); }
      L.text(bx + bw / 2, Y + 54, T(TX[i]), an ? M142 : R135, an ? C_TEXT : C_MUTED, 1);
      knopf(bx, Y, bw + 6, H, K_TAB, i);
    }
  }
  // Knopf „Bild drehen“ (Pfeil + 90°) – 3D-Ständer / fertige Halterung. x, y = links oben
  void drehKnopf(Leinwand &L, float x, float y) {
    const float bw = 80, bh = 30;
    L.rund(x, y, bw, bh, KR, C_CARD2);
    const float cx = x + 21, cy = y + bh / 2, r = 7, a1 = 330 * (float)M_PI / 180;
    L.bogen(cx, cy, r, 2, 50, 330, C_MUTED2);
    float ex = cx + r * sinf(a1), ey = cy - r * cosf(a1), tx = cosf(a1), ty = sinf(a1), nx = -ty, ny = tx;
    float p[6] = {ex - 4.5f * tx + 3.5f * nx, ey - 4.5f * ty + 3.5f * ny, ex + tx, ey + ty, ex - 4.5f * tx - 3.5f * nx, ey - 4.5f * ty - 3.5f * ny};
    L.polylinie(p, 3, 2, C_MUTED2, false);
    L.text(x + 54, y + 21, "90°", R140, C_TEXT, 1);
    knopf(x - 6, y - 10, bw + 12, bh + 20, K_DREHEN);
  }
  // Kleiner Kopf der Unterseiten: Pfeil und Titel sind gemeinsam der Zurück-Knopf
  void kopfZurueck(Leinwand &L, const char *t, bool knopfDa = true) {
    if (knopfDa) {
      ikone(L, IK_ZURUECK, 12, 14, 1.1f, 2.2f, C_MUTED2);
      knopf(4, 4, 46 + Leinwand::breite(t, S220) + 6, 48, K_ZURUECK);
    }
    L.text(46, 38, t, S220, C_TEXT);
  }
  void titel(Leinwand &L, const char *t, const char *unter, bool zurueck) {
    float x = 20;
    if (zurueck) {
      ikone(L, IK_ZURUECK, 14, 16, 1.2f, 2.2f, C_MUTED2);
      x = 48;
      knopf(4, 4, x + Leinwand::breite(t, S220) + 8, 52, K_ZURUECK);   // Pfeil und Wort zusammen (Eugen 6.12.)
    }
    L.text(x, 44, t, S220, C_TEXT);
    if (unter) L.text(20, 66, unter, R135, C_MUTED);
    // Beim ersten Einrichten: Schritt überspringen (z. B. kein 2,4-GHz-WLAN oder
    // Speicher noch nicht da). Fehlendes zeigen die Einstellungen grün an.
    if (einrichtung) {
      float bw = Leinwand::breite(T(T_SPAETER), R150) + 32;
      L.rund(460 - bw, 22, bw, 30, KR, C_CARD2);
      L.text(460 - bw / 2, 43, T(T_SPAETER), R150, C_TEXT, 1);
      knopf(450 - bw, 0, bw + 30, 64, K_SPAETER);
    }
  }
  // Grüne/gelbe Hauptknöpfe immer in S200, 52 px hoch (Eugen 6.12.)
  void taste(Leinwand &L, float x, float y, float w, float h, const char *t, const Schrift &f,
             uint16_t grund, uint16_t farbe, uint8_t id, int arg) {
    L.rund(x, y, w, h, 8, grund);
    if (t && *t) L.text(x + w / 2, y + h / 2 + f.gross / 2.0f, t, f, farbe, 1);
    knopf(x, y, w, h, id, arg);
  }

  // ===================== Fluss =====================
  // ---------- Solareingänge je Speicher (Eugen 20.12.) ----------
  int spAnz(const Lage &g) const { return e->ohneSp() ? 0 : 1 + e->mehrAnz; }
  const Werte &quelle(const Lage &g, int s) const { return spAnz(g) > 1 ? g.einzel[s] : g.w; }
  // Eingänge, die ein Speicher meldet: 0 = technisch keine (AC-Speicher), 4 = noch kein Bericht da
  static bool stummNeu(const Werte &w) { return !w.hat(F_SOC) && !w.hat(F_SOLAR); }
  static int pvZahl(const Werte &w) {
    if (istAnker(w.produkt) || istHa(w.produkt)) return w.hat(F_SOLAR) ? 1 : 0;   // Anker und Home Assistant melden nur die Summe: ein Eingang
    if (stummNeu(w)) return 4;
    int n = 0; for (int i = 0; i < 6; i++) if (w.hat(F_PV1 + i)) n = i + 1;
    return !n && !w.hat(F_SOLAR) ? 0 : n < 2 ? 2 : n;
  }
  bool solarWeg(int s) const { return e->ges(s) & SOLAR_AUS; }
  // Sichtbare Eingänge eines Speichers. Ausgeblendet wird nie echter Ertrag: ab 2 W ist Solar wieder da.
  int pvSicht(const Lage &g, int s) const { const Werte &w = quelle(g, s); return (solarWeg(s) && w.n(F_SOLAR) <= 2) || (stummNeu(w) && spAnz(g) > 1) ? 0 : pvZahl(w); }
  int pvAlle(const Lage &g) const { int n = 0; for (int s = 0; s < spAnz(g); s++) n += pvSicht(g, s); return n; }
  static const int PV_EINZELN = 4;        // mehr Eingänge: ungeteilter Ring, nur die Summe (Eugen 20.12.)
  // Nummer des ersten Eingangs eines Speichers, wie im Fluss. Steht dort nur die Summe, zählt jeder Speicher für sich.
  int pvAb(const Lage &g, int s) const {
    if (pvAlle(g) > PV_EINZELN) return 1;
    int n = 1; for (int i = 0; i < s; i++) n += pvSicht(g, i); return n;
  }
  int wpVon(int s, int k) const { return e->wp(s)[k < 4 ? k : 3]; }
  // Mit 0 Wp eingetragen = nicht belegt (André, Eugen 22.12.): fehlt im Fluss, die anderen behalten ihre Nummer.
  // Kommt dort doch Leistung an, erscheint er; sind alle 0, wird nichts ausgeblendet.
  bool pvLeer(const Lage &g, int s, int i) const { return !wpVon(s, i) && !(quelle(g, s).n(F_PV1 + i) > 2); }
  // Leistung eines Eingangs, NAN = unbekannt. Unter etwa 10 W je Eingang kommt nur die Summe
  // (Patrizia, 29.12.: 22 W an drei Eingängen): Ist genau ein Eingang belegt, muss sie von dort kommen.
  float pvWatt(const Lage &g, int s, int i) const {
    const Werte &w = quelle(g, s); const int z = pvZahl(w);
    if (!w.da || !w.hat(F_PV1 + i)) return NAN;
    float sum = 0; int belegt = 0;
    for (int k = 0; k < z; k++) { sum += w.n(F_PV1 + k); belegt += wpVon(s, k) > 0; }
    if (sum != 0 || w.n(F_SOLAR) <= 2) return w.f[F_PV1 + i];
    return belegt == 1 && wpVon(s, i) > 0 ? w.f[F_SOLAR] : NAN;
  }
  int pvBelegt(const Lage &g) const {
    int n = 0; for (int s = 0; s < spAnz(g); s++) for (int i = 0; i < pvSicht(g, s); i++) n += !pvLeer(g, s, i);
    return n;
  }
  int shAnz(const Lage &g) const { return e->shAnz; }
  // Fronius, SMA, Huawei und Fox schlafen nachts und antworten dann oft gar nicht: im Dunkeln gilt Schweigen als 0 W, sonst bliebe das Haus die ganze Nacht „–“
  float shWert(const Lage &g, int i) const {
    if (!isnan(g.shW[i]) || (strcmp(e->sh[i].name, FRO_NAME) && strcmp(e->sh[i].name, SMA_NAME) && strcmp(e->sh[i].name, HUA_NAME) && strcmp(e->sh[i].name, FXW_NAME)) || !g.uhr) return g.shW[i];
    const bool dunkel = g.sonneF < 0 ? g.hh < 9 || g.hh >= 16 : g.sonneF < 0.08f || g.sonneF > 0.92f;
    return dunkel ? 0 : NAN;
  }
  // Solarleistung an allen gewählten Shellys; schweigende zählen nicht
  float extra(const Lage &g) const { float s = 0; for (int i = 0; i < shAnz(g); i++) { float w = shWert(g, i); if (!isnan(w)) s += w; } return s; }
  bool shStumm(const Lage &g) const { for (int i = 0; i < shAnz(g); i++) if (isnan(shWert(g, i))) return true; return false; }   // ein gewählter Shelly antwortet nicht
  // Rechnung fürs Diagramm, pvWp[] = Modulleistung zu pv[]; pvAnz 1 = nur die Summe. pvSh = Zahl der Shellys am Ende von pv[].
  // Ihr Ertrag zählt zum Solarkreis dazu (Eugen 20.12.), f.solar ist dann die ganze Sonne.
  // Anteil des Solarstroms, der gerade im Haus bleibt, in %; -1 = keine Sonne oder nicht bekannt (Zähler oder Solarquelle schweigt)
  int eigenProzent(const Lage &g, float solar) const {
    if (isnan(g.zaehler) || solar <= 2 || shStumm(g)) return -1;
    return (int)lroundf(100 * klemm((solar - fmaxf(0, -g.zaehler)) / solar, 0, 1));
  }
  Fluss flussVon(const Lage &g, float *pvWp) const {
    Fluss f = rechneFluss(g.w);
    int sh = shAnz(g), alle = pvAlle(g), bel = pvBelegt(g), np = bel && alle <= PV_EINZELN ? bel : alle, n = np + sh, k = 0;
    const bool weg = np < alle;                       // unbelegte Eingänge auslassen
    if (!g.w.da || (f.ohnePv && !sh)) return f;
    if (!n && f.solar <= 2) { f.ohnePv = true; f.pvAnz = 0; return f; }
    bool rest = !np && f.solar > 2;                    // Ertrag, aber kein Eingang dazu: dann auch mit Shelly nur die Summe
    f.ohnePv = false; f.solar += extra(g);
    if (!n || n > PV_EINZELN || (n == 1 && sh) || rest) {
      f.pvAnz = 1; pvWp[0] = 0;
      for (int s = 0; s < spAnz(g); s++) for (int i = 0; i < pvSicht(g, s); i++) pvWp[0] += wpVon(s, i);
      for (int i = 0; i < sh; i++) pvWp[0] += e->sh[i].wp;
      return f;
    }
    for (int s = 0; s < spAnz(g); s++) {
      const int m = pvSicht(g, s);
      for (int i = 0; i < m; i++) { if (weg && pvLeer(g, s, i)) continue; f.pvNr[k] = pvAb(g, s) + i; f.pv[k] = pvWatt(g, s, i); pvWp[k++] = wpVon(s, i); }
    }
    for (int i = 0; i < sh; i++, k++) { f.pv[k] = shWert(g, i); pvWp[k] = e->sh[i].wp; }
    f.pvAnz = n; return f;
  }
  // Dachanlage ohne Messung (Igbert, Frank; Eugen 23.12.): Lädt ein AC-Speicher aus dem Hausnetz und geht trotzdem Strom hinaus,
  // liefert sie mindestens Netzladen + Einspeisung − Abgabe. Nur anzeigen, nie im Verlauf buchen.
  float fremdRoh = 0, fremdVor = 0; int fremdSeit = -1, fremdNeu = 0;
  void fremdPruefen(const Lage &g, const Fluss &f) {
    if (g.demo) return;
    float roh = 0;
    const bool tag = g.sonneF >= 0 || (g.uhr && g.hh >= 9 && g.hh < 16);          // nachts speist etwas anderes ein, etwa ein nicht gewählter Speicher
    if (f.ohnePv && !solarWeg(0) && !isnan(g.zaehler) && g.alterS >= 0 && g.alterS <= g.altAb && g.spDa >= 1 + e->mehrAnz && tag) roh = f.grid - f.home - g.zaehler;
    if (roh <= 20) roh = 0;                                                       // Zeitversatz zwischen Speicher und Zähler
    const int jetzt = g.hh * 3600 + g.mm * 60 + g.ss;
    if (roh != fremdRoh) { fremdVor = fremdRoh; fremdRoh = roh; fremdNeu = jetzt; }
    else if (jetzt - fremdNeu >= 8 || jetzt < fremdNeu) fremdVor = roh;           // hält an: gilt
    if (roh <= 0) fremdSeit = -1; else if (fremdSeit < 0 || jetzt < fremdSeit) fremdSeit = jetzt;
    // Erst nach 30 s Überschuss merken, sonst täuscht ein kurzer Lastwechsel eine Anlage vor. Ab dann bleibt der Solarkreis stehen.
    if (roh >= 50 && jetzt - fremdSeit >= 30 && !(e->gesetzt & FREMD_PV)) { e->gesetzt |= FREMD_PV; wuensche |= W_SICHERN; }
  }
  // Mindestwert, NAN = gerade kein Überschuss. Der kleinere der letzten beiden Werte, damit ein einzelner Sprung nicht durchschlägt
  float fremdWert(const Lage &g) const {
    if (fremdRoh <= 0 || fremdSeit < 0 || g.hh * 3600 + g.mm * 60 + g.ss - fremdSeit < 10) return NAN;
    return fremdVor > 0 ? fminf(fremdRoh, fremdVor) : fremdRoh;
  }
  // Kasten der Sprechblasen, dunkelgrau mit Rand: Weiß war am Display zu grell (Eugen 31.12.). x = Spitze, unten oder oben am Kasten
  static void blasenKasten(Leinwand &L, float x0, float y0, float b, float h, float x, bool spitzeUnten) {
    static const uint16_t GRUND = rgb(0x2A313C), RAND = rgb(0x5A6474);
    L.karte(x0, y0, b, h, 11, GRUND, RAND);
    for (int i = 0; i < 9; i++) { const int px = (int)x - 8 + i, py = spitzeUnten ? (int)(y0 + h) - 1 + i : (int)y0 - i, pb = 17 - 2 * i;
      L.flaeche(px, py, pb, 1, GRUND); if (i) { L.flaeche(px, py, 1, 1, RAND); L.flaeche(px + pb - 1, py, 1, 1, RAND); } }
  }
  // Erklärung zu einem Wort (Eugen 31.12.): Punkte darunter heißen „antippen erklärt es“, ein Pfeil dagegen „hier geht es weiter“.
  // x0/x1 = Wort, y = Grundlinie, dazu die Tippfläche. Gezeichnet wird die Blase am Ende von zeichne(), nur wenn das Wort noch dasteht.
  // TIPP_FREI: nur von Eugen freigegebene Texte erscheinen (31.12.), Bit = Nummer; ohne Freigabe weder Punkte noch Tippfläche
#ifndef TIPP_FREI
#define TIPP_FREI 7   // frei: 0 Solar (31.12., 21:56), 1 Nutzbar (21:58, Text von Eugen), 2 Umwandlungsverlust (22:02)
#endif
  static const uint32_t TIPP_MS = 3000;
  int tippNr = -1; float tippX = 0, tippY = 0; bool tippDa = false;      // tippNr = 0 … T_WAS_EIGEN - T_WAS_SOLAR, -1 = keine
  void erklaert(Leinwand &L, float x0, float x1, float y, int nr, float kx, float ky, float kw, float kh) {
    if (!((TIPP_FREI) >> nr & 1)) return;
    for (float x = x0; x + 2 <= x1; x += 4.5f) L.flaeche((int)x, (int)y + 5, 2, 1, C_DIM);
    knopf(kx, ky, kw, kh, K_TIPP, nr);
    if (nr == tippNr && !tippDa) { tippDa = true; tippX = (x0 + x1) / 2; tippY = y; }
  }
  static int tippFuer(const char *wort) {
    return wort == T(T_NUTZBAR) ? 1 : wort == T(T_VERLUST) ? 2 : wort == T(T_MAX_ABGABE) ? 3 : wort == T(T_AUSGANGSLIMIT) ? 4
         : wort == T(T_WIRKUNG) ? 5 : wort == T(T_EIGENVERBRAUCH) ? 6 : -1;
  }
  void tippBlase(Leinwand &L) {
    const char *t = T(T_WAS_SOLAR + tippNr); float b = fminf(290, Leinwand::breite(t, R140) + 26);
    const float hz = umbruch(L, 0, 0, b - 24, t, R140, C_TEXT, false);
    while (b > 90 && umbruch(L, 0, 0, b - 28, t, R140, C_TEXT, false) <= hz) b -= 4;   // so schmal wie bei gleicher Zeilenzahl möglich: Zeilen etwa gleich lang (Eugen 31.12.)
    const float h = hz + R140.asc + R140.desc + 18, x0 = fmaxf(8, fminf(472 - b, tippX - b / 2));
    const bool drueber = tippY - 26 - h >= 8; const float y0 = drueber ? tippY - 26 - h : tippY + 17;
    blasenKasten(L, x0, y0, b, h, fmaxf(x0 + 20, fminf(x0 + b - 20, tippX)), drueber);
    umbruch(L, x0 + 12, y0 + 10 + R140.asc, b - 24, t, R140, C_TEXT);
  }
  // Sprechblase über dem Börsenpreis: was die Zahl ist und woher sie kommt (CC BY 4.0 verlangt die Quelle). yu = Spitze
  // breit: ohne Solarkreis rückt alles nach oben, dafür ist rechts Platz
  void preisBlase(Leinwand &L, float x, float yu, bool breit) {
    const float b = breit ? 340 : 188, x0 = 8, klein = R120.asc + R120.desc + 3;
    const float h1 = umbruch(L, 0, 0, b - 22, T(T_PREIS_WAS), R135, C_TEXT, false) + R135.asc + R135.desc + 4, h = h1 + klein * (breit ? 1 : 2) + 13, y0 = yu - 8 - h;
    blasenKasten(L, x0, y0, b, h, x, true);
    umbruch(L, x0 + 11, y0 + 8 + R135.asc, b - 22, T(T_PREIS_WAS), R135, C_TEXT);
    L.text(x0 + 11, y0 + 9 + h1 + R120.asc, breit ? "Energy-Charts, SMARD.de · CC BY 4.0" : "Energy-Charts, SMARD.de", R120, C_MUTED2);
    if (!breit) L.text(x0 + 11, y0 + 9 + h1 + klein + R120.asc, "CC BY 4.0", R120, C_MUTED2);
  }
  void fluss(Leinwand &L, const Lage &g) {
    const Werte &w = g.w;
    float pvWp[6] = {}; Fluss f = flussVon(g, pvWp);
    fremdPruefen(g, f);
    const bool fremd = f.ohnePv && w.da && !g.demo && (e->gesetzt & FREMD_PV) && !solarWeg(0) && !isnan(g.zaehler);
    const float fremdMin = fremd ? fremdWert(g) : NAN;
    if (fremd) { f.ohnePv = false; f.pvAnz = 1; }
    const float solarW = fremd ? (isnan(fremdMin) ? 0 : fremdMin) : f.solar;      // für Zahl, Farbe und Striche
    char b[48];
    if (weihnacht == 1 && weihnachtszeit(g)) tanne(L);
    kopf(L, g);
    struct Versatz { ~Versatz() { FLUSS_DY = 0; } } versatz;           // Kopfzeile bleibt, alles darunter mittig
    const bool ohneSp = e->ohneSp();                                   // nur PV, Netz und Haus: der Akkukreis fehlt, der Rest sitzt mittig
    FLUSS_DY = f.ohnePv && w.da ? -55 : ohneSp && w.da ? 30 : 0;
    drahtAnz = 0;
    if (!w.da) {
      const bool haHilfe = !strcmp(e->ip, "ha") && g.haStand < 2 && g.alterS < 0;      // sagt, was noch zu tun ist
      if (haHilfe) { L.text(240, 170, "Home Assistant", S200, C_TEXT, 1); umbruch(L, 50, 212, 380, T(g.haStand ? T_HA_APP : T_HA_DAZU), R160, C_MUTED2); }
      else L.text(240, 250, T(g.alterS < 0 ? T_WARTE : T_KEINE_DATEN), R180, C_MUTED, 1);
      reiter(L);
      return;
    }
    // Mit Zähler wie in der App: Haus = Abgabe + Zähler − Netzladen
    bool zl = !isnan(g.zaehler);
    // Zweite Anlage am Shelly: speist ins Hausnetz. Lädt der Speicher über AC, kommt das zuerst von ihr.
    float xs = extra(g), xAkku = fminf(xs, f.grid), xRest = xs - xAkku, netzAkku = f.grid - xAkku, eigenSolar = f.solar - xs;
    float bezug = zl ? fmaxf(0, g.zaehler) : netzAkku, einsp = zl ? fmaxf(0, -g.zaehler) : 0;
    float hausZahl = zl ? hausVerbrauch(f.home, g.zaehler, f.grid, xs) : f.home + xRest;   // NAN = unbekannt
    bool stumm = shStumm(g); if ((stumm && zl) || (ohneSp && !zl)) hausZahl = NAN;   // ohne seinen Ertrag wäre die Zahl falsch, ohne Speicher auch ohne Zähler
    float hausW = isnan(hausZahl) ? 0 : hausZahl;                              // für Leitung und Striche
    float netzW = zl ? fmaxf(bezug, einsp) : netzAkku;
    // Leitungen (Grund)
    // Leitungen nur leicht nach Leistung: 2,5 in Ruhe bis 4 ab 800 W (wie die App)
    auto dicke = [](float watt) { return (2.5f + 1.5f * klemm(watt / 800, 0, 1)) * K; };
    auto grundLinie = [&](float x0, float y0, float x1, float y1, float watt) {
      L.linie(AX(x0), AY(y0), AX(x1), AY(y1), dicke(watt), C_LINE);
    };
    if (!f.ohnePv) grundLinie(175, 70, 175, 122, solarW);
    grundLinie(72, 142, 125, 142, netzW); grundLinie(225, 142, 278, 142, hausW); if (!ohneSp) grundLinie(175, 162, 175, 220, f.batW);
    // Off-Grid bei mehreren Speichern: Abgabe und Einspeisung getrennt für Kreis und Werte. Die Linie folgt der Differenz (offW):
    // gelb zum Speicher, wenn mehr hereinkommt, sonst grün zur Dose. Zwei Linien wollte Eugen nicht (28.12.)
    float offAb = 0, offZu = 0;
    if (f.offW < 0) offZu = -f.offW; else offAb = f.offW;
    if (e->mehrAnz) { offAb = offZu = 0; for (int i = 0; i <= e->mehrAnz && i < SP_MAX; i++) if (g.einzel[i].da) { const float w = g.einzel[i].n(F_OFFPOWER); if (w < -2) offZu -= w; else if (w > 2) offAb += w; } }   // je Dose bis 2 W: nichts los
    const float offNetto = offAb - offZu;
    const bool offBeides = offAb > 2 && offZu > 2;
    if (f.hatOff) grundLinie(144, 248, 66, 248, fabsf(offNetto));

    // Solar
    if (!f.ohnePv) {
      // 8 tiefer als die Kopfreihe: Abstand zum Kreis wie bei Netz und Haus (30.11.)
      L.text(AX(175), AY(-29), T(T_SOLAR), R165, C_SOLAR, 1);   // Überschriften in der Farbe ihres Kreises, alles Kleinere grau (Eugen 26.12.)
      if (fremd && solarW > 0) { snprintf(b, sizeof b, "> %d %s", (int)lroundf(solarW), eW()); L.text(AX(175), AY(-4), b, S261, C_SOLAR, 1, true); }   // mindestens so viel
      else { fmtW(b, sizeof b, fremd || (stumm && f.solar <= 2) ? NAN : f.solar); wertFest(L, AX(175), AY(-4), b, S261, solarW > 2 ? C_SOLAR : C_MUTED, true); }   // Zahl in Knotenfarbe
      L.scheibe(AX(175), AY(42), 30.5f * K, C_SOLARBG);
      int n = f.pvAnz; float gap = n == 2 ? 12 : 10;
      // Leserichtung (Forum, Eugen 20.12.): PV1 oben links, PV2 rechts, PV3 unten links, PV4 unten rechts. Gleich PV_PLATZ in der App
      static const uint8_t PLATZ[5][4] = {{0}, {0}, {1, 0}, {2, 0, 1}, {3, 0, 2, 1}};
      for (int i = 0; i < n; i++) {
        int pl = n <= 4 ? PLATZ[n][i] : i;                       // Abschnitt im Ring, im Uhrzeigersinn ab oben
        float a0 = n == 1 ? 0 : pl * 360.0f / n + gap / 2, a1 = n == 1 ? 360 : (pl + 1) * 360.0f / n - gap / 2;
        L.bogen(AX(175), AY(42), 28 * K, 5 * K, a0, a1, C_SOLARLN);
        float pk = pvWp[i];
        float v = n == 1 ? f.solar : isnan(f.pv[i]) ? 0 : f.pv[i];
        float q = klemm(v / fmaxf(25, pk), 0, 1);
        if (q > 0.012f) L.bogen(AX(175), AY(42), 28 * K, 5 * K, a0, a0 + q * (a1 - a0), C_SOLAR);
      }
      ikone(L, IK_SOLAR, AX(160), AY(27), 1.25f * K, 1.6f * 1.25f * K, C_SOLAR);
      // Solarkreis antippen: Einzelwerte je Speicher und Eingang (Patrizia, Eugen 25.12.). Nicht im rechten Vollbild und nicht
      // bei der Dachanlage ohne Messung, dort gibt es keine
      if (!fremd) knopf((int)AX(175) - 50, (int)AY(42) - 46, 100, 92, K_MODULE);
      // Beschriftung der Eingänge wie PV_POS / pvStellen() in der App
      for (int i = 0; n > 1 && i < n; i++) {
        float x, y; int anker;
        static const float P2[2][3] = {{137, 46, 2}, {213, 46, 0}};
        static const float P4[4][3] = {{137, 22, 2}, {213, 22, 0}, {137, 70, 2}, {213, 70, 0}};
        if (n == 2) { x = P2[i][0]; y = P2[i][1]; anker = (int)P2[i][2]; }
        else if (n == 4) { x = P4[i][0]; y = P4[i][1]; anker = (int)P4[i][2]; }
        else if (n == 3) { static const float P3[3][3] = {{137, 46, 2}, {213, 30, 0}, {208, 80, 0}}; x = P3[i][0]; y = P3[i][1]; anker = (int)P3[i][2]; }
        else {
          float mitte = (i + 0.5f) * 360 / n, wi = (mitte - 90) * (float)M_PI / 180;
          x = roundf(175 + 44 * cosf(wi)); y = roundf(42 + 44 * sinf(wi) + 4);
          anker = fabsf(cosf(wi)) <= 0.05f ? 1 : cosf(wi) > 0.05f ? 0 : 2;
        }
        char z[16]; fmtW(z, sizeof z, f.pv[i]);
        if (!f.pvNr[i]) {
          const int k = i - (n - shAnz(g)); char nm[32]; snprintf(nm, sizeof nm, "%s", shKurz(k >= 0 ? e->sh[k].name : nullptr));
          const float platz = anker == 1 ? 200 : anker == 2 ? AX(x) - 8 : 472 - AX(x);
          // zu langer eigener Name: hinten kürzen. Gemessen mit vier Stellen, sonst spränge er beim Wechsel der Wattzahl
          int l = strlen(nm); const char *punkte = ""; char mass[48]; const char *zm = !isnan(f.pv[i]) && f.pv[i] > 9999 ? z : "0000 W";
          for (;;) {
            snprintf(mass, sizeof mass, "%s%s \xC2\xB7 %s", nm, punkte, zm);
            if (l < 2 || Leinwand::breite(mass, M171) <= platz) break;
            do l--; while (l > 1 && (nm[l] & 0xC0) == 0x80);             // ganze Zeichen
            while (l > 1 && nm[l - 1] == ' ') l--;
            nm[l] = 0; punkte = "\xE2\x80\xA6";
          }
          snprintf(b, sizeof b, "%s%s \xC2\xB7 %s", nm, punkte, z);
        }
        else snprintf(b, sizeof b, "PV%d \xC2\xB7 %s", f.pvNr[i], z);
        L.text(AX(x), AY(y), b, M171, C_MUTED2, anker);
      }
    }
    // Mitte: der Speicher als Karte mit Modellname und WLAN-Balken. Gibt es
    // etwas zu melden, steht der Hinweis statt der zweiten Namenszeile.
    if (ohneSp) {                                                       // statt des Speichers: wie viel vom Solarstrom gerade im Haus bleibt
      L.karte(AX(125), AY(122), 100 * K, 40 * K, 9 * K, C_CARD2, C_LINE3);
      const int q = eigenProzent(g, f.solar); char p[12];
      if (q >= 0) snprintf(p, sizeof p, "%d%%", q); else snprintf(p, sizeof p, "–");
      L.text(AX(175), AY(138), T(T_EIGEN_ANTEIL), Leinwand::breite(T(T_EIGEN_ANTEIL), R140) <= 100 * K - 12 ? R140 : R135, C_MUTED, 1);
      L.text(AX(175), AY(155.5f), p, S180, q >= 0 ? C_SOLAR : C_MUTED, 1, true);
    } else {
      L.karte(AX(125), AY(122), 100 * K, 40 * K, 9 * K, C_CARD2, C_LINE3);
      char name[40]; produktName(w.produkt[0] ? w.produkt : e->produkt, name, sizeof name);
      if (!strncmp(name, "Anker Solarbank ", 16)) memmove(name, name + 6, strlen(name + 6) + 1);   // „Solarbank“ über „Max AC“, sonst zu breit
      const bool ohneWlan = istModbusSp(w.produkt) && !w.hat(F_RSSI) && !e->mehrAnz;                   // Anker nennt keinen WLAN-Pegel
      const float nx = AX(ohneWlan ? 175 : 167);
      char *rest = strchr(name, ' ');
      if (rest) *rest++ = 0;
      // Mehrere Speicher: statt des Modells ihre Zahl; fehlt einer, steht das vor jedem anderen Hinweis
      char mz[32]; int soll = 1 + e->mehrAnz; bool fehlt = soll > 1 && g.spDa < soll;
      if (soll > 1) { if (fehlt) snprintf(mz, sizeof mz, T(T_N_VON_M), g.spDa, soll); else snprintf(mz, sizeof mz, T(T_N_SPEICHER), soll); rest = mz; }
      float tpk = tempC(w.pk[P_MAXTEMP]);
      int hinweis = (w.n(F_ISERR) || (w.n(F_FAULT) >= SCHWELLE_FAULTLEVELSTOERUNGAB && !akkuLos(w))) ? T_DEV_ERR
                  : w.n(F_HEAT) ? T_DEV_HEAT : (!isnan(tpk) && tpk < 0) ? T_DEV_COLD
                  : w.n(F_DERATE) ? T_DEV_DERATE : -1;
      L.text(nx, AY(139), name, S150, C_TEXT, 1);
      // Zu lang für die Lage neben dem WLAN-Pegel („Мощность снижена“): mitten in den Kasten, notfalls kleiner (Eugens Foto 31.12.)
      auto zeile2 = [&](const char *t, uint16_t farbe) {
        const bool lang = L.breite(t, R140) > 2 * (nx - AX(125) - 6);
        L.text(lang ? AX(175) : nx, AY(154), t, L.breite(t, R140) > 100 * K - 10 ? R135 : R140, farbe, 1);
      };
      if (fehlt) zeile2(mz, C_WARN);
      else if (hinweis >= 0) zeile2(T(hinweis), C_TEXT);
      else if (rest) L.text(nx, AY(154), rest, R140, C_MUTED, 1);
      if (!ohneWlan) wlanBalken(L, AX(204), AY(141.1f), rssiStufe((int)w.n(F_RSSI)), 0.8f, false);
    }
    // Ringe: nur der Akku zeigt einen Füllstand (Ladestand), Netz und Haus nicht
    auto knoten = [&](float cx, float cy, float r, uint16_t bg, uint16_t ln, uint16_t farbe, float q) {
      L.scheibe(AX(cx), AY(cy), r * K, bg);
      L.ring(AX(cx), AY(cy), r * K, 5 * K, ln);
      q = klemm(q, 0, 1);
      if (q > 0.004f) L.bogen(AX(cx), AY(cy), r * K, 5 * K, 0, q * 360, farbe);
    };
    knoten(46, 142, 26, C_GRIDBG, C_GRIDLN, C_GRID, 0);   // kein Füllstand: das Netz hat keine Obergrenze (27.11.)
    ikone(L, IK_MAST, 0, AY(0), K, 2 * K, C_GRID);
    if (g.preisGeht) knopf((int)AX(46) - 50, (int)AY(142) - 46, 100, 92, K_PREIS);
    // Lange Beschriftungen (fr. Soutirage réseau) nicht über den Bildrand schieben (12.12.)
    auto knotenText = [&](float cx, const char *t) {
      float w = Leinwand::breite(t, R165);
      L.text(klemm(AX(cx), 6 + w / 2, 474 - w / 2), AY(102), t, R165, cx < 175 ? C_GRID : C_TEXT, 1);
    };
    if (g.preisGeht && g.preisAn) {                              // aktueller Börsenpreis über der Überschrift
      char ct[24], z[16]; if (isnan(g.preis)) snprintf(ct, sizeof ct, "– ct"); else { fmtKomma(z, sizeof z, g.preis, 1); snprintf(ct, sizeof ct, "%s ct", z); }
      L.text(AX(46), AY(102) - 23, ct, S160, C_TEXT, 1, true);
    }
    knotenText(46, T(zl ? (einsp > 2 ? T_EINSPEISUNG : bezug > 2 ? T_NETZBEZUG : T_NETZ) : netzAkku > 2 ? T_NETZ_AKKU : T_NETZ));
    fmtW(b, sizeof b, netzW);
    wertFest(L, AX(46), AY(192), b, S261, netzW > 2 ? C_GRID : C_MUTED, true);   // so groß wie Solar/Akku (13.12.)

    knoten(304, 142, 26, C_HOMEBG, C_HOMELN, C_HOME, 0);   // kein Füllstand: das Haus hat keine Obergrenze (27.11.)
    ikone(L, IK_HAUS, AX(289), AY(127), 1.25f * K, 1.6f * 1.25f * K, C_HOME);
    if (weihnachtszeit(g)) {
      knopf((int)AX(304) - 40, (int)AY(142) - 52, 80, 92, K_HAUS);   // Haus antippen: Mütze -> Tanne -> nichts -> Mütze
    }
    knotenText(304, T(hausW > 2 ? T_INS_HAUS : T_HAUS));   // ruht: nur "Haus"
    fmtW(b, sizeof b, hausZahl);
    wertFest(L, AX(304), AY(192), b, S261, C_TEXT, true);
    if (weihnachtszeit(g) && weihnacht != 2) muetze(L);   // zuletzt: darf Beschriftung verdecken

    // Off-Grid-Dose
    if (f.hatOff) {
      L.scheibe(AX(40), AY(248), 22 * K, C_HOMEBG);
      // Füllstand: die Dose hat eine echte Grenze, 1000 W Dauerleistung (Datenblatt 800 Pro)
      // Negativ: ein Wechselrichter an der Dose speist ein (André, 24.12.)
      // Mehrere Speicher mit Dose (Eugen 28.12.): je Dose ein Stück vom Kreis, oben beginnend im Uhrzeigersinn wie die Speicher in „Zustand“.
      // Weiß = gibt Strom ab, gelb = hier kommt Strom herein, dunkler Grund = Dose aus
      const Werte *dose[SP_MAX]; int dn = 0; const float ab = offAb, zu = offZu;
      for (int i = 0; e->mehrAnz && i <= e->mehrAnz && i < SP_MAX; i++) { const Werte &x = g.einzel[i]; if (x.da && (x.hat(F_OFFPOWER) || x.hat(F_OFFMODE))) dose[dn++] = &x; }
      auto stueck = [&](float von, float bis, float w) {
        const float q = klemm(fabsf(w) / OFFGRID_MAX_W, 0, 1);
        if (fabsf(w) > 2) L.bogen(AX(40), AY(248), 22 * K, 5 * K, von, von + fmaxf(0.5f, q * (bis - von)), w < 0 ? C_SOLAR : C_HOME);
      };
      if (dn < 2) { L.ring(AX(40), AY(248), 22 * K, 5 * K, C_HOMELN); stueck(0, 360, f.offW); }
      else for (int i = 0; i < dn; i++) {
        const float von = 360.0f / dn * i + 12, bis = 360.0f / dn * (i + 1) - 12, w = dose[i]->n(F_OFFPOWER);
        L.bogen(AX(40), AY(248), 22 * K, 5 * K, von, bis, w == 0 && dose[i]->n(F_OFFMODE) == 2 ? C_LINE : C_HOMELN);
        stueck(von, bis, w);
      }
      ikone(L, IK_DOSE, AX(29), AY(237), K, 2 * K, C_HOME);
      L.text(AX(70), AY(234), T(T_OFFGRID), R165, C_TEXT);
      if (offBeides) {                                                    // beides zugleich: zwei Werte statt der Differenz
        fmtW(b, sizeof b, ab); wertFest(L, AX(70), AY(266), b, S180, C_TEXT, false);
        fmtW(b, sizeof b, zu); wertFest(L, AX(70), AY(283), b, S180, C_SOLAR, false);
      } else {
        const bool speist = zu > 2;
        // bis 2 W passiert nichts: „bereit“ oder „aus“ statt einer Zahl (Eugen 28.12.), als Wort so klein wie die Beschriftung (Eugen 29.12.)
        if (ab > 2 || speist) { fmtW(b, sizeof b, speist ? zu : ab); wertFest(L, AX(70), AY(270), b, S233, speist ? C_SOLAR : C_TEXT, false); }
        else L.text(AX(70), AY(266), T(f.offBereit ? T_BEREIT : T_AUS), R165, C_MUTED);
      }
    }
    if (!ohneSp && akkuLos(w)) {                                       // SolarFlow 800 ohne Akku: kein Ladestand, keine Restzeit
      knoten(175, 248, 28, C_BATBG, C_BATLN, C_BAT, 0);
      L.text(AX(175), AY(254), "–", B219, C_MUTED, 1, true);
      L.text(AX(216), AY(252), T(T_OHNE_AKKU), R165, C_MUTED);
    } else if (!ohneSp) {
      // Akku
      knoten(175, 248, 28, C_BATBG, C_BATLN, C_BAT, f.soc / 100);
      snprintf(b, sizeof b, "%d%%", (int)f.soc);
      L.text(AX(175), AY(254), b, B219, C_BAT, 1, true);
      auto marke = [&](float proz, uint16_t c) {
        if (proz <= 0.5f || proz >= 99.5f) return;
        float wi = (-90 + proz * 3.6f) * (float)M_PI / 180;
        L.linie(AX(175 + 24 * cosf(wi)), AY(248 + 24 * sinf(wi)), AX(175 + 32 * cosf(wi)), AY(248 + 32 * sinf(wi)), 2.5f * K, c);
      };
      if (!istModbusSp(w.produkt) || w.hat(F_MINSOC)) { marke(f.minSoc, C_LIMLO); marke(f.maxSoc, C_LIMHI); }   // Anker nennt keine Grenzen
      // Heizung an: drei Wellen links oben am Akkukreis
      if (w.n(F_HEAT)) ikone(L, IK_HEIZ, AX(136), AY(209), 0.7f * K, 1.8f * K, C_HEAT);
      // Nur „Akku“: Ob er lädt oder entlädt, zeigen die laufenden Striche; als Text steht es unter „Zustand“ (Eugen 26.12.)
      L.text(AX(216), AY(217), T(w.n(F_SOCSTATUS) == 1 ? T_AKKU_KALIB : T_AKKU), R165, w.n(F_SOCSTATUS) == 1 ? C_SOLAR : C_BAT);
      fmtW(b, sizeof b, f.batW); wertFest(L, AX(216), AY(238.5f), b, S261, f.batW > 2 ? C_BAT : C_MUTED, false);
      // Unter der Akkuleistung: was gespeichert ist, darunter beim Laden und Entladen, wie lange noch (Jens, 23.12.: beides zugleich
      // sehen). Die Zeilen liegen immer an derselben Stelle, damit beim Wechsel nichts springt.
      int cap = kapazitaet(w, g);
      char unten[64] = "", voll[64], kw[16];
      fmtKomma(kw, sizeof kw, cap * f.soc / 100 / 1000, 2);
      snprintf(voll, sizeof voll, T(T_GESPEICHERT_FMT), kw);
      // Zendures remainOutTime zählt bis 0 % statt bis zur Entladegrenze (Berichte von André und Alexander, 26.12.). Deshalb auch bei
      // einem einzelnen Speicher selbst rechnen; bei mehreren hat es fasseZusammen() schon getan. An der Grenze steht keine Zeit mehr.
      if (spAnz(g) == 1 && f.entladen > 0 && cap && w.hat(F_MINSOC)) {
        float min = cap * (f.soc - f.minSoc) / 100 / f.entladen * 60;
        f.restMin = min >= 1 ? (int)min : -1;
      }
      if (f.restMin >= 2880) f.restMin = -1;   // über 48 h sagt nichts mehr, wie bei „voll in“
      if (f.restMin >= 0) zeitText(unten, sizeof unten, f.restMin, T_NOCH_HM, T_NOCH_M);
      else if (f.laden > 0 && cap && f.soc < f.maxSoc) {
        float min = cap * (f.maxSoc - f.soc) / 100 / f.laden * 60;
        if (min < 2880) zeitText(unten, sizeof unten, (int)min, T_VOLL_HM, T_VOLL_M);
        // Kurz vor voll stimmt der Ladestand von Zendure oft nicht mehr: dann die höchste Zelle statt einer Restzeit (André, 21.12.)
        // höchste Zelle aller Module, bei mehreren Speichern aus jedem einzelnen (fmaxf übergeht fehlende Werte)
        auto hoechste = [](const Werte &x, float m) { m = fmaxf(m, x.pk[P_MAXVOL]); for (int i = 0; i < x.packs && i < PACK_MAX; i++) m = fmaxf(m, x.pack[i].v[P_MAXVOL]); return m; };
        float zmax = hoechste(w, NAN);
        if (spAnz(g) > 1) for (int i = 0; i < spAnz(g) && i < SP_MAX; i++) if (g.einzel[i].da) zmax = hoechste(g.einzel[i], zmax);
        // Sinkt die Ladeleistung, fällt die Spannung wieder unter 3,40 V und die Restzeit kam zurück (André, 22.12.: ab 90 % Zelle,
        // ab 95 % wieder Zeit). Deshalb ab 85 % dabei bleiben, bis der Ladestand 3 % unter den Umschaltpunkt gefallen ist.
        if (f.soc < zelleAb - 2) zelleAb = 999;
        if (zmax >= 340 && f.soc >= 85 && zelleAb > 100) zelleAb = f.soc;
        if (zmax >= 340 || (zmax > 0 && zelleAb <= 100)) { char v[12]; fmtKomma(v, sizeof v, zmax / 100, 2); snprintf(unten, sizeof unten, T(T_ZELLE_V), v); }
      }
      // Fast leer: Hat die niedrigste Zelle beim Entladen eine Minute lang höchstens 3,13 V, steht sie rot statt der Restzeit (Wunsch von
      // André, 22.12.). Ohne Bedingung an den Ladestand: Der kann falsch sein (15 % bei 3,09 V, Bericht vom 17.11.). Bleibt, bis geladen
      // wird oder die Zelle wieder 3,18 V hat, damit nichts hin und her springt.
      bool zelleRot = false;
      {
        auto tiefste = [](const Werte &x, float m) {
          auto nimm = [&](float v) { if (v > 0) m = isnan(m) ? v : fminf(m, v); };
          nimm(x.pk[P_MINVOL]); for (int i = 0; i < x.packs && i < PACK_MAX; i++) nimm(x.pack[i].v[P_MINVOL]); return m; };
        float zmin = spAnz(g) > 1 ? NAN : tiefste(w, NAN);
        if (spAnz(g) > 1) for (int i = 0; i < spAnz(g) && i < SP_MAX; i++) if (g.einzel[i].da) zmin = tiefste(g.einzel[i], zmin);
        const int jetzt = g.hh * 3600 + g.mm * 60 + g.ss;
        if (isnan(zmin) || f.laden > 0 || zmin >= 318) { tiefSeit = -1; tiefRot = false; }
        else if (zmin > 313 || f.entladen <= 0) tiefSeit = -1;
        else if (tiefSeit < 0 || jetzt < tiefSeit) tiefSeit = jetzt;
        else if (jetzt - tiefSeit >= 60) tiefRot = true;
        if (tiefRot && f.entladen > 0) { zelleRot = true; char v[12]; fmtKomma(v, sizeof v, zmin / 100, 2); snprintf(unten, sizeof unten, T(T_ZELLE_V), v); }
      }
      // größer seit 13.12.; lange Texte („1,50 kWh gespeichert“, fr/ru) kleiner, damit nichts über den Rand läuft
      const Schrift *mass = &R190;                                          // die zweite Zeile nie größer als die erste
      auto zeile = [&](const char *t, float y, uint16_t c = C_MUTED2) {
        const float frei = 474 - AX(216); if (mass == &R190 && Leinwand::breite(t, R190) > frei) mass = &R171;
        if (mass == &R171 && Leinwand::breite(t, R171) > frei) mass = &R150;
        L.text(AX(216), AY(y), t, *mass, c);
      };
      zeile(voll, 260); if (unten[0]) zeile(unten, 279.5f, zelleRot ? C_WARN : C_MUTED2);
    }

    // Laufende Striche: Farbe der Quelle, wie setWire() in der App
    uint16_t q[3]; int qn = 0;
    struct QW { float w; uint16_t c; } qs[3] = {{solarW + fmaxf(0, -f.offW), C_SOLAR}, {bezug, C_GRID}, {f.entladen, C_BAT}};
    for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) if (qs[j].w > qs[i].w) { QW t = qs[i]; qs[i] = qs[j]; qs[j] = t; }
    for (int i = 0; i < 3; i++) if (qs[i].w > 2) q[qn++] = qs[i].c;
    uint16_t ohneAkku[3]; int on = 0;
    // Netzstrom lädt den Akku nur, wenn der Speicher wirklich aus dem Netz lädt. Ins Haus gehen Solar- und Akkustrom
    // nur, wenn der Speicher etwas abgibt, Netzstrom nur, soweit er nicht in den Akku geht (Video vom Vater, 19.12.)
    for (int i = 0; i < qn; i++) if (q[i] != C_BAT && (q[i] == C_GRID ? netzAkku > 2 : !xs || eigenSolar > 2 || xAkku > 2) && on < 2) ohneAkku[on++] = q[i];
    uint16_t insHaus[3]; int hn = 0;
    for (int i = 0; i < qn; i++) if (q[i] == C_GRID ? bezug - netzAkku > 2 : f.home > 2 || (q[i] == C_SOLAR && xRest - einsp > 2)) insHaus[hn++] = q[i];
    auto neuerDraht = [&](float x0, float y0, float x1, float y1, float watt, bool rueck, const uint16_t *c, int n) {
      Draht &d = draht[drahtAnz++];
      d = {AX(x0), AY(y0), AX(x1), AY(y1), {c[0], n > 1 ? c[1] : c[0], n > 2 ? c[2] : c[0]}, n, rueck, watt > FLUSS_MINWATT, dicke(watt)};
    };
    if (!f.ohnePv) neuerDraht(175, 72.5f, 175, 122, solarW, false, &C_SOLAR, 1);
    // Einspeisung: rückwärts in Quellfarbe, aber nur, was dieser Speicher selbst abgibt. Gibt er nichts ab,
    // stammt sie von einer anderen PV-Anlage: Wert ja, Striche nein (2400 AC+, 18.12.)
    if (einsp > 2) neuerDraht(74.5f, 142, 125, 142, solarW > 0 && fremd ? einsp : fminf(einsp, f.home + xRest), true, qn ? q : &C_SOLAR, qn ? qn : 1);
    else neuerDraht(74.5f, 142, 125, 142, netzW, false, &C_GRID, 1);
    if (f.hatOff) neuerDraht(144.5f, 248, 64.5f, 248, fabsf(offNetto), offNetto < 0, offNetto < 0 ? &C_SOLAR : &C_BAT, 1);
    if (ohneSp) ;
    else if (f.entladen > 0) neuerDraht(175, 162, 175, 217.5f, f.batW, true, &C_BAT, 1);
    else if (on) neuerDraht(175, 162, 175, 217.5f, f.batW, false, ohneAkku, on);
    else neuerDraht(175, 162, 175, 217.5f, f.batW, false, &C_BAT, 1);
    if (hn) neuerDraht(225, 142, 275.5f, 142, hausW, false, insHaus, hn);
    else neuerDraht(225, 142, 275.5f, 142, hausW, false, &C_HOME, 1);
    if (g.preisGeht && g.preisAn && preisInfo) preisBlase(L, AX(46), AY(102) - 23 - 20, f.ohnePv);
    reiter(L);
  }
  void zeitText(char *b, int n, int min, int hm, int m) {
    int h = min / 60, mi = min % 60;
    if (h) snprintf(b, n, T(hm), h, mi); else snprintf(b, n, T(m), mi);
  }
  // Größe in Wh. Eingetragen ist die ganze Anlage: ein einzelner Speicher (oder der Rest, wenn einer
  // nicht antwortet) bekommt seinen Anteil. Ohne Eintrag aus den erkannten Akkumodulen.
  // 1920 gilt nicht als eingetragen: Die App bis 3.18 hat diesen Wert beim Wiederholen der Einrichtung fälschlich gesetzt
  // und beim Flashen mitgegeben (André, 22.12.). Bei einem einzelnen AB2000 ergeben die Module dasselbe.
  bool capFest(const Lage &g) const { return e->cap > 0 && !(e->cap == 1920 && g.w.wh > 0); }
  // Pille grün: eingetragen oder aus den Modulen erkannt; gelb nur, solange nichts bekannt ist (Eugen 22.12.)
  bool capOk(const Lage &g) const { return capFest(g) || g.w.wh > 0; }
  int capWert(const Lage &g) { return capFest(g) ? e->cap : kapazitaet(g.w, g); }
  int kapazitaet(const Werte &w, const Lage &g) {
    if (akkuLos(w)) return 0;
    if (e->cap <= 0 || (e->cap == 1920 && w.wh > 0)) return w.wh;
    float alle = 0;
    if (e->mehrAnz) for (int i = 0; i <= e->mehrAnz; i++) alle += g.einzel[i].wh;
    return alle > 0 && w.wh > 0 ? (int)lroundf((float)e->cap * w.wh / alle) : e->cap;
  }
  // Bereich, den ein Draht samt Strichen braucht (für das Teil-Neuzeichnen)
  static void drahtRahmen(const Draht &d, int &x, int &y, int &w, int &h) {
    float r = 4 * K / 2 + 2;
    x = (int)floorf(fminf(d.x0, d.x1) - r); y = (int)floorf(fminf(d.y0, d.y1) - r);
    w = (int)ceilf(fmaxf(d.x0, d.x1) + r) - x; h = (int)ceilf(fmaxf(d.y0, d.y1) + r) - y;
  }
  // Striche eines Drahtes zum Zeitpunkt ms - dieselbe Uhr wie flussUhr() in der App
  static void striche(Leinwand &L, const Draht &d, uint32_t ms) {
    if (!d.an) return;
    // Genau an der Kante von Kreis und Karte abschneiden: Die Striche verschwinden dahinter, statt mit ihren runden Enden
    // auf dem Ring zu liegen (Eugen 22.12.). Den Beschnitt der Reiterleiste danach wiederherstellen.
    const int b[4] = {L.kx0, L.ky0, L.kx1, L.ky1}; struct Zurueck { Leinwand &L; const int *b; ~Zurueck() { L.kx0 = b[0]; L.ky0 = b[1]; L.kx1 = b[2]; L.ky1 = b[3]; } } zurueck{L, b};
    auto enger = [](float a, float e, int &k0, int &k1) { int u = (int)ceilf(fminf(a, e) * LW_S - 0.25f), o = (int)floorf(fmaxf(a, e) * LW_S + 0.25f); if (u > k0) k0 = u; if (o < k1) k1 = o; };
    if (d.y0 == d.y1) enger(d.x0, d.x1, L.kx0, L.kx1); else enger(d.y0, d.y1, L.ky0, L.ky1);
    float len = hypotf(d.x1 - d.x0, d.y1 - d.y0), ux = (d.x1 - d.x0) / len, uy = (d.y1 - d.y0) / len;
    float P = FLUSS_PERIODE * K, S = FLUSS_STRICHLAENGE * K, grund = (ms % FLUSS_DAUERMS) / (float)FLUSS_DAUERMS * P;
    for (int platz = 0; platz < d.anz; platz++) {
      float weg = d.rueck ? -grund : grund;
      float start = fmodf(weg + P * platz / d.anz, P); if (start < 0) start += P;
      for (float a = start - P; a < len + d.dicke; a += P) {
        const float s0 = a, s1 = a + S; if (s1 < -d.dicke || s0 > len + d.dicke) continue;
        L.linie(d.x0 + ux * s0, d.y0 + uy * s0, d.x0 + ux * s1, d.y0 + uy * s1, d.dicke, d.farbe[platz]);
      }
    }
  }

  // ===================== Zustand =====================
  struct Zeile { const char *l; char v[24]; uint16_t c; };
  // Leistungswert im Fluss mit fester Einheit (Eugen 13.12. und 26.12.): Der Platz ist immer für vier Stellen bemessen, die Einheit
  // steht dort fest, kürzere Zahlen stehen rechtsbündig davor. Nicht bündig machen und nicht nach Stellenzahl verschieben.
  // mitte = true: "0000 W" steht mittig auf x (Solar, Netz, Haus), sonst beginnt "0000" bei x (Akku, Off-Grid).
  // Erst ab fünf Stellen rückt die Einheit weiter.
  void wertFest(Leinwand &L, float x, float y, const char *b, const Schrift &fz, uint16_t c, bool mitte) {
    char zahl[24]; const char *einh; const Schrift *fe;
    if (!zahlEinheit(b, fz, zahl, sizeof zahl, einh, fe)) { L.text(x, y, b, fz, c, mitte ? 1 : 0, true); return; }
    const float n = fmaxf(Leinwand::breite("0000", fz, true), Leinwand::breite(zahl, fz, true)), sp = Leinwand::breite(" ", *fe), u = Leinwand::breite(einh, *fe);
    const float xr = mitte ? x + (n - sp - u) / 2 : x + n;   // rechte Kante der Zahl
    const Schrift *fez = Leinwand::einheitSchrift ? Leinwand::einheitSchrift(fz) : nullptr;
    if (!fez || Leinwand::einheitAb(b) <= 0) fez = &fz;
    L.text(xr, y, zahl, fz, c, 2, true);
    L.text(xr + Leinwand::breite(" ", *fez), y, einh, *fez, c);
  }
  float zKarte(Leinwand &L, float x, float y, float w, const char *kopf, Zeile *z, int n, const char *breitesteEinheit) {
    float h = 10 + 18 + 4 + n * 30 + 6;
    L.karte(x, y, w, h, 12, C_CARD, C_LINE2);
    L.text(x + 12, y + 24, kopf, S150, C_MUTED2);   // Kartenname heller als die Zeilen (Eugen 13.12.)
    static const Schrift *const STUFEN[4][2] = {{&R140, &S160}, {&R140, &S150}, {&R135, &S150}, {&R135, &R135}};
    // Breite der Einheiten-Spalte: je Spalte der Seite gleich (Eugen 13.12.) – links Grenzen + Zellen (breiteste
    // Einheit mV), rechts Akku + Temperatur (kWh). So stehen Einheiten untereinander, ohne unnötigen Rand rechts.
    float spalte = Leinwand::breite(breitesteEinheit, S115);
    // Platzbedarf des Werts: mit Einheit Zahl + Leerzeichen + ganze Spalte, sonst der Text selbst
    auto bedarf = [&](int i, const Schrift &fw) {
      char zahl[24]; const char *einh; const Schrift *fe;
      if (zahlEinheit(z[i].v, fw, zahl, sizeof zahl, einh, fe))
        return Leinwand::breite(zahl, fw, true) + Leinwand::breite(" ", *fe) + fmaxf(spalte, Leinwand::breite(einh, *fe));
      return Leinwand::breite(z[i].v, fw, true);
    };
    auto stufe = [&](int i) {
      int st = 0;
      while (st < 3 && Leinwand::breite(z[i].l, *STUFEN[st][0]) + 8 + bedarf(i, *STUFEN[st][1]) > w - 24) st++;
      return st;
    };
    for (int i = 0; i < n; i++) {
      float zy = y + 32 + i * 30;
      if (i) L.flaeche((int)x + 12, (int)zy, (int)w - 24, 1, C_LINE);
      // Beschriftung und Wert so groß wie möglich, ohne dass sie sich berühren (lange Texte in fr/ru, 13.12.):
      // erst 14/16 px, dann 14/15, dann die alten 13/15, zuletzt 13/13.
      int st = stufe(i);
      L.text(x + 12, zy + 20, z[i].l, *STUFEN[st][0], C_MUTED);
      // Einheiten in einer Spalte, Zahlen rechtsbündig davor (Eugen 13.12.: „40 mV“ stand weiter links als „3,34 V“)
      const Schrift &fw = *STUFEN[st][1];
      char zahl[24]; const char *einh; const Schrift *fe;
      if (zahlEinheit(z[i].v, fw, zahl, sizeof zahl, einh, fe)) {
        float ux = x + w - 12 - spalte;
        L.text(ux - Leinwand::breite(" ", *fe), zy + 20, zahl, fw, z[i].c, 2, true);
        L.text(ux, zy + 20, einh, *fe, z[i].c);
      } else L.text(x + w - 12, zy + 20, z[i].v, fw, z[i].c, 2, true);
    }
    return h;
  }
  // "3,34 V" -> Zahl "3,34", Einheit "V" samt der (kleineren) Schrift, in der sie steht. Nur Werte, die mit
  // einer Ziffer, einem Minus oder dem Strich für "kein Wert" beginnen; "Stufe 2" oder "aus" bleiben ganz.
  static bool zahlEinheit(const char *v, const Schrift &f, char *zahl, int n, const char *&einh, const Schrift *&fe) {
    const char *sp = nullptr; for (const char *p = v; *p; p++) if (*p == ' ') sp = p;   // letztes Leerzeichen (die Mini-libc der Vorschau hat kein strrchr)
    if (!sp || !sp[1]) return false;
    unsigned char c0 = (unsigned char)v[0];
    if (!((c0 >= '0' && c0 <= '9') || c0 == '-' || c0 == 0xE2)) return false;   // − und – beginnen mit 0xE2
    for (const char *p = sp + 1; *p; p++) if (*p >= '0' && *p <= '9') return false;
    int nz = (int)(sp - v); if (nz >= n) return false;
    memcpy(zahl, v, nz); zahl[nz] = 0;
    if (strchr(v, ' ') != sp) return false;                               // „10 days ago“ ist Text, keine Einheit
    einh = sp + 1;
    const Schrift *k = Leinwand::einheitSchrift ? Leinwand::einheitSchrift(f) : nullptr;
    fe = k && Leinwand::einheitAb(v) > 0 ? k : &f;
    return true;
  }
  // „Heute“, „Gestern“ oder „vor 9 Tagen“ (Eugen 19.12.: Tage statt Datum), 0 = unbekannt
  static long tagNr(int32_t d) { int j = d / 10000, m = d / 100 % 100, t = d % 100; j -= m <= 2; long a = j / 400, y = j - a * 400, n = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t - 1; return a * 146097 + y * 365 + y / 4 - y / 100 + n; }
  static void tagText(char *t, int max, int32_t d, int32_t heute) {
    long vor = heute ? tagNr(heute) - tagNr(d) : -1;
    if (!d) snprintf(t, max, "–");
    else if (vor == 0 || vor == 1) snprintf(t, max, "%s", T(vor ? T_GESTERN : T_HEUTE));
    else if (vor > 1) snprintf(t, max, T(T_VOR_TAGEN), (int)vor);
    else snprintf(t, max, "–");                                            // Uhr noch nicht gestellt
  }
  // Ein einzelnes Akkumodul: was das Modul selbst meldet, dazu der Tag der letzten Vollladung
  void zustandModul(Leinwand &L, const Lage &g, const Werte &w, int nr, float y) {
    const Pack &p = w.pack[nr]; Zeile z[10]; int n = 0; char t[24];
    const float x0 = 12, bw = (456 - 12) / 2.0f;
    const char *eL = sprache == 1 ? "\xD0\xBA\xD0\x92\xD1\x82\xC2\xB7\xD1\x87" : "kWh", *eR = eMV();
    float wh = p.wh; if (capFest(g) && w.wh > 0) wh = kapazitaet(w, g) * (float)p.wh / w.wh;
    fmtKomma(t, sizeof t, wh / 1000, 2);
    auto strich = [&](int i, float v) { if (isnan(v)) snprintf(z[i].v, 24, "–"); return !isnan(v); };
    // Links der Akku als Ganzes, rechts seine Zellen (Eugen 19.12.)
    z[n].l = T(T_KAPAZITAET_AKKU); snprintf(z[n].v, 24, "%s %s", t, T(T_KWH)); z[n++].c = C_TEXT;
    z[n].l = T(T_GESPEICHERT); if (strich(n, p.v[P_SOC])) { fmtKomma(t, sizeof t, wh * p.v[P_SOC] / 100000, 2); snprintf(z[n].v, 24, "%s %s", t, T(T_KWH)); } z[n++].c = C_TEXT;
    z[n].l = T(T_LADESTAND); if (strich(n, p.v[P_SOC])) snprintf(z[n].v, 24, "%d %%", (int)p.v[P_SOC]); z[n++].c = C_TEXT;
    float te = tempC(p.v[P_MAXTEMP]);
    z[n].l = T(T_TEMPERATUR); if (isnan(te)) snprintf(z[n].v, 24, "– °C"); else snprintf(z[n].v, 24, "%d °C", (int)lroundf(te)); z[n++].c = C_TEXT;
    if (!isnan(p.v[P_HEIZ])) { z[n].l = T(T_HEIZUNG); snprintf(z[n].v, 24, "%s", T(p.v[P_HEIZ] ? T_AN : T_AUS)); z[n++].c = p.v[P_HEIZ] ? C_WARN : C_TEXT; }
    // Die Leistung kommt immer positiv: erst „lädt“ oder „entlädt“ sagt, wohin (Eugen 19.12.)
    z[n].l = T(T_LEISTUNG); fmtW(t, sizeof t, p.v[P_POWER]); { const int st = isnan(p.v[P_STATE]) ? -1 : (int)p.v[P_STATE];
      if (st == 0 && !(p.v[P_POWER] > 0)) snprintf(z[n].v, 24, "%s", T(T_RUHT));
      else if (st == 1 || st == 2) snprintf(z[n].v, 24, T(st == 1 ? T_LAEDT_W : T_ENTLAEDT_W), t);
      else snprintf(z[n].v, 24, "%s", t); } z[n++].c = C_TEXT;
    z[n].l = T(T_PACKSPANNUNG); if (strich(n, p.v[P_TOTALVOL])) { fmtKomma(t, sizeof t, p.v[P_TOTALVOL] / UM_SPANNUNGTEILER, 2); snprintf(z[n].v, 24, "%s %s", t, eV()); } z[n++].c = C_TEXT;
    float a = p.v[P_BATCUR]; if (a > UM_VORZEICHEN16BITGRENZE) a -= UM_VORZEICHEN16BITABZUG;
    z[n].l = T(T_AKKUSTROM); if (strich(n, a)) { fmtKomma(t, sizeof t, a / UM_STROMTEILER, 1); snprintf(z[n].v, 24, "%s A", t); } z[n++].c = C_TEXT;
    if (p.vollTag >= 0) {                                                  // nur am PV-Monitor, die App läuft nicht dauernd mit
      z[n].l = T(T_ZULETZT_VOLL); tagText(z[n].v, 24, p.vollTag, g.datum); z[n++].c = C_TEXT;
    }
    const size_t l = strlen(p.sn);                                         // nur das Ende: Bilder davon landen im Forum (Wunsch von dort, 29.12.)
    if (l > 4) {
      knopf((int)x0, (int)y + 32 + n * 30 - 4, (int)bw, 40, K_SERIENNR);
      z[n].l = snVoll ? "" : T(T_SERIENNR); snprintf(z[n].v, 24, snVoll ? "%s" : "\xE2\x80\xA6%s", p.sn + (snVoll ? 0 : l - 4)); z[n++].c = C_TEXT;
    }
    zKarte(L, x0, y, bw, T(T_AKKU), z, n, eL);
    n = 0; float mx = p.v[P_MAXVOL], mn = p.v[P_MINVOL];
    z[n].l = T(T_HOECHSTE); if (strich(n, mx)) { fmtKomma(t, sizeof t, mx / 100, 2); snprintf(z[n].v, 24, "%s %s", t, eV()); } z[n++].c = C_TEXT;
    z[n].l = T(T_NIEDRIGSTE); if (strich(n, mn)) { fmtKomma(t, sizeof t, mn / 100, 2); snprintf(z[n].v, 24, "%s %s", t, eV()); } z[n++].c = C_TEXT;
    z[n].l = T(T_SPREIZUNG); z[n].c = C_TEXT;
    if (strich(n, mx - mn)) { int s = (int)lroundf(mx - mn); snprintf(z[n].v, 24, "%d %s", s * 10, eR); z[n].c = spreizFarbe(mx, s); }
    n++;
    zKarte(L, x0 + bw + 12, y, bw, T(T_ZELLEN), z, n, eR);
  }
  // Name eines Moduls; kennt die Seriennummer keinen, „Akku 2“
  void modulName(const Werte &w, int nr, char *t, int max) {
    const char *m = nr < w.packs ? packModell(w.pack[nr].sn, w.pack[nr].v[P_TYP], w.produkt) : "";
    if (*m) snprintf(t, max, "%s", m);
    else if (w.packs > 1) snprintf(t, max, "%s %d", T(T_AKKU), nr + 1);
    else snprintf(t, max, "%s", T(T_AKKU));
  }
  void kwhText(float wh, char *t, int max) { char z[16]; fmtKomma(z, sizeof z, wh / 1000, 2); snprintf(t, max, "%s %s", z, T(T_KWH)); }
  // Zeile der Geräteliste: Symbol, Name, Ladebalken, Prozent, darunter zwei Angaben
  // Akkuzeile (Eugen 23.12.): gr = Größe unter dem Namen, temp = oben rechts (Seite Gesamt: Zahl der Akkus), inhalt = in Klammern hinter der Prozentzahl,
  // die unter dem Balken steht. Leer, wo es das nicht gibt; ohne gr die alte Aufteilung
  struct ZListe { char name[40], klein[48], status[48]; float soc; uint16_t c; int8_t arg; char gr[24] = "", temp[24] = "", inhalt[24] = ""; float von = NAN, bis = NAN; };   // von, bis: Entlade- und Ladegrenze in % als rote und blaue Marke am Balken
  static void grenzen(ZListe &r, const Werte &x) { if (x.da && x.hat(F_MINSOC)) r.von = x.f[F_MINSOC] / 10; if (x.da && x.hat(F_SOCSET)) r.bis = x.f[F_SOCSET] / 10; }
  // Beginn des Ladebalkens: hinter dem längsten Namen, damit die Balken einer Liste untereinander stehen
  static float balkenX(const ZListe *z, int n, float tx) {
    float x = 0;
    for (int i = 0; i < n; i++) if (z[i].gr[0]) x = fmaxf(x, tx + 16 + fmaxf(Leinwand::breite(z[i].name, S160) + (z[i].arg >= 0 ? 14 : 0), Leinwand::breite(z[i].gr, R150)));
    return x > 0 ? klemm(x, 180, 236) : 236;
  }
  // Kleiner Pfeil hinter einem Namen: Hier geht es weiter (Eugen 31.12.). mitte = Mitte der Kleinbuchstaben
  static void weiter(Leinwand &L, float x, float mitte, float h) { const float p[6] = {x, mitte - h, x + h, mitte, x, mitte + h}; L.polylinie(p, 3, h > 5 ? 2.5f : 2, C_MUTED2, false); }
  void listenZeile(Leinwand &L, const ZListe &z, float y, float rh, float x, bool ast, bool letzte, float balken = 236) {
    const float m = y + rh / 2; const bool eng = rh < 48;                // ab fünf Modulen einzeilig
    if (ast) { L.flaeche(34, (int)y, 2, (int)(letzte ? rh / 2 + 1 : rh), C_LINE3); L.flaeche(34, (int)m, 14, 2, C_LINE3); }
    ikone(L, IK_AKKU, x, m - 13, 1.0f, 2.0f, isnan(z.soc) ? C_MUTED : C_BAT);
    const bool neu = !eng && z.gr[0];                                    // Zeile eines Akkus mit bekannter Größe
    const float tx = x + 36, bx = eng ? 236 : balken, bw = eng ? 70 : 340 - bx, by = eng ? m - 4 : neu ? m - 13 : m - 5, u = m + (rh < 60 ? 15 : 18);
    L.text(tx, eng ? m + 6 : m - 4, z.name, S160, C_TEXT);
    { const float px = tx + Leinwand::breite(z.name, S160) + 9; if (z.arg >= 0 && px + 11 <= bx) weiter(L, px, eng ? m + 0.5f : m - 9.5f, 5); }   // bei sehr langem Namen keiner
    float pb = 0;
    if (!isnan(z.soc)) {
      L.rund(bx, by, bw, 8, 4, C_BATLN); if (z.soc > 0) L.rund(bx, by, fmaxf(8, bw * klemm(z.soc, 0, 100) / 100), 8, 4, C_BAT);
      auto marke = [&](float w, uint16_t c) { if (w > 0.5f && w < 99.5f) L.rund(klemm(bx + bw * w / 100 - 1.5f, bx, bx + bw - 3), by - 4, 3, 16, 1.5f, c); };   // wie am Ring im Fluss, nur wo wirklich begrenzt ist (Eugen 29.12.)
      marke(z.von, C_LIMLO); marke(z.bis, C_LIMHI);
      char t[12]; snprintf(t, sizeof t, "%d %%", (int)z.soc); if (!neu) L.text(456, eng ? m + 6 : m - 4, t, S180, C_TEXT, 2, true);
      else pb = L.text(bx, u, t, S160, C_TEXT, 0, true);
    }
    if (!eng && z.temp[0]) L.text(456, m - 4, z.temp, R150, C_MUTED2, 2);
    if (eng) L.text(400, m + 5, z.status, R135, z.c, 2);
    else if (neu) {                                                      // Größe · Ladestand (Inhalt) · Spreizung
      const Schrift *f = &R150; const float platz = 456 - bx - pb - 7 - 10;
      if (Leinwand::breite(z.inhalt, *f) + Leinwand::breite(z.status, *f) > platz) f = &R140;
      if (Leinwand::breite(z.inhalt, *f) + Leinwand::breite(z.status, *f) > platz) f = &R135;
      L.text(tx, u, z.gr, R150, C_MUTED); if (z.inhalt[0] && Leinwand::breite(z.inhalt, *f) + Leinwand::breite(z.status, *f) <= platz) L.text(bx + pb + 7, u, z.inhalt, *f, C_MUTED2);   // eine Störungsmeldung geht vor
      L.text(456, u, z.status, *f, z.c, 2);
    }
    else {
      const Schrift *f = &R150; const float platz = 456 - tx - 12;
      if (L.breite(z.klein, *f) + L.breite(z.status, *f) > platz) f = &R140;
      if (L.breite(z.klein, *f) + L.breite(z.status, *f) > platz) f = &R135;
      L.text(tx, u, z.klein, *f, C_MUTED); L.text(456, u, z.status, *f, z.c, 2);
    }
    if (z.arg >= 0) knopf(12, y, 456, rh, K_MODUL, z.arg);
  }
  // Karte mit zwei Spalten Beschriftung/Wert
  void werteKarte(Leinwand &L, float y, const Zeile *z, int n) {
    L.karte(12, y, 456, 16 + (n + 1) / 2 * 32, 12, C_CARD, C_LINE2);
    for (int i = 0; i < n; i++) {
      const float x0 = i % 2 ? 252 : 24, x1 = i % 2 ? 456 : 228, zy = y + 8 + i / 2 * 32;
      if (i > 1) L.flaeche((int)x0, (int)zy, (int)(x1 - x0), 1, C_LINE);
      const float platz = x1 - x0 - 8 - L.breite(z[i].v, S160, true);
      const float wb = L.text(x0, zy + 21, z[i].l, L.breite(z[i].l, R140) <= platz ? R140 : R135, C_MUTED); const int nr = tippFuer(z[i].l);
      if (nr >= 0) erklaert(L, x0, x0 + wb, zy + 21, nr, x0 - 8, zy, x1 - x0 + 16, 32);
      L.text(x1, zy + 21, z[i].v, S160, z[i].c, 2, true);
    }
  }
  // Eine Karte = ein Gerät: oben der Wechselrichter, darunter alle seine Akkumodule, eingebaute wie
  // angesteckte (Eugen 17.12.). Ein Modul antippen zeigt seine Einzelwerte. Bei mehreren Speichern blättert
  // man im Kreis: Gesamt (je Speicher eine Zeile), dann jedes Gerät.
  // Ohne Speicher: je Solarquelle eine Zeile mit Leistung und Auslastung, darunter die Summen
  void zustandOhne(Leinwand &L, const Lage &g) {
    if (!g.w.da) { L.text(240, 250, T(g.alterS < 0 ? T_WARTE : T_KEINE_DATEN), R180, C_MUTED, 1); return; }
    const int n = shAnz(g); const float y = 52, rh = 66; char b[48]; int wp = 0;
    L.karte(12, y, 456, 38 + n * rh, 12, C_CARD, C_LINE2);
    L.text(24, y + 25, T(T_QUELLEN), S150, C_MUTED2);
    for (int i = 0; i < n; i++) {
      const Einst::Sh &x = e->sh[i]; const float ry = y + 38 + i * rh, v = shWert(g, i); wp += x.wp;
      L.flaeche(24, (int)ry, 432, 1, C_LINE);
      ikone(L, IK_SOLAR, 24, ry + 20, 1.0f, 2.0f, isnan(v) ? C_MUTED : C_SOLAR);
      snprintf(b, sizeof b, "%s", x.name[0] ? x.name : "Shelly");
      while (Leinwand::breite(b, S160) > 176 && strlen(b) > 4) { size_t k = strlen(b) - 1; while (k && (b[k] & 0xC0) == 0x80) k--; b[k] = 0; }
      L.text(60, ry + 29, b, S160, C_TEXT); L.text(60, ry + 50, x.ip, R135, C_MUTED);
      const float bx = 248, bw = 100;
      L.rund(bx, ry + 20, bw, 8, 4, C_SOLARLN);
      if (v > 2 && x.wp > 0) L.rund(bx, ry + 20, fmaxf(8, bw * klemm(v / x.wp, 0, 1)), 8, 4, C_SOLAR);
      snprintf(b, sizeof b, "%d %s", x.wp, wpEinheit()); L.text(bx, ry + 50, b, R140, C_MUTED2);
      if (isnan(v)) L.text(456, ry + 38, T(T_KEINE_DATEN), R150, C_WARN, 2);
      else { fmtW(b, sizeof b, v); L.text(456, ry + 38, b, S200, v > 2 ? C_SOLAR : C_MUTED, 2, true); }
    }
    const float solar = extra(g); const bool stumm = shStumm(g); const int q = eigenProzent(g, solar); Zeile z[4];
    z[0].l = T(T_SOLAR); fmtW(z[0].v, 24, stumm && solar <= 2 ? NAN : solar); z[0].c = C_TEXT;
    z[1].l = T(T_EIGEN_ANTEIL); if (q >= 0) snprintf(z[1].v, 24, "%d %%", q); else snprintf(z[1].v, 24, "–"); z[1].c = C_TEXT;
    z[2].l = T(isnan(g.zaehler) || fabsf(g.zaehler) <= 2 ? T_NETZ : g.zaehler < 0 ? T_EINSPEISUNG : T_NETZBEZUG); fmtW(z[2].v, 24, isnan(g.zaehler) ? NAN : fabsf(g.zaehler)); z[2].c = C_TEXT;
    z[3].l = T(T_HAUS); fmtW(z[3].v, 24, isnan(g.zaehler) || stumm ? NAN : hausVerbrauch(0, g.zaehler, 0, solar)); z[3].c = C_TEXT;
    werteKarte(L, y + 38 + n * rh + 12, z, 4);
  }
  void zustand(Leinwand &L, const Lage &g) {
    kopf(L, g);
    if (e->ohneSp()) { zustandOhne(L, g); reiter(L); return; }
    const int anzSp = 1 + e->mehrAnz;
    zustAnz = anzSp > 1 ? 1 + anzSp : 1;
    if (zustNr >= zustAnz || zustNr < 0) zustNr = 0;
    const int sp = anzSp > 1 ? zustNr - 1 : 0;                            // -1 = Gesamt
    const Werte &w = anzSp > 1 && sp >= 0 ? g.einzel[sp] : g.w;
    if (sp < 0 || zustModul >= w.packs || !w.da) zustModul = -1;
    char t[72], nm[40]; float y = 52;
    auto geraet = [&](int i, char *ziel, int max) {
      const Werte &x = anzSp > 1 ? g.einzel[i] : g.w;
      produktName(x.produkt[0] ? x.produkt : !i ? e->produkt : e->mehr[i - 1].produkt, ziel, max);
    };
    auto pfeil = [&](bool rechts) {
      float x = rechts ? 422 : 58, d = rechts ? 8 : -8; float p[6] = {x, 56, x + d, 64, x, 72};
      L.polylinie(p, 3, 2.5f, C_MUTED2, false);
    };
    if (zustModul >= 0) {                                                 // Einzelwerte eines Moduls, Pfeil = zurück
      modulName(w, zustModul, nm, sizeof nm);
      if (w.packs > 1 && strncmp(nm, T(T_AKKU), strlen(T(T_AKKU)))) { char v[32]; snprintf(v, sizeof v, T(T_MODUL_N), zustModul + 1, w.packs); snprintf(t, sizeof t, "%s · %s", nm, v); }
      else snprintf(t, sizeof t, "%s", nm);
      L.text(240, 70, t, S150, C_TEXT, 1); pfeil(false);
      knopf(12, 44, 456, 42, K_MODUL, -1);
      zustandModul(L, g, w, zustModul, 88); reiter(L); return;
    }
    if (anzSp > 1 && g.w.da && zustModul != -2) {
      const bool weg = sp < 0 ? g.spDa < anzSp : !w.da;
      if (sp < 0) { snprintf(nm, sizeof nm, T(weg ? T_N_VON_M : T_N_SPEICHER), weg ? g.spDa : anzSp, anzSp); snprintf(t, sizeof t, "%s · %s", T(T_GESAMT), nm); }
      else if (weg) { geraet(sp, nm, sizeof nm); snprintf(t, sizeof t, "%s", nm); }       // sonst steht der Name schon in der Karte
      else { snprintf(nm, sizeof nm, T(T_N_VON_M), sp + 1, anzSp); snprintf(t, sizeof t, "%s %s", T(T_SPEICHER), nm); }
      L.text(240, 70, t, S150, weg ? C_WARN : C_TEXT, 1); pfeil(false); pfeil(true);
      knopf(12, 44, 110, 42, K_ZUST_SP, -1); knopf(358, 44, 110, 42, K_ZUST_SP, 1);
      y = 88;
    }
    if (!w.da) { L.text(240, 250, T(g.alterS < 0 ? T_WARTE : T_KEINE_DATEN), R180, C_MUTED, 1); reiter(L); return; }

    const Fluss f = rechneFluss(w);
    ZListe z[PACK_MAX]; int n = 0; float kopfH;
    // Störung: Stufe 1 ist bei vielen Geräten der Normalzustand, Stufe 2 ohne is_error nur ein Hinweis (gelb)
    auto stoerung = [&](const Werte &x, char *ziel, int max, uint16_t &c) {
      const int stufe = akkuLos(x) ? 0 : (int)x.n(F_FAULT); c = C_WARN;   // ohne Akku meldet er dessen Fehlen als Störung
      // Stufe 2 melden die Speicher, wenn sie voll sind (socLimit 1): keine Störung (3 Speicher, 9. und 19.12.)
      if (stufe == 2 && !(x.n(F_ISERR) > 0)) {
        char v[24]; snprintf(v, sizeof v, T(T_STUFE), stufe); const bool voll = x.n(F_SOCLIMIT) == 1;
        if (voll) snprintf(ziel, max, "%s", T(T_AKKU_VOLL)); else snprintf(ziel, max, "%s: %s", T(T_HINWEIS), v);
        c = voll ? C_OK : C_SOLAR; return true;
      }
      if (x.n(F_ISERR) > 0 || stufe >= SCHWELLE_FAULTLEVELSTOERUNGAB) {
        if (stufe >= 2) { char v[24]; snprintf(v, sizeof v, T(T_STUFE), stufe); snprintf(ziel, max, "%s: %s", T(T_DEV_ERR), v); }
        else snprintf(ziel, max, "%s", T(T_DEV_ERR));
        return true;
      }
      if (x.n(F_DERATE)) { c = C_SOLAR; snprintf(ziel, max, "%s", T(T_DEV_DERATE)); return true; }
      return false;
    };
    char wert[24];
    auto inhalt = [](ZListe &r, float gr) {                             // was gerade drin ist (André: 1,91 kWh bei 78 %?)
      if (isnan(r.soc) || gr <= 0) return;
      char k[16]; fmtKomma(k, sizeof k, gr * r.soc / 100000, 2); snprintf(r.inhalt, sizeof r.inhalt, "(%s %s)", k, T(T_KWH));
    };
    if (sp < 0) {                                                         // Gesamt: je Speicher eine Zeile
      kopfH = 4;
      for (int i = 0; i < anzSp; i++) {
        const Werte &x = g.einzel[i]; ZListe &r = z[n++]; grenzen(r, x);
        geraet(i, nm, sizeof nm); snprintf(r.name, sizeof r.name, "%s", !strncmp(nm, "SolarFlow ", 10) ? nm + 10 : nm);
        r.arg = 100 + i; r.klein[0] = 0; r.soc = x.da && !akkuLos(x) ? x.f[F_SOC] : NAN;
        if (x.wh) { const float gr = kapazitaet(x, g); kwhText(gr, r.gr, sizeof r.gr); inhalt(r, gr); }
        if (x.packs > 1) snprintf(r.temp, sizeof r.temp, T(T_N_MODULE), x.packs);
        if (!x.da) { r.c = C_WARN; snprintf(r.status, sizeof r.status, "%s", T(T_KEINE_DATEN)); }
        else if (!stoerung(x, r.status, sizeof r.status, r.c)) {
          if (akkuLos(x)) { r.c = C_MUTED; snprintf(r.status, sizeof r.status, "%s", T(T_OHNE_AKKU)); continue; }
          const Fluss q = rechneFluss(x); r.c = C_MUTED; fmtW(wert, sizeof wert, q.batW);
          if (q.batZustand) snprintf(r.status, sizeof r.status, T(q.batZustand == 1 ? T_LAEDT_W : T_ENTLAEDT_W), wert);
          else snprintf(r.status, sizeof r.status, "%s", T(T_RUHT));
        }
      }
    } else {                                                              // ein Gerät mit seinen Modulen
      kopfH = 66;
      const float wh = kapazitaet(w, g);
      for (int i = 0; i < (w.packs ? w.packs : 1); i++) {
        ZListe &r = z[n++]; grenzen(r, w); modulName(w, i, r.name, sizeof r.name); r.status[0] = r.klein[0] = 0; r.c = C_TEXT;
        if (akkuLos(w)) { r.soc = NAN; r.arg = -1; r.c = C_MUTED; snprintf(r.status, sizeof r.status, "%s", T(T_OHNE_AKKU)); continue; }
        if (!w.packs) { r.soc = w.f[F_SOC]; r.arg = -1; if (wh > 0) { kwhText(wh, r.gr, sizeof r.gr); inhalt(r, wh); } continue; }
        const Pack &p = w.pack[i]; r.arg = (int8_t)i; r.soc = isnan(p.v[P_SOC]) && w.packs == 1 ? w.f[F_SOC] : p.v[P_SOC];
        const float gr = w.wh > 0 ? wh * p.wh / w.wh : p.wh, tp = tempC(p.v[P_MAXTEMP]);
        kwhText(gr, r.gr, sizeof r.gr); inhalt(r, gr);
        if (!isnan(tp)) snprintf(r.temp, sizeof r.temp, "%d °C", (int)lroundf(tp));
        const float mx = p.v[P_MAXVOL], mn = p.v[P_MINVOL];
        if (mx > 0 && mn > 0) {
          const int s = (int)lroundf(mx - mn); const char *mv = eMV();
          if (w.packs > 4) snprintf(r.status, sizeof r.status, "%d %s", s * 10, mv); else snprintf(r.status, sizeof r.status, "%s %d %s", T(T_SPREIZUNG), s * 10, mv);
          r.c = spreizFarbe(mx, s);
        }
      }
    }
    // Letzte Vollladung: das älteste Modul zählt. Nach 30 Tagen ohne 100 % kalibriert Zendure selbst, oft mit
    // Netzstrom und voller Leistung; so sieht man vorher, wann man selbst voll laden sollte (André, 21.12.).
    // Nur am PV-Monitor (die App weiß es nicht) und nur, wenn alle Module schon einmal voll gesehen wurden.
    int32_t alt = 0; bool bekannt = g.datum > 0 && sp >= 0;     // nicht auf „Gesamt“: Jeder Speicher war zu einer anderen Zeit voll (Eugen 29.12.)
    auto pruefe = [&](const Werte &x) {
      if (!x.da || !x.packs) { bekannt = false; return; }
      for (int i = 0; i < x.packs && i < PACK_MAX; i++) { const int32_t d = x.pack[i].vollTag; if (d <= 0) bekannt = false; else if (!alt || d < alt) alt = d; }
    };
    if (sp >= 0) pruefe(w);
    // Gezählt vom Speicher selbst, seit der ersten Inbetriebnahme. Mehrere Speicher: nur, wenn alle zählen, sonst wäre die Summe falsch.
    Gesamt ges; bool gezaehlt = true;
    for (int i = sp < 0 ? 0 : sp; i <= (sp < 0 ? anzSp - 1 : sp); i++) {
      const Gesamt &x = g.ges[i]; if (!x.da()) { gezaehlt = false; break; }
      auto plus = [](float &a, float b) { if (!isnan(b)) a = (isnan(a) ? 0 : a) + b; };
      plus(ges.solar, x.solar); plus(ges.haus, x.haus); plus(ges.netz, x.netz); ges.rein += x.rein; ges.raus += x.raus;
    }
    const bool vollDa = bekannt && alt; const float hGes = 22 + 80, hVoll = vollDa ? 60 : 0;
    auto gesZeilen = [&](Zeile *q) {
      auto kwh = [&](float v, char *t) { char z[16]; fmtKomma(z, sizeof z, v, v < 100 ? 2 : v < 1000 ? 1 : 0); snprintf(t, 24, "%s %s", z, T(T_KWH)); };
      int k = 0;
      if (!isnan(ges.solar)) { q[k].l = T(T_SOLAR); kwh(ges.solar, q[k].v); q[k++].c = C_SOLAR; }
      q[k].l = T(T_INS_HAUS); kwh(ges.haus, q[k].v); q[k++].c = C_TEXT;
      if (!isnan(ges.netz)) { q[k].l = T(T_GES_NETZ); kwh(ges.netz, q[k].v); q[k++].c = C_GRID; }
      q[k].l = T(T_WIRKUNG);                                              // unter 5 kWh sagt er noch nichts: Der Inhalt des Akkus zählt zu stark
      if (ges.rein >= 5) snprintf(q[k].v, 24, "%d %%", (int)lroundf(fminf(1, ges.raus / ges.rein) * 100)); else snprintf(q[k].v, 24, "–");
      q[k++].c = C_BAT; return k;
    };
    // Eigene Seite, wenn die Karte neben vielen Akkus keinen Platz hat: Tipp auf den Gerätenamen (Energy4Me mit sechs Akkus, Eugen 31.12.)
    if (zustModul == -2) {
      if (!gezaehlt) zustModul = -1;
      else {
        geraet(sp, nm, sizeof nm); L.text(240, 70, nm, S150, C_TEXT, 1); pfeil(false); knopf(12, 44, 456, 42, K_MODUL, -1);
        Zeile q[5]; int k = gesZeilen(q);
        if (vollDa) { q[k].l = T(T_ZULETZT_VOLL); tagText(q[k].v, 24, alt, g.datum); q[k++].c = C_TEXT; }
        L.karte(12, 88, 456, 44 + k * 56, 12, C_CARD, C_LINE2);
        L.text(24, 117, T(T_GES_SEIT), S150, C_MUTED2);
        for (int i = 0; i < k; i++) {
          const float ry = 128 + i * 56; L.flaeche(24, (int)ry, 432, 1, C_LINE);
          const float wb = L.text(24, ry + 35, q[i].l, R160, C_MUTED); const int nr = tippFuer(q[i].l); if (nr >= 0) erklaert(L, 24, 24 + wb, ry + 35, nr, 12, ry, 456, 56);
          L.text(456, ry + 36, q[i].v, S200, q[i].c, 2, true);
        }
        reiter(L); return;
      }
    }
    // Reicht der Platz nicht für beides, geht der Zähler vor; „Zuletzt voll“ steht auch beim einzelnen Akku. Eine fällige Kalibrierung geht immer vor
    const bool vollNoetig = vollDa && tagNr(g.datum) - tagNr(alt) >= 25;
    // Platz schaffen: erst die Zeilen enger, dann ohne Max. Abgabe und Abgabegrenze (Eugen 29.12.). Für den Zähler oder, wenn der nicht
    // hineinpasst, für „Zuletzt voll“; nur damit die Kalibrierung angekündigt wird, fällt dort auch eine Zeile weg
    float rh = n <= 3 ? 66 : n == 4 ? 50 : 40; bool kurz = false; const float eng = n <= 4 ? 50 : rh;
    auto passt = [&](float r, int reihen, float bedarf) { return y + kopfH + n * r + 16 + 28 + reihen * 32 + bedarf <= 472; };
    auto platz = [&](float bedarf, bool weg) {
      if (passt(rh, 2, bedarf)) return true;
      if (passt(eng, 2, bedarf)) { rh = eng; return true; }
      if (weg && passt(eng, 1, bedarf)) { rh = eng; kurz = true; return true; }
      return false;
    };
    if (!(gezaehlt && platz(hGes + (vollNoetig ? hVoll : 0), true)) && vollDa) platz(50, vollNoetig);
    const float h = kopfH + n * rh + 4, yKarte = y;
    L.karte(12, y, 456, h, 12, C_CARD, C_LINE2);
    if (sp >= 0) {
      geraet(sp, nm, sizeof nm); L.text(24, y + 29, nm, S200, C_TEXT);
      const float te = tempC(w.f[F_TEMP]); uint16_t c; char st[48];
      const char *zust = T(akkuLos(w) ? T_OHNE_AKKU : f.batZustand == 1 ? T_AKKU_LAEDT : f.batZustand == 2 ? T_AKKU_ENTLAEDT : T_AKKU_RUHT);
      snprintf(t, sizeof t, "%s · %s", T(T_WECHSELRICHTER), zust);
      if (!stoerung(w, st, sizeof st, c)) { st[0] = 0; c = C_OK; if (w.hat(F_FAULT) || w.hat(F_ISERR)) snprintf(st, sizeof st, "%s", T(T_KEINE_STOERUNG)); }
      if (Leinwand::breite(t, R150) + Leinwand::breite(st, R150) > 416) snprintf(t, sizeof t, "%s", zust);   // langer Hinweis rechts: nur der Zustand
      L.text(24, y + 53, t, R150, C_MUTED); L.text(456, y + 53, st, R150, c, 2);
      if (!isnan(te)) { snprintf(t, sizeof t, "%d °C", (int)lroundf(te)); L.text(456, y + 29, t, R150, C_MUTED2, 2); }   // oben rechts (Eugen 23.12.)
    }
    const float balken = balkenX(z, n, sp >= 0 ? 90 : 60);
    for (int i = 0; i < n; i++) {
      const float ry = y + kopfH + i * rh;
      if (i || sp >= 0) L.flaeche(sp >= 0 && i ? 58 : 24, (int)ry, sp >= 0 && i ? 398 : 432, 1, C_LINE);
      listenZeile(L, z[i], ry, rh, sp >= 0 ? 54 : 24, sp >= 0, i == n - 1, balken);
    }
    y += h + 12;
    Zeile v[4]; int m = 0;
    // Was gespeichert ist, steht schon oben in Klammern und im Fluss. Hier, was davon bis zur Entladegrenze nutzbar ist (Eugen 26.12.);
    // passt zur Restzeit im Fluss. Mehrere Speicher: jeder mit seiner eigenen Grenze. Anker nennt keine, dort bleibt „Gespeichert“.
    const bool nutzbar = w.hat(F_MINSOC);
    float wh = NAN;
    auto dazu = [&](const Werte &x) {
      const float gr = kapazitaet(x, g); if (!x.da || !x.hat(F_SOC) || gr <= 0) return;
      wh = (isnan(wh) ? 0 : wh) + gr * (nutzbar ? fmaxf(0, x.f[F_SOC] - x.n(F_MINSOC) / 10) : x.f[F_SOC]) / 100;
    };
    if (sp < 0) for (int i = 0; i < anzSp; i++) dazu(g.einzel[i]); else dazu(w);
    v[m].l = T(nutzbar ? T_NUTZBAR : T_GESPEICHERT);
    if (!isnan(wh)) kwhText(wh, v[m].v, 24); else snprintf(v[m].v, 24, "–"); v[m++].c = C_TEXT;
    v[m].l = T(T_VERLUST); fmtW(v[m].v, 24, f.verlust); v[m++].c = C_TEXT;
    v[m].l = T(T_MAX_ABGABE); fmtW(v[m].v, 24, w.f[F_INVMAX]); v[m++].c = C_TEXT;     // der Ladebereich steht als Marken an den Balken (Eugen 29.12.)
    v[m].l = T(T_AUSGANGSLIMIT); fmtW(v[m].v, 24, w.f[F_OUTLIMIT]); v[m++].c = C_TEXT;
    const int vn = istModbusSp(w.produkt) ? 1 : !kurz && y + 80 <= 470 ? 4 : 2;                                 // bei sechs Modulen bleibt nur Platz für eine Reihe
    werteKarte(L, y, v, vn);
    y += 16 + (vn + 1) / 2 * 32 + 12;
    const bool zeigeGes = gezaehlt && y + hGes + (vollNoetig ? hVoll : 0) <= 472, zeigeVoll = vollDa && (!zeigeGes || y + hGes + hVoll <= 472);
    if (gezaehlt && !zeigeGes && sp >= 0) {                               // kleiner Pfeil hinter dem Namen: Antippen zeigt sie auf eigener Seite
      geraet(sp, nm, sizeof nm); weiter(L, 24 + L.breite(nm, S200) + 12, yKarte + 23, 6); knopf(12, (int)yKarte, 456, 62, K_MODUL, -2);
    }
    if (zeigeGes) {
      const float yg = zeigeVoll ? y + 60 : y;
      Zeile q[4]; const int k = gesZeilen(q);
      L.text(24, yg + 12, T(T_GES_SEIT), R140, C_MUTED2);
      werteKarte(L, yg + 20, q, k);
    }
    if (zeigeVoll) {
      const long tage = tagNr(g.datum) - tagNr(alt);
      const bool bald = tage >= 25;
      if (y + 48 <= 470) {
        L.karte(12, y, 456, 48, 12, C_CARD, C_LINE2);
        char tt[24]; tagText(tt, sizeof tt, alt, g.datum);
        L.text(24, y + 29, T(T_ZULETZT_VOLL), R140, C_MUTED);
        const uint16_t vc = tage >= 30 ? C_WARN : bald ? C_HEAT : C_TEXT;
        const float tb = L.text(456, y + 29, tt, S160, vc, 2, true);
        if (bald) L.text(456 - tb - 12, y + 29, T(T_KALIB_BALD), R140, vc, 2);   // in derselben Zeile, sonst fehlte der Hinweis bei vier Speichern (Eugen 29.12.)
      }
    }
    reiter(L);
  }

  // ===================== Verlauf =====================
  void verlauf(Leinwand &L, const Lage &g) {
    kopf(L, g);
    const Verlauf *v = g.verlauf;
    float egal[6]; bool ohneSol = g.w.da && flussVon(g, egal).ohnePv && !(v && v->whSolar >= 5);   // Tage mit echtem Ertrag bleiben vollständig
    // Legende
    float lx = 20;
    // links die Linien an der W-Skala, rechts der Akku an seiner %-Skala (Eugen 9.12.)
    struct { uint16_t c; int t; } leg[3] = {{C_SOLAR, T_SOLAR}, {C_HOME, T_HAUS}, {C_GRID, T_NETZ}};
    bool akku = !e->ohneSp();                                           // Tage, an denen noch ein Speicher da war, bleiben vollständig
    for (int i = 0; !akku && v && v->tag && i < SLOTS; i++) akku = v->soc[i] >= 0;
    // Ein Tipp auf den Namen blendet die Kurve aus und wieder ein; eine bleibt immer stehen
    verlDa = (ohneSol ? 6 : 7) | (akku ? 8 : 0);
    if (!(verlDa & ~verlAus)) verlAus = 0;
    auto zeigt = [&](int i) { return !(verlAus >> i & 1); };
    for (int i = ohneSol; i < 3; i++) {
      L.rund(lx, 46, 9, 9, 3, zeigt(i) ? leg[i].c : C_LINE3);
      const float bw = L.text(lx + 15, 56, T(leg[i].t), N150, zeigt(i) ? C_MUTED2 : C_DIM);
      knopf(lx - 8, 34, bw + 31, 36, K_KURVE, i);
      lx += 15 + bw + 16;
    }
    if (akku) {
      float bw = L.text(460, 56, T(T_AKKU_KURZ), N150, zeigt(3) ? C_MUTED2 : C_DIM, 2); L.rund(460 - bw - 15, 46, 9, 9, 3, zeigt(3) ? C_BAT : C_LINE3);
      knopf(460 - bw - 27, 34, bw + 47, 36, K_KURVE, 3);
    }
    akku = akku && zeigt(3);
    if (verlTag > g.verlTage - 1) verlTag = g.verlTage - 1 < 0 ? 0 : g.verlTage - 1;
    bool heute = verlTag == 0;
    int jetzt = !heute ? SLOTS : g.uhr ? (g.hh * 60 + g.mm) / 5 : -1;   // Vortage: ganzer Tag
    // Tag wählen: ‹ älter · Datum · neuer ›  (ein Monat wird gespeichert)
    {
      char t[32];
      // Nach dem echten Datum: Fehlt ein Tag (Display aus, App nicht offen), ist der vorige nicht „Gestern“
      const long vor = v && v->tag && g.datum > 0 ? tagNr(g.datum) - tagNr((int32_t)v->tag) : verlTag;
      if (heute || vor == 0) snprintf(t, sizeof t, "%s", T(T_HEUTE));
      else if (vor == 1) snprintf(t, sizeof t, "%s", T(T_GESTERN));
      else if (v && v->tag) {
        int j = v->tag / 10000, m = v->tag / 100 % 100, d = v->tag % 100;
        // Wochentag nach Sakamoto, 0 = Sonntag
        static const int TT[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
        int y = j - (m < 3), wt = (y + y / 4 - y / 100 + y / 400 + TT[m - 1] + d) % 7;
        snprintf(t, sizeof t, "%s %02d.%02d.", T(T_WT_MO + (wt + 6) % 7), d, m);
      } else snprintf(t, sizeof t, "–");
      L.text(240, 92, t, S150, C_TEXT, 1);
      bool aelter = verlTag < g.verlTage - 1, neuer = verlTag > 0;
      { float p[6] = {58, 78, 50, 86, 58, 94}; L.polylinie(p, 3, 2.5f, aelter ? C_MUTED2 : C_LINE, false); }
      { float p[6] = {422, 78, 430, 86, 422, 94}; L.polylinie(p, 3, 2.5f, neuer ? C_MUTED2 : C_LINE, false); }
      if (aelter) knopf(20, 70, 90, 40, K_VERL_TAG, 1);
      if (neuer) knopf(370, 70, 90, 40, K_VERL_TAG, -1);
    }
    // Massstab: vier Abschnitte, runde Schritte
    int maxW = 0;
    if (v && v->tag) for (int i = 0; i < SLOTS; i++) {
      int m = zeigt(0) ? v->solar[i] : 0; if (zeigt(1) && v->haus[i] > m) m = v->haus[i]; if (zeigt(2) && v->netz[i] > m) m = v->netz[i];
      if (m > maxW) maxW = m;
    }
    const bool wattDa = (verlDa & ~verlAus & 7) != 0;                    // nur der Akku: keine W-Skala
    static const int SCHRITTE[] = {5, 10, 15, 20, 25, 30, 40, 50, 100, 150, 200, 250, 300, 400, 500, 600, 750, 1000, 1500, 2000, 2500};
    int schritt = 2500;
    for (int s : SCHRITTE) if (s * 4 >= maxW && (s >= 50 || (verlAus & 7))) {   // feine Schritte nur bei ausgeblendeten Kurven
      schritt = s; break; }
    const float X0 = 44, X1 = 432, Y0 = 116, Y1 = 356;
    auto sx = [&](float slot) { return X0 + (X1 - X0) * slot / SLOTS; };
    auto sy = [&](float watt) { return Y1 - (Y1 - Y0) * watt / (schritt * 4.0f); };
    // Nacht: vor dem ersten und nach dem letzten Solarwert
    if (v && v->tag && !ohneSol) {
      int auf = -1, unter = -1;
      for (int i = 0; i < SLOTS; i++) if (v->solar[i] > 5) { if (auf < 0) auf = i; unter = i; }
      if (auf < 0 && jetzt >= 0) L.flaeche((int)X0, (int)Y0, (int)(sx(jetzt) - X0), (int)(Y1 - Y0), C_NACHT);
      if (auf > 0) L.flaeche((int)X0, (int)Y0, (int)(sx(auf) - X0), (int)(Y1 - Y0), C_NACHT);
      if (unter >= 0 && jetzt >= 0 && jetzt - unter >= 6) L.flaeche((int)sx(unter + 1), (int)Y0, (int)(X1 - sx(unter + 1)), (int)(Y1 - Y0), C_NACHT);
    }
    for (int i = 0; i <= 4; i++) {
      float yy = Y0 + i * 60;
      L.flaeche((int)X0, (int)yy, (int)(X1 - X0), 1, i == 4 ? C_LINE : C_LINE2);
      char t[12]; snprintf(t, sizeof t, "%d", schritt * (4 - i));
      if (wattDa) L.text(38, yy + 5, t, R135, C_MUTED, 2);
      // rechts: Ladestand 0 · 50 · 100 % (Eugen 9.12.; nur drei Marken seit 13.12.)
      snprintf(t, sizeof t, "%d", 25 * (4 - i));
      if (akku && i % 2 == 0) L.text(464, yy + 5, t, R135, C_MUTED, 2);
    }
    if (wattDa) L.text(38, Y0 - 9, sprache == 1 ? "[Вт]" : "[W]", R135, C_MUTED, 2);
    if (akku) L.text(464, Y0 - 9, "[%]", R135, C_MUTED, 2);
    static const char *STD[] = {"00", "06", "12", "18", "24"};
    for (int i = 0; i < 5; i++) L.text(X0 + (X1 - X0) * i / 4, 374, STD[i], R135, C_MUTED, i == 4 ? 2 : 0);
    if (!v || !v->tag) {
      L.text(240, 240, T(T_VERLAUF_WARTET), R140, C_MUTED, 1);
    } else {
      // Akku: Ladestand in % als Fläche, rechte Skala (Eugen 9.12.; die Ladeleistung wird nicht mehr gezeigt)
      uint16_t flaeche = mische(C_BAT, C_BG, 64);
      for (int i = 0; akku && i < SLOTS; i++) if (v->soc[i] >= 0) {
        float ya = Y1 - (Y1 - Y0) * v->soc[i] / 100.0f;
        int xa = (int)sx(i), xb = (int)sx(i + 1);
        L.flaeche(xa, (int)ya, xb - xa, (int)(Y1 - ya), flaeche);
      }
      if (!ohneSol && zeigt(0)) kurve(L, v->solar, sx, sy, C_SOLAR);
      if (zeigt(1)) kurve(L, v->haus, sx, sy, C_HOME);
      if (zeigt(2)) kurve(L, v->netz, sx, sy, C_GRID);
      if (heute && jetzt >= 0) {
        float xj = sx(jetzt + 0.5f);
        for (float yy = Y0; yy < Y1; yy += 7) L.flaeche((int)xj, (int)yy, 1, 3, C_MUTED);
        int hz = v->haus[jetzt] >= 0 ? v->haus[jetzt] : (jetzt > 0 ? v->haus[jetzt - 1] : -1);
        if (hz >= 0 && zeigt(1)) L.scheibe(xj, sy(hz), 3.5f, C_HOME);
      }
    }
    // Tagesbilanz: PV-Ertrag, Eigenverbrauch, Einspeisung, aus dem Netz.
    // Einspeisung braucht einen Zähler; ohne steht dort ein Strich.
    struct { int t; float wh; uint16_t c; } bil[4] = {
      {T_PV_ERTRAG, v ? v->whSolar : 0, C_SOLAR}, {T_EIGENVERBRAUCH, v ? v->whHaus : 0, C_HOME},
      {T_EINSPEISUNG, v ? v->whEinsp : -1, C_WARN}, {T_AUS_NETZ, v ? v->whNetz : 0, C_GRID}};   // rot: Grün gehört dem Akku (Eugen 30.12.)
    float kb = ohneSol ? (440 - 2 * 8) / 3.0f : (440 - 3 * 8) / 4.0f;
    for (int i = ohneSol; i < 4; i++) {
      float x = 20 + (i - ohneSol) * (kb + 8);
      L.karte(x, 396, kb, 58, 10, C_CARD, C_LINE2);
      const float wx = x + klemm((kb - Leinwand::breite(T(bil[i].t), R135)) / 2, 4, 10);   // lange Wörter rücken nach links
      const float wb = L.text(wx, 417, T(bil[i].t), R135, C_MUTED); const int nr = tippFuer(T(bil[i].t)); if (nr >= 0) erklaert(L, wx, wx + wb, 417, nr, x, 396, kb, 58);
      char t[24], z[16];
      if (bil[i].wh < 0) snprintf(t, sizeof t, "–");
      else { fmtKomma(z, sizeof z, bil[i].wh / 1000, bil[i].wh < 10000 ? 2 : 1); snprintf(t, sizeof t, "%s %s", z, T(T_KWH)); }   // unter 10 kWh zwei Stellen
      L.text(x + 10, 444, t, S180, bil[i].wh < 0 ? C_MUTED : bil[i].c, 0, true);
    }
    reiter(L);
  }
  static uint16_t mische(uint16_t a, uint16_t b, int t) {   // t/256 von a
    int r = ((a >> 11) * t + (b >> 11) * (256 - t)) >> 8;
    int gg = (((a >> 5) & 63) * t + ((b >> 5) & 63) * (256 - t)) >> 8;
    int bl = ((a & 31) * t + (b & 31) * (256 - t)) >> 8;
    return (uint16_t)((r << 11) | (gg << 5) | bl);
  }
  template <class FX, class FY>
  void kurve(Leinwand &L, const int16_t *d, FX sx, FY sy, uint16_t c) {
    static float p[2 * SLOTS];
    int n = 0;
    for (int i = 0; i <= SLOTS; i++) {
      if (i < SLOTS && d[i] >= 0) { p[2 * n] = sx(i + 0.5f); p[2 * n + 1] = sy(d[i]); n++; continue; }
      if (n == 1) L.scheibe(p[0], p[1], 1.25f, c); else if (n > 1) L.polylinie(p, n, 2.5f, c, false);
      n = 0;
    }
  }

  // ===================== Einstellungen =====================
  // Alles, was antippen ein Fenster öffnet, sieht gleich aus (Eugen 14.12.), 30 px hoch und seit 31.12. im Stil der Auswahlknöpfe:
  // dunkler Grund, Rand und Schrift in der Farbe des Status statt getönter Pille. Grüner Rand gedämpft, damit Gelb und Rot auffallen.
  // farbe = 0: neutraler Wert (weiß, ohne Rand); sonst grün = eingetragen, gelb = fehlt noch, rot = antwortet nicht.
  static const int PH = 30, KR = 9;      // Höhe und Rundung
  float wertPille(Leinwand &L, float bx, float py, float bw, const char *t, uint16_t farbe, bool grau,
                  int knopfArt, int arg = 0) {
    if (bw <= 0) bw = Leinwand::breite(t, R140) + 28;
    L.karte(bx, py, bw, PH, KR, C_CARD2, !farbe ? C_CARD2 : mische(farbe, C_CARD, farbe == C_BAT ? 105 : 220));
    L.text(bx + bw / 2, py + 20, t, R140, grau ? C_MUTED2 : farbe ? farbe : C_TEXT, 1, true);
    knopf(bx - 6, py - 8, bw + 12, PH + 16, (uint8_t)knopfArt, arg);
    return bw;
  }
  void einst(Leinwand &L, const Lage &g) {
    // Kopf wie auf den anderen Hauptseiten (Eugen, 25.11.); kein Zurück-Knopf
    kopf(L, g);
    char b[64];
    // Zwei Zeilen: oben Speicher (Knopf) und Zähler, unten WLAN (Knopf).
    // Speicher- und WLAN-Name sind selbst Knöpfe, wie die Buildnummer:
    // grün = verbunden, rot = keine Antwort; fehlt die Angabe, gelb.
    // Karten wie im Zustand (Eugen 14.12.): 12 px vom Displayrand, Breite 456, Rundung 12, Innenrand 12,
    // 12 px zwischen den Karten, Beschriftungen R140
    float y = 52;
    L.karte(12, y, 456, 126, 12, C_CARD, C_LINE2);
    // pflicht = false: fehlende Angabe grau statt gelb (Zähler ist freiwillig)
    auto pille = [&](float bx, float py, const char *wert, const char *leer, bool da, bool ok, int knopfArt, bool pflicht = true) {
      char t[40]; snprintf(t, sizeof t, "%s", da ? wert : leer);
      while (Leinwand::breite(t, R140) > 190 && strlen(t) > 4) { size_t n = strlen(t); t[n - 4] = 0; strcat(t, "…"); }
      wertPille(L, bx, py, 0, t, da ? (ok ? C_BAT : C_WARN) : pflicht ? C_SOLAR : 0, !da && !pflicht, knopfArt);
    };
    char name[40]; produktName(e->produkt[0] ? e->produkt : g.w.produkt, name, sizeof name);
    bool alleDa = e->mehrAnz == 0 || g.spDa > e->mehrAnz;
    if (e->mehrAnz) { snprintf(name, sizeof name, T(alleDa ? T_N_SPEICHER : T_N_VON_M), alleDa ? 1 + e->mehrAnz : g.spDa, 1 + e->mehrAnz); snprintf(b, sizeof b, "%s", T(T_SPEICHER)); }
    else if (e->ohneSp()) snprintf(b, sizeof b, "%s", T(T_SPEICHER));
    else snprintf(b, sizeof b, "%s · %s", T(T_SPEICHER), !strcmp(e->ip, "ha") ? T(T_HA_UEBER) : e->ip[0] ? e->ip : "–");
    L.text(24, y + 20, b, R140, C_MUTED);
    // Antippen sucht Speicher und Zähler zugleich
    pille(24, y + 27, name, T(e->ohneSp() ? T_OHNE_SP : T_KEIN_SPEICHER), e->ip[0], alleDa && g.alterS >= 0 && g.alterS <= g.altAb, K_SP_AENDERN, !e->ohneSp());
    // Zähler rechts daneben, ebenfalls als Knopf: startet dieselbe Suche
    // (z. B. wenn später ein Zähler nachgerüstet wird)
    L.text(270, y + 20, T(T_ZAEHLER), R140, C_MUTED);
    pille(270, y + 27, T(T_ZAEHLER_NAME), T(T_ZAEHLER_SUCHEN), e->zaehler[0], !isnan(g.zaehler), K_SP_AENDERN, false);
    L.flaeche(24, (int)y + 63, 432, 1, C_LINE);   // 6 px unter der Pille, oben wie unten gleich
    L.text(24, y + 83, T(T_WLAN), R140, C_MUTED);
    pille(24, y + 90, e->ssid, T(T_KEIN_WLAN), e->ssid[0], g.wlanOk, K_WLAN_AENDERN);
    // Rechts daneben die Firmware als Knopf: grün = aktuell, gelb = neues Build da
    // Während der Prüfung (beim Öffnen der Einstellungen) sieht man es hier (Eugen 6.12.)
    if (g.updStatus == 1) { snprintf(b, sizeof b, "%s · %s", T(T_FIRMWARE), T(T_PRUEFE)); if (L.breite(b, R140) > 186) snprintf(b, sizeof b, "%s", T(T_PRUEFE)); L.text(270, y + 83, b, R140, C_MUTED); }
    else L.text(270, y + 83, T(T_FIRMWARE), R140, C_MUTED);
    {
      bool neu = g.updBuild > g.build;
      char fw[20]; fwName(fw, sizeof fw, neu ? g.updBuild : g.build);
      if (neu) snprintf(b, sizeof b, T(T_UPD_PILLE), fw); else snprintf(b, sizeof b, "%s", fw);
      wertPille(L, 270, y + 90, 0, b, neu ? C_SOLAR : C_BAT, false, K_UPDATE);
    }
    // Modulleistung und Kapazität
    y = 190;
    modulKarte(L, g, y, 12, 456, true);   // PV-Eingänge und Akku-Kapazität in einer Reihe (die PLZ wohnt jetzt beim Land)
    // Sprache, Land mit PLZ, Helligkeit – erst das Land, dann die PLZ (wie in der App)
    y = 294;
    L.karte(12, y, 456, 174, 12, C_CARD, C_LINE2);
    L.text(24, y + 31, T(T_SPRACHE), R140, C_MUTED);
    blaetterKnopf(L, y + 10, SPRACHEN[sprache % SPRACHEN_ANZ], K_SPRACHE, 456);
    L.text(24, y + 71, T(T_ZEITZONE), R140, C_MUTED);
    { const Zone &z = ZONEN[e->zone % ZONEN_ANZ]; blaetterKnopf(L, y + 50, landName(z), K_LAND, 456); }
    // PLZ direkt unter dem Land; rechts daneben, wie viele Stellen das Land hat
    L.text(24, y + 113, T(T_PLZ_KURZ), R140, C_MUTED);
    wertPille(L, 150, y + 94, 145, e->plz[0] ? e->plz : "–", e->plz[0] ? C_BAT : C_SOLAR, false, K_FELD, 6);   // wie PV: gelb = noch nicht eingetragen
    L.text(456, y + 113, T(plzStellen(e->zone) == 4 ? T_PLZ_4 : T_PLZ_5), R135, C_DIM, 2);
    L.text(24, y + 149, T(T_HELL_NACHT), R140, C_MUTED);
    snprintf(b, sizeof b, T(T_HELL_FMT), e->nachtHell); L.text(456, y + 149, b, R140, C_MUTED2, 2);
    L.rund(24, y + 160, 432, 6, 3, C_CARD2);
    L.rund(24, y + 160, fmaxf(6, 432 * e->nachtHell / 100.0f), 6, 3, C_BAT);
    knopf(14, y + 134, 452, 40, K_REGLER);
    reiter(L);
  }
  // Blätterknopf „‹ Name ›“ für Sprache und Land – beliebig viele Einträge
  // rechts = rechte Kante: Einstellungen 456 (Karte wie im Zustand), Einrichtung 446
  void blaetterKnopf(Leinwand &L, float ry, const char *name, int knopfArt, float rechts = 446) {
    float bx = 150, bw = rechts - bx;
    L.rund(bx, ry, bw, 34, 8, C_LINE);
    L.rund(bx + 1, ry + 1, bw - 2, 32, 7, C_CARD2);
    L.text(bx + bw / 2, ry + 22, name, S150, C_TEXT, 1);
    for (int s = -1; s <= 1; s += 2) {
      float cx = s < 0 ? bx + 22 : bx + bw - 22;
      float p[6] = {cx - 4 * s, ry + 10, cx + 4 * s, ry + 17, cx - 4 * s, ry + 24};
      L.polylinie(p, 3, 2.4f, C_MUTED2, false);
      knopf(s < 0 ? bx - 6 : bx + bw - 66, ry - 6, 72, 46, (uint8_t)knopfArt, s < 0 ? 0 : 1);
    }
  }
  // Fließtext mit Zeilenumbruch an Wortgrenzen
  float umbruch(Leinwand &L, float x, float y, float breit, const char *t, const Schrift &f, uint16_t c, bool zeichnen = true) {
    char z[128]; int n = 0; const char *p = t;
    while (*p) {
      const char *w = p; while (*w && *w != ' ') w++;          // nächstes Wort
      char probe[128]; snprintf(probe, sizeof probe, "%.*s%s%.*s", n, z, n ? " " : "", (int)(w - p), p);
      if (n && Leinwand::breite(probe, f) > breit) { z[n] = 0; if (zeichnen) L.text(x, y, z, f, c); y += f.asc + f.desc + 6; n = 0; continue; }
      n = snprintf(z, sizeof z, "%s", probe); if (n >= (int)sizeof z) n = sizeof z - 1;
      p = *w ? w + 1 : w;
    }
    if (n) { z[n] = 0; if (zeichnen) L.text(x, y, z, f, c); }
    return y;
  }

  // Solange gesucht wird: ein Ring wie der Akku im Fluss, auf dem ein Bogen kreist –
  // sonst wirkt der Monitor wie hängengeblieben (Eugen 6.12.). Die Seite steht still,
  // nur das kleine Feld des Rings wird neu gezeichnet (wie die Striche im Fluss).
  static const int PKT_X = 200, PKT_Y = 280, PKT_W = 80, PKT_H = 80;
  static void suchPunkte(Leinwand &L, uint32_t ms) {
    const float cx = PKT_X + PKT_W / 2, cy = PKT_Y + PKT_H / 2, r = 32, st = 7;
    float a = (ms * 3 / 10) % 360;                    // eine Umdrehung in 1,2 s
    L.scheibe(cx, cy, r, C_BATBG);
    L.ring(cx, cy, r, st, C_BATLN);
    L.bogen(cx, cy, r, st, a, a + 90, C_BAT);
  }
  void suchkreis(Leinwand &L, const char *text) {
    suchAnim = true;
    suchPunkte(L, 0);
    L.text(240, 220, text, R150, C_MUTED, 1);
  }

  // ===================== Fenster „Neu seit Build …“ =====================
  // Je Build: Überschrift „Build 40“, darunter die Punkte mit Gedankenstrich (Eugen 7.12.).
  // Blätter werden nach Höhe gefüllt; ein Build wird nicht über zwei Blätter geteilt.
  float neuBlock(Leinwand &L, const Lage &g, int i, float y, bool zeichnen) {
    char b[24]; fwName(b, sizeof b, g.neuNr[i]);
    if (zeichnen) L.text(36, y, b, S150, C_SOLAR);
    y += 26;
    const char *p = g.neuText[i][sprache % 5];
    while (*p) {
      const char *e = strchr(p, ';'); int n = e ? (int)(e - p) : (int)strlen(p);
      char punkt[Lage::NEU_LEN]; snprintf(punkt, sizeof punkt, "%.*s", n, p);
      char *q = punkt; while (*q == ' ') q++;
      if (*q) {
        if (zeichnen) L.text(40, y, "–", R150, C_MUTED2);
        y = umbruch(L, 62, y, 382, q, R150, C_TEXT, zeichnen) + 24;
      }
      p += n; if (*p == ';') p++;
    }
    return y + 8;
  }
  void neuFenster(Leinwand &L, const Lage &g) {
    char b[64];
    L.karte(14, 18, 452, 444, 12, C_CARD, C_LINE2);
    { char fw[20]; fwName(fw, sizeof fw, g.build); snprintf(b, sizeof b, T(T_NEU_SEIT), fw); }
    L.text(36, 60, b, S200, C_TEXT);
    const float OBEN = 100, UNTEN = 384;
    // Blätter bestimmen: start[s] = erster Build auf Blatt s
    int start[Lage::NEU_MAX + 1], seiten = 0; float y = OBEN;
    for (int i = 0; i < g.neuAnz; i++) {
      float h = neuBlock(L, g, i, 0, false);
      if (i == 0 || y + h > UNTEN) { start[seiten++] = i; y = OBEN; }
      y += h;
    }
    if (!seiten) start[seiten++] = 0;
    start[seiten] = g.neuAnz;
    if (neuSeite >= seiten) neuSeite = seiten - 1;
    y = OBEN;
    for (int i = start[neuSeite]; i < start[neuSeite + 1]; i++) y = neuBlock(L, g, i, y, true);
    if (g.neuMehr && neuSeite == seiten - 1) { snprintf(b, sizeof b, T(T_UND_WEITERE), g.neuMehr); L.text(36, y, b, R135, C_MUTED); }
    // unten: blättern und schließen
    if (seiten > 1) {
      for (int r = 0; r < 2; r++) {                         // ‹ und › als gezeichnete Winkel
        bool an = r ? neuSeite < seiten - 1 : neuSeite > 0;
        float x = r ? 164 : 30, cx = x + 28, d = r ? 1 : -1;
        taste(L, x, 396, 56, 48, "", S200, C_CARD2, C_TEXT, an ? K_NEU_BL : 0, r);
        float p[6] = {cx - 5 * d, 410, cx + 5 * d, 420, cx - 5 * d, 430};
        L.polylinie(p, 3, 2.6f, an ? C_TEXT : C_DIM, false);
      }
      snprintf(b, sizeof b, "%d / %d", neuSeite + 1, seiten); L.text(125, 427, b, R150, C_MUTED, 1);
    }
    taste(L, 236, 396, 214, 48, T(T_SCHLIESSEN), S200, C_BAT, C_ONBAT, K_NEU_ZU, 0);
  }

  // ===================== Einrichten: Sprache und Land (Schritt 1) =====================
  // Beim ersten Start vor dem WLAN – so ist alles Weitere gleich in der eigenen Sprache.
  void start(Leinwand &L, const Lage &g) {
    char s1[32]; snprintf(s1, sizeof s1, T(T_SCHRITT), 1);
    titel(L, T(T_START_T), s1, false);
    drehKnopf(L, 286, 22);
    float y = 92;
    L.karte(20, y, 440, 142, 11, C_CARD, C_LINE2);
    L.text(34, y + 31, T(T_SPRACHE), R135, C_MUTED);
    blaetterKnopf(L, y + 10, SPRACHEN[sprache % SPRACHEN_ANZ], K_SPRACHE);
    L.text(34, y + 71, T(T_ZEITZONE), R135, C_MUTED);
    { const Zone &z = ZONEN[e->zone % ZONEN_ANZ]; blaetterKnopf(L, y + 50, landName(z), K_LAND); }
    L.text(34, y + 113, T(T_PLZ_KURZ), R135, C_MUTED);
    wertPille(L, 150, y + 94, 145, e->plz[0] ? e->plz : "–", e->plz[0] ? C_BAT : C_SOLAR, false, K_FELD, 6);
    L.text(446, y + 113, T(plzStellen(e->zone) == 4 ? T_PLZ_4 : T_PLZ_5), R135, C_DIM, 2);
    umbruch(L, 34, 268, 412, T(T_START_INFO), R140, C_MUTED);
    taste(L, 20, 412, 440, 52, T(T_WEITER), S200, C_BAT, C_ONBAT, K_WEITER_START, 0);
  }

  // ===================== Einrichten: Meine Anlage (Schritt 5) =====================
  // Nach der Speicherwahl: Modulleistung je Eingang und Akku. Die Zahl der Eingänge
  // und die Akkugröße kommen, sobald der Speicher antwortet, aus seinem Bericht.
  // Karte Modulleistung je Eingang + Akku (Wh) – in den Einstellungen und in Schritt 5 der Einrichtung
  // x0/w: Einstellungen wie der Zustand (12/456), Einrichtung wie ihre übrigen Elemente (20/440)
  // Schalter „Solar“ (Eugen 31.12.: Felder öffnen eine Eingabe, der Schieber schaltet um), rechte Kante rx, 26 px hoch; gibt die Breite zurück
  float solarPille(Leinwand &L, float rx, float y, int s) {
    const bool aus = solarWeg(s); const float my = y + 13, sx = rx - 36, pw = 36 + 8 + Leinwand::breite(T(T_SOLAR), R135), px = rx - pw;
    L.text(sx - 8, my + 5, T(T_SOLAR), R135, aus ? C_MUTED : C_MUTED2, 2);
    L.karte(sx, my - 10, 36, 20, 10, aus ? C_CARD2 : mische(C_BAT, C_CARD, 45), aus ? C_LINE3 : mische(C_BAT, C_CARD, 105));   // Rand wie bei den Feldern
    L.scheibe(aus ? sx + 10 : sx + 26, my, 6, aus ? C_DIM : mische(C_BAT, C_CARD, 200));
    erklaert(L, px, sx - 8, my + 5, 0, px - 10, y - 8, sx - px + 4, 42);   // das Wort erklärt, der Schieber schaltet
    knopf(sx - 6, y - 8, 52, 42, K_SOLAR, s);
    return pw;
  }
  // „Akku gesamt [Wh]“ (André, Eugen 23.12.: gemeint ist die ganze Anlage, nicht ein Modul). Breiter als das Feld: rechtsbündig,
  // bis an die Beschriftung des Eingangs davor; passt auch das nicht, die kurze Fassung.
  void akkuLabel(Leinwand &L, float x, float y, float fw, int pv) {
    char b[24]; snprintf(b, sizeof b, T(T_MP_PV), pv);
    const float w = Leinwand::breite(T(T_AKKU_GES), R135), frei = pv ? fw + 8 + fw - Leinwand::breite(b, R135) - 10 : fw;
    if (!pv || w <= fw) L.text(x, y, T(T_AKKU_GES), R135, C_MUTED);        // ohne Eingänge ist rechts Platz
    else if (w <= frei) L.text(x + fw, y, T(T_AKKU_GES), R135, C_MUTED, 2);
    else L.text(x, y, T(T_AKKU_WH), R135, C_MUTED);
  }
  void modulKarte(Leinwand &L, const Lage &g, float y, float x0 = 12, float bw = 456, bool pillen = false) {
    char b[48], c[24];
    L.karte(x0, y, bw, pillen ? 92 : 100, 12, C_CARD, C_LINE2);   // wie im Zustand (Eugen 14.12.)
    if (spAnz(g) > 1 || shAnz(g)) {                               // mehrere Speicher oder ein Shelly: eigene Seite mit je einer Karte
      int wp = 0; bool alle = true;
      for (int s = 0; s < spAnz(g); s++) for (int i = 0; i < pvSicht(g, s); i++) { wp += wpVon(s, i); if (i < 4 && !((e->ges(s) >> i) & 1)) alle = false; }
      for (int i = 0; i < shAnz(g); i++) { wp += e->sh[i].wp; if (!(e->sh[i].ges & 1)) alle = false; }
      L.text(x0 + 12, y + (pillen ? 20 : 22), T(T_ANLAGE_T), R135, C_MUTED2);
      L.text(x0 + 12, y + (pillen ? 44 : 46), T(T_MODULLEISTUNG), R135, C_MUTED);
      snprintf(c, sizeof c, T(T_N_SPEICHER), spAnz(g));
      if (wp && spAnz(g) < 2) snprintf(b, sizeof b, "%d %s", wp, wpEinheit());
      else if (wp) snprintf(b, sizeof b, "%d %s · %s", wp, wpEinheit(), c); else snprintf(b, sizeof b, "%s: %s", T(T_SOLAR), T(T_AUS));
      float w2 = (bw - 24 - 12) / 2;
      wertPille(L, x0 + 12, y + 50, w2 + 20, b, wp ? (alle ? C_BAT : C_SOLAR) : 0, !wp, K_MODULE);
      if (e->ohneSp()) return;
      akkuLabel(L, x0 + bw - 12 - (w2 - 20), y + (pillen ? 44 : 46), w2 - 20, 0);
      snprintf(b, sizeof b, "%d", capWert(g));
      wertPille(L, x0 + bw - 12 - (w2 - 20), y + 50, w2 - 20, b, capOk(g) ? C_BAT : C_SOLAR, false, K_FELD, 4);
      return;
    }
    int z = pvZahl(g.w), n = pvAlle(g) ? (z > 4 ? 4 : z) : 0;
    L.text(x0 + 12, y + (pillen ? 20 : 22), T(n ? T_MODULLEISTUNG : T_ANLAGE_T), R135, C_MUTED2);   // Kartenname wie im Zustand
    if (z || (e->gesetzt & FREMD_PV)) solarPille(L, x0 + bw - 12, y + (pillen ? 2 : 4), 0);   // AC-Speicher: nur bei erkannter Dachanlage zu schalten
    float fw = n ? (bw - 24 - n * 8.0f) / (n + 1) : 120;
    for (int i = 0; i <= n; i++) {
      float x = x0 + 12 + i * (fw + 8);
      if (i < n) { snprintf(b, sizeof b, T(T_MP_PV), i + 1); L.text(x, y + (pillen ? 44 : 46), b, R135, C_MUTED); snprintf(b, sizeof b, "%d", e->peaks[i]); }   // Einheit je Eingang (Eugen 6.12.)
      else { akkuLabel(L, x, y + (pillen ? 44 : 46), fw, n); snprintf(b, sizeof b, "%d", capWert(g)); }
      // grün = eingetragen bzw. aus der App, gelb = Vorgabe der Firmware (Eugen 14.12.)
      bool ges = i < n ? (e->gesetzt >> i) & 1 : capOk(g);
      wertPille(L, x, y + (pillen ? 50 : 56), fw, b, ges ? C_BAT : C_SOLAR, false, K_FELD, i < n ? i : 4);
    }
  }
  // „Wp“ / „Вт“ / „Wc“ aus der Feldbeschriftung „PV%d [Wp]“
  static const char *wpEinheit() {
    static char z[8]; const char *a = strchr(T(T_MP_PV), '['); snprintf(z, sizeof z, "%s", a ? a + 1 : "Wp");
    char *e2 = strchr(z, ']'); if (e2) *e2 = 0; return z;
  }
  // Modulleistung bei mehreren Speichern: je Speicher eine Karte mit seinen Eingängen. Aktuelle Wattzahl und IP
  // helfen, gleiche Modelle auseinanderzuhalten (Eugen 20.12.)
  // Dieselbe Seite über den Solarkreis: zum Ansehen (Patrizia 28.12.), auch vom Tisch aus lesbar. Nur die Leistung, so groß wie möglich:
  // keine Balken und keine Modulleistung, Eingänge mit 0 Wp fehlen wie im Fluss. Ändern über die Einstellungen (Eugen 28.12., 19:06) oder mit einem Tipp auf die Tabelle.
  // „5 · Shelly Plug S“: Quellen zählen hinter den Speichern weiter, damit alle eine Nummer haben (Eugen 28.12.)
  void shName(char *b, int max, int nSp, int nSh, int i) const {
    const char *n = e->sh[i].name[0] ? e->sh[i].name : "Shelly";
    if (nSp + nSh > 1) snprintf(b, max, "%d \xC2\xB7 %s", nSp + i + 1, n); else snprintf(b, max, "%s", n);
  }
  void solarSeite(Leinwand &L, const Lage &g) {
    titel(L, T(T_QUELLEN), nullptr, true);
    float pw[6]; const Fluss f = flussVon(g, pw); char b[64], c[40];
    fmtW(b, sizeof b, f.solar); L.text(456, 44, b, S220, f.solar > 2 ? C_SOLAR : C_MUTED, 2, true);
    const int nSp = spAnz(g), nSh = shAnz(g);
    if (!ohneEinst) knopf(12, 60, 456, 412, K_MODULE);                      // Tipp auf die Tabelle: Modulleistung ändern (Patrizia 29.12.)
    auto pvAnz = [&](int s) { const Werte &w = quelle(g, s); const int z = pvZahl(w); return pvSicht(g, s) || (stummNeu(w) && !solarWeg(s)) ? (z > 4 ? 4 : z) : 0; };
    auto leer = [&](int s, int i) { for (int k = 0; k < pvAnz(s); k++) if (!pvLeer(g, s, k)) return pvLeer(g, s, i); return false; };   // alle 0 Wp: nichts ausblenden, wie im Fluss
    // Zwei Gruppen (Eugen 28.12.): die Speicher als Tabelle, PV1 bis PV4 stehen in ihrem Kopf und gelten nur dort, darunter die
    // weiteren Quellen. Durchnummeriert über beide. Fehlt ein Eingang oder hat er 0 Wp, bleibt sein Platz leer; hat ihn keiner, fehlt auch die Spalte.
    auto rand = [](int spalte) { return 118 + spalte * 84.5f; };          // rechte Kante je Spalte: PV1 bis PV4, dann die Summe
    const float LUFT = 10; uint8_t spalten = 0;
    for (int s = 0; s < nSp; s++) for (int i = 0; i < pvAnz(s); i++) if (!leer(s, i) && pvAb(g, s) + i <= 4) spalten |= 1 << (pvAb(g, s) + i - 1);
    const bool nummer = nSp + nSh > 1; const float KOPF = spalten ? 30 : 0;   // ohne Überschriften, nur ein Abstand (Patrizia 29.12.)
    const float frei = 412 - KOPF - (nSh && nSp ? LUFT : 0);
    const bool paar = nSp * 64 + nSh * 42 > frei; const int rSh = paar ? (nSh + 1) / 2 : nSh;   // zu viele: je zwei Quellen in einer Zeile
    const float hSh = klemm(frei / (nSp * 1.6f + rSh), 42, 54), hS = nSp ? klemm((frei - rSh * hSh) / nSp, 58, 84) : 0; float y = 60;
    auto kuerze = [&](const Schrift &s, float bis) {                         // zu lang: am Ende „…“
      if (Leinwand::breite(b, s) <= bis) return;
      size_t n = strlen(b); if (n > sizeof b - 4) n = sizeof b - 4;
      do { while (n && (b[--n] & 0xC0) == 0x80) {} while (n && b[n - 1] == ' ') n--; strcpy(b + n, "\xE2\x80\xA6"); } while (n > 1 && Leinwand::breite(b, s) > bis);
    };
    // Watt 16, Namen und Spalten 12 Bildpunkte hoch (Eugen 28.12., 22:36: lieber kleinere Zahlen und lesbare Namen, möglichst nichts mit 9).
    // Größte Schrift, in der der Wert in die Breite passt
    auto gross = [&](const char *t, float bis) -> const Schrift & { const Schrift *S[] = {&S220, &S200, &S180, &S160}; for (const Schrift *q : S) if (Leinwand::breite(t, *q) <= bis) return *q; return S150; };
    const Schrift *sf = &S220;                                             // alle PV-Werte gleich groß: die größte Schrift, die für jeden passt
    for (int s = 0; s < nSp; s++) for (int i = 0; i < pvAnz(s); i++) { fmtW(b, sizeof b, pvWatt(g, s, i)); const Schrift &q = gross(b, 80); if (q.gross < sf->gross) sf = &q; }
    if (nSp) {
      L.karte(12, y, 456, KOPF + nSp * hS, 12, C_CARD, C_LINE3);
      if (spalten) { L.rund(13, y + 1, 454, KOPF + 6, 11, C_CARD2); L.rund(13, y + KOPF, 454, 12, 0, C_CARD); }
      y += KOPF;
      for (int k = 0; k < 4; k++) if (spalten >> k & 1) { snprintf(b, sizeof b, "PV%d", k + 1); L.text(rand(k), y - 9, b, R140, C_MUTED2, 2); }
      if (spalten) L.text(rand(4), y - 9, T(T_SUMME), R140, C_TEXT, 2);
    }
    for (int s = 0; s < nSp; s++, y += hS) {
      const Werte &w = quelle(g, s);
      const int z = pvZahl(w), n = pvAnz(s);
      if (s) L.linie(24, y, 456, y, 1, C_LINE3);
      const char *pr = w.produkt[0] ? w.produkt : s ? e->mehr[s - 1].produkt : e->produkt;
      produktName(pr, c, sizeof c); if (nummer) snprintf(b, sizeof b, "%d \xC2\xB7 %s", s + 1, c); else snprintf(b, sizeof b, "%s", c);
      L.text(24, y + 23, b, R160, C_TEXT);
      if (!n) { L.text(24, y + hS - 15, T(z ? T_SOLAR_WEG : T_KEIN_PV), R160, C_MUTED); continue; }
      for (int i = 0; i < n; i++) {
        const int pv = pvAb(g, s) + i; if (leer(s, i) || pv > 4) continue;
        const float watt = pvWatt(g, s, i);
        fmtW(b, sizeof b, watt); L.text(rand(pv - 1), y + hS - 12, b, *sf, watt > 2 ? C_SOLAR : C_MUTED, 2, true);
      }
      // Zeilensumme in eigener Spalte und gleich groß (Patrizia 28.12.); weiß, denn Grün steht überall für den Akku. Darüber steht die Gesamtsumme.
      const float ges = w.da ? w.f[F_SOLAR] : NAN; fmtW(b, sizeof b, ges); L.text(rand(4), y + hS - 12, b, *sf, ges > 2 ? C_TEXT : C_MUTED, 2, true);
    }
    if (!nSh) return;
    if (nSp) y += LUFT;
    L.karte(12, y, 456, rSh * hSh, 12, C_CARD, C_LINE3);
    if (paar) L.linie(246, y + 1, 246, y + rSh * hSh - 1, 1, C_LINE3);
    for (int i = 0; i < nSh; i++) {                                      // Shelly, DTU, Fronius, Plug: eine Zeile
      const float watt = shWert(g, i), x0 = paar && i % 2 ? 258 : 24, re = paar && !(i % 2) ? 234 : 456, yz = y + (paar ? i / 2 : i) * hSh;
      if (paar ? i > 1 && i % 2 == 0 : i > 0) L.linie(24, yz, 456, yz, 1, C_LINE3);
      shName(b, sizeof b, nSp, nSh, i);
      char wt[16]; fmtW(wt, sizeof wt, watt); const Schrift &sw = gross(wt, paar ? 92 : 130); const float platz = re - x0 - Leinwand::breite(wt, sw) - 8;
      const Schrift &sn = Leinwand::breite(b, R160) <= platz ? R160 : R140; kuerze(sn, platz);   // paarweise ist es eng: erst kleiner, dann kürzen; links endet die Zahl unter PV2
      L.text(x0, yz + hSh / 2 + 6, b, sn, C_TEXT);
      L.text(re, yz + hSh / 2 + 8, wt, sw, watt > 2 ? C_TEXT : C_MUTED, 2, true);
    }
  }
  void moduleSeite(Leinwand &L, const Lage &g) {
    if (!einrichtung && ((modVonFluss && !modAendern) || ohneEinst)) { solarSeite(L, g); return; }
    titel(L, T(T_MODULLEISTUNG), nullptr, true);
    char b[64], c[40];
    int nSp = spAnz(g), nSh = shAnz(g); bool eng = nSp * 112 + nSh * 68 > 376;   // drei Speicher und zwei Shellys passen nur enger
    bool knapp = nSp * 100 + nSh * 56 > 412;                         // vier Speicher und ein Shelly: PV-Nummer in die Pille, keine Live-Watt
    float y0 = eng ? 68 : 92, hS = knapp ? 66 : eng ? 94 : 100, luft = eng ? 6 : 12;
    const bool paar = nSp * 72 + nSh * 56 > 412;                     // drei Speicher und vier Shellys: je zwei Shellys in einer Zeile
    for (int i = 0; paar && i < nSh; i++) {
      const Einst::Sh &x = e->sh[i]; float x0 = 12 + (i % 2) * 231, y = y0 + nSp * (hS + luft) + (i / 2) * (50 + luft);
      L.karte(x0, y, 225, 50, 12, C_CARD, C_LINE2);
      shName(b, sizeof b, nSp, nSh, i);
      while (Leinwand::breite(b, R140) > 100 && strlen(b) > 4) { size_t n = strlen(b) - 1; while (n && (b[n] & 0xC0) == 0x80) n--; b[n] = 0; }
      L.text(x0 + 10, y + 22, b, R140, C_TEXT); L.text(x0 + 10, y + 40, x.ip, R135, C_MUTED);
      snprintf(b, sizeof b, "%d %s", x.wp, wpEinheit());
      wertPille(L, x0 + 125, y + 10, 92, b, x.ges & 1 ? C_BAT : C_SOLAR, false, K_FELD, (SP_MAX + i) * 16);
    }
    for (int i = 0; !paar && i < nSh; i++) {                     // Quelle: Name, IP daneben wie bei den Speichern (Patrizia 28.12.), Watt und Modulleistung
      const Einst::Sh &x = e->sh[i]; float y = y0 + nSp * (hS + luft) + i * (50 + luft);
      L.karte(12, y, 456, 50, 12, C_CARD, C_LINE2);
      fmtW(c, sizeof c, shWert(g, i)); L.text(340, y + 31, c, R140, C_SOLAR, 2);
      const float bis = 340 - Leinwand::breite(c, R140) - 10 - Leinwand::breite(x.ip, R135) - 10 - 24;
      shName(b, sizeof b, nSp, nSh, i);
      while (Leinwand::breite(b, S150) > bis && strlen(b) > 4) { size_t n = strlen(b) - 1; while (n && (b[n] & 0xC0) == 0x80) n--; b[n] = 0; }
      const float xn = 24 + L.text(24, y + 31, b, S150, C_TEXT) + 10; L.text(xn, y + 31, x.ip, R135, C_MUTED);
      snprintf(b, sizeof b, "%d %s", x.wp, wpEinheit());
      wertPille(L, 354, y + 10, 102, b, x.ges & 1 ? C_BAT : C_SOLAR, false, K_FELD, (SP_MAX + i) * 16);
    }
    for (int s = 0; s < nSp; s++) {
      const Werte &w = quelle(g, s); float y = y0 + s * (hS + luft);
      int z = pvZahl(w), n = pvSicht(g, s) || (stummNeu(w) && !solarWeg(s)) ? (z > 4 ? 4 : z) : 0;
      L.karte(12, y, 456, hS, 12, C_CARD, C_LINE2);
      const char *pr = w.produkt[0] ? w.produkt : s ? e->mehr[s - 1].produkt : e->produkt;
      produktName(pr, c, sizeof c); if (nSp > 1) snprintf(b, sizeof b, "%d · %s", s + 1, c); else snprintf(b, sizeof b, "%s", c);
      float bis = 456 - (z || (s == 0 && (e->gesetzt & FREMD_PV)) ? solarPille(L, 456, y + (knapp ? 3 : 8), s) + 10 : 0);
      const float yn = y + (knapp ? 22 : 26); float x = 24 + L.text(24, yn, b, S150, C_TEXT) + 10;
      const char *ip = s ? e->mehr[s - 1].ip : e->ip; if (!strcmp(ip, "ha")) ip = "";
      if (x + Leinwand::breite(ip, R135) <= bis) L.text(x, yn, ip, R135, C_MUTED);
      if (!n) { L.text(24, y + (knapp ? 52 : 72), T(z ? T_SOLAR_WEG : T_KEIN_PV), R140, C_MUTED); continue; }
      const float fw = (432 - (n - 1) * 8.0f) / n;
      for (int i = 0; i < n; i++) {
        x = 24 + i * (fw + 8);
        if (knapp) {
          snprintf(b, sizeof b, n > 2 ? "PV%d · %d" : "PV%d · %d %s", pvAb(g, s) + i, e->wp(s)[i], wpEinheit());
          wertPille(L, x, y + 33.5f, fw, b, (e->ges(s) >> i) & 1 ? C_BAT : C_SOLAR, false, K_FELD, s * 16 + i); continue;
        }
        snprintf(b, sizeof b, "PV%d", pvAb(g, s) + i); L.text(x, y + 52, b, R135, C_MUTED);
        fmtW(b, sizeof b, pvWatt(g, s, i));
        L.text(x + fw, y + 52, b, R135, C_SOLAR, 2);
        snprintf(b, sizeof b, "%d %s", e->wp(s)[i], wpEinheit());
        wertPille(L, x, y + 60, fw, b, (e->ges(s) >> i) & 1 ? C_BAT : C_SOLAR, false, K_FELD, s * 16 + i);
      }
    }
  }
  void anlage(Leinwand &L, const Lage &g) {
    char s1[32]; snprintf(s1, sizeof s1, T(T_SCHRITT), 6);
    titel(L, T(T_ANLAGE_T), s1, false);
    float y = 92;
    modulKarte(L, g, y, 20, 440);
    umbruch(L, 34, 228, 412, T(e->ohneSp() ? T_ANLAGE_OHNE : T_ANLAGE_INFO), R140, C_MUTED);
    taste(L, 20, 412, 440, 52, T(T_FERTIG), S200, C_BAT, C_ONBAT, K_FERTIG, 0);
  }

  // ===================== WLAN wählen =====================
  void balken(Leinwand &L, float x, float yu, int rssi) {
    int lvl = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -75 ? 2 : 1;
    for (int i = 0; i < 4; i++) { float h = 6 + 4 * i; L.rund(x + i * 5, yu - h, 3, h, 1, i < lvl ? C_BAT : C_LINE3); }
  }
  void netze(Leinwand &L, const Lage &g) {
    char unter[64], s1[32], s2[40];
    snprintf(s1, sizeof s1, T(T_SCHRITT), 2);
    if (g.scanLaeuft) snprintf(unter, sizeof unter, "%s · %s", s1, T(T_SUCHE_NETZE));
    else { snprintf(s2, sizeof s2, T(T_NETZE_GEFUNDEN), g.netzAnz); snprintf(unter, sizeof unter, "%s · %s", s1, s2); }
    titel(L, T(T_WLAN_WAEHLEN), unter, !einrichtung);
    drehKnopf(L, einrichtung ? 286 : 380, 22);   // steht das Bild falsch herum? gleich hier drehen
    if (g.scanLaeuft) {
      suchkreis(L, T(T_SUCHE_NETZE));
      taste(L, 20, 372, 215, 52, T(T_NEU_SUCHEN), R150, C_CARD, C_DIM, 0, 0);     // während der Suche ohne Wirkung
      taste(L, 245, 372, 215, 52, T(T_NAME_EINTIPPEN), R150, C_CARD, C_MUTED2, K_NAME, 0);
      L.text(240, 456, T(T_NUR24), R135, C_DIM, 1);
      return;
    }
    int start = netzSeite * 4;
    if (start >= g.netzAnz) { netzSeite = 0; start = 0; }
    for (int i = 0; i < 4 && start + i < g.netzAnz; i++) {
      const Netz &n = g.netze[start + i];
      float y = 88 + i * 66;
      L.karte(20, y, 440, 56, 11, C_CARD, C_LINE2);
      L.text(36, y + 34, n.ssid, R160, C_TEXT);
      if (n.offen) L.text(390, y + 34, T(T_OFFEN), R135, C_DIM, 2);
      balken(L, 413, y + 37, n.rssi);
      knopf(20, y, 440, 56, K_NETZ, start + i);
    }
    bool mehr = g.netzAnz > 4;
    taste(L, 20, 372, 215, 52, T(mehr ? T_WEITERE : T_NEU_SUCHEN), R150, C_CARD, C_MUTED2, mehr ? K_WEITERE : K_NEU_NETZE, 0);
    taste(L, 245, 372, 215, 52, T(T_NAME_EINTIPPEN), R150, C_CARD, C_MUTED2, K_NAME, 0);
    L.text(240, 456, T(T_NUR24), R135, C_DIM, 1);
  }

  // ===================== Tastatur =====================
  void tastatur(Leinwand &L, const Lage &g) {
    char unter[80], s1[32];
    snprintf(s1, sizeof s1, T(T_SCHRITT), tastZweck == 1 ? 2 : 3);
    if (tastZweck == 0) snprintf(unter, sizeof unter, "%s · %s", s1, zielSsid); else snprintf(unter, sizeof unter, "%s", s1);
    kopfZurueck(L, T(tastZweck == 0 ? T_PASSWORT : T_NETZNAME));
    L.text(46, 58, unter, R135, C_MUTED);
    // Eingabefeld
    L.rund(20, 72, 440, 50, 10, C_BAT); L.rund(21, 73, 438, 48, 7, C_CARD);
    char sicht[80]; int n = (int)strlen(eingabe);
    if (zeigen || tastZweck == 1) snprintf(sicht, sizeof sicht, "%s", eingabe);
    else { int k = 0; for (int i = 0; i < n && k < 75; i++) { sicht[k++] = '\xE2'; sicht[k++] = '\x80'; sicht[k++] = '\xA2'; } sicht[k] = 0; }
    // Zu lange Eingaben vorne kürzen, damit das Ende sichtbar bleibt
    const char *anz = sicht;
    while (Leinwand::breite(anz, R190) > 400 && *anz) { anz++; while ((*anz & 0xC0) == 0x80) anz++; }
    float tb = L.text(36, 104, anz, R190, C_TEXT);
    L.rund(38 + tb, 85, 2, 24, 1, C_BAT);
    // Zeichen zeigen
    if (tastZweck == 0) {
      L.rund(20, 132, 18, 18, 4, zeigen ? C_BAT : C_LINE3);
      if (zeigen) ikone(L, IK_HAKEN, 21, 133, 0.67f, 2, C_ONBAT);
      L.text(46, 146, T(T_ZEICHEN_ZEIGEN), R135, C_MUTED2);
      knopf(10, 124, 220, 34, K_ZEIGEN);
    }
    char c[24]; snprintf(c, sizeof c, T(T_ZEICHEN_N), n); L.text(460, 146, c, R135, C_DIM, 2);
    // Tasten wie am Android-Handy
    static const char *KLEIN[3] = {"qwertzuiop", "asdfghjkl", "yxcvbnm"};
    static const char *ZEI1[3] = {"1234567890", "@#$_&-+()", "*\"':;!?"};
    static const char *ZEI2[3] = {"~`|^%={}[]", "<>\\/.,°€'", "\xC2\xB7\xE2\x80\xA6\xE2\x80\xA2\xC2\xB2?!-"};
    const char **r = tastModus >= 2 ? (tastModus == 2 ? ZEI1 : ZEI2) : KLEIN;
    float y = 166;
    auto reihe = [&](const char *s, float x, float w) {
      const char *p = s; int nr = 0;
      while (*p) {
        const char *a = p; uint32_t cp = Leinwand::naechstes(p);
        char t[8]; int l = (int)(p - a); memcpy(t, a, l); t[l] = 0;
        if (tastModus == 1 && cp >= 'a' && cp <= 'z') { t[0] -= 32; cp -= 32; }
        L.rund(x, y, w, 48, 7, C_TASTE);
        L.text(x + w / 2, y + 32, t, R200, C_TEXT, 1);
        // Ziffernhinweis in der ersten Reihe, wie am Handy
        if (tastModus < 2 && s == KLEIN[0]) { char z[2] = {"1234567890"[nr], 0}; L.text(x + w - 6, y + 12, z, R105, C_DIM, 2); }
        knopf(x, y - 3, w, 54, K_TASTE, (int)cp);
        x += w + 5; nr++;
      }
    };
    float w10 = (464 - 9 * 5) / 10.0f;
    reihe(r[0], 8, w10); y += 54;
    float w9 = (464 - 48 - 8 * 5) / 9.0f;
    reihe(r[1], 8 + 24, w9); y += 54;
    float u = (464 - 8 * 5) / 10.0f;
    // Umschalten
    L.rund(8, y, u * 1.5f, 48, 7, tastModus == 1 ? C_TEXT : C_SONDER);
    if (tastModus < 2) ikone(L, IK_UMSCHALT, 8 + u * 0.75f - 10, y + 14, 20 / 24.0f, 0, tastModus == 1 ? C_BG : C_MUTED2, true);
    else L.text(8 + u * 0.75f, y + 30, tastModus == 2 ? "=\\<" : "?123", R140, C_MUTED2, 1);
    knopf(8, y - 3, u * 1.5f, 54, K_TASTE, tastModus < 2 ? 1 : 5);
    reihe(r[2], 8 + u * 1.5f + 5, u);
    float xl = 8 + u * 1.5f + 5 + 7 * (u + 5);
    L.rund(xl, y, 464 + 8 - xl, 48, 7, C_SONDER);
    ikone(L, IK_LOESCHEN, xl + (464 + 8 - xl) / 2 - 11, y + 13, 22 / 24.0f, 2 * 22 / 24.0f, C_MUTED2);
    knopf(xl, y - 3, 464 + 8 - xl, 54, K_TASTE, 2);
    y += 54;
    float u4 = (464 - 4 * 5) / 10.0f, x = 8;
    taste(L, x, y, u4 * 1.5f, 48, tastModus >= 2 ? "ABC" : "?123", R140, C_SONDER, C_MUTED2, K_TASTE, 3); x += u4 * 1.5f + 5;
    taste(L, x, y, u4, 48, ",", R180, C_TASTE, C_TEXT, K_TASTE, ','); x += u4 + 5;
    taste(L, x, y, u4 * 5, 48, T(T_LEERTASTE), R135, C_SONDER, C_MUTED, K_TASTE, ' '); x += u4 * 5 + 5;
    taste(L, x, y, u4, 48, ".", R180, C_TASTE, C_TEXT, K_TASTE, '.'); x += u4 + 5;
    L.rund(x, y, u4 * 1.5f, 48, 7, C_SONDER);
    ikone(L, IK_EINGABE, x + u4 * 0.75f - 10, y + 14, 20 / 24.0f, 2 * 20 / 24.0f, C_MUTED2);
    knopf(x, y, u4 * 1.5f, 48, K_TASTE, 4);
    // Verbinden / Weiter
    taste(L, 20, 412, 440, 52, T(tastZweck == 0 ? T_VERBINDEN : T_WEITER), S200, C_BAT, C_ONBAT, K_VERBINDEN, 0);
    (void)g;
  }
  void tippeTaste(int code) {
    int n = (int)strlen(eingabe);
    if (code == 1) { tastModus = tastModus == 1 ? 0 : 1; return; }
    if (code == 5) { tastModus = tastModus == 2 ? 3 : 2; return; }
    if (code == 3) { tastModus = tastModus >= 2 ? 0 : 2; return; }
    if (code == 2) { if (n) { n--; while (n && (eingabe[n] & 0xC0) == 0x80) n--; eingabe[n] = 0; } return; }
    if (code == 4) { bestaetige(); return; }
    char t[4]; int l = 0;
    if (code < 0x80) t[l++] = (char)code;
    else if (code < 0x800) { t[l++] = (char)(0xC0 | (code >> 6)); t[l++] = (char)(0x80 | (code & 63)); }
    else { t[l++] = (char)(0xE0 | (code >> 12)); t[l++] = (char)(0x80 | ((code >> 6) & 63)); t[l++] = (char)(0x80 | (code & 63)); }
    if (n + l <= (tastZweck == 0 ? 64 : 32)) { memcpy(eingabe + n, t, l); eingabe[n + l] = 0; }
    if (tastModus == 1) tastModus = 0;   // Großschreibung gilt für einen Buchstaben
  }
  void bestaetige() {
    if (tastZweck == 1) {
      if (!eingabe[0]) return;
      snprintf(zielSsid, sizeof zielSsid, "%s", eingabe);
      eingabe[0] = 0; tastZweck = 0; tastModus = 0; neu = true; return;
    }
    snprintf(e->ssid, sizeof e->ssid, "%s", zielSsid);
    snprintf(e->pass, sizeof e->pass, "%s", eingabe);
    char t[96]; snprintf(t, sizeof t, T(T_VERBINDE), zielSsid);
    zeigeMeldung(t, false);
    wuensche |= W_VERBINDEN;
  }

  // ===================== Speicher suchen =====================
  // Platz eines gewählten Speichers: 0 = erster, 1.. = weitere, -1 = nicht gewählt
  int spNr(const char *ip) const {
    if (!ip[0]) return -1;
    if (!strcmp(e->ip, ip)) return 0;
    for (int i = 0; i < e->mehrAnz; i++) if (!strcmp(e->mehr[i].ip, ip)) return i + 1;
    return -1;
  }
  // Modulleistung und Solar-Schalter abgewählter Speicher, falls man sie gleich wieder antippt
  struct Merk { char ip[16]; int wp[4]; uint8_t ges; } merk[4] = {}; int merkNr = 0;
  void spWeg(int nr) {
    { Merk &m = merk[merkNr++ % 4]; snprintf(m.ip, sizeof m.ip, "%s", nr ? e->mehr[nr - 1].ip : e->ip);
      memcpy(m.wp, e->wp(nr), sizeof m.wp); m.ges = e->ges(nr) & ~0x10; }
    if (nr == 0) {
      if (!e->mehrAnz) { e->ip[0] = e->host[0] = e->produkt[0] = 0; return; }
      snprintf(e->ip, sizeof e->ip, "%s", e->mehr[0].ip); snprintf(e->host, sizeof e->host, "%s", e->mehr[0].host);
      snprintf(e->produkt, sizeof e->produkt, "%s", e->mehr[0].produkt);
      memcpy(e->peaks, e->mehrWp[0], sizeof e->peaks); e->gesetzt = (e->gesetzt & 0x10) | e->mehrGes[0]; nr = 1;
    }
    for (int i = nr; i < e->mehrAnz; i++) { e->mehr[i - 1] = e->mehr[i]; memcpy(e->mehrWp[i - 1], e->mehrWp[i], sizeof e->mehrWp[0]); e->mehrGes[i - 1] = e->mehrGes[i]; }
    e->mehrLeer(--e->mehrAnz);
  }
  void spDazu(const Fund &f) {
    if (!e->ip[0]) { snprintf(e->ip, sizeof e->ip, "%s", f.ip); snprintf(e->host, sizeof e->host, "%s", f.host); snprintf(e->produkt, sizeof e->produkt, "%s", f.produkt); }
    else if (e->mehrAnz < SP_MAX - 1) { e->mehr[e->mehrAnz] = f; e->mehrLeer(e->mehrAnz++); }
    else return;
    int s = e->mehrAnz;                                          // frisch gewählt; als einziger behält er die bisherigen Werte
    for (int i = merkNr - 1; i >= 0 && i >= merkNr - 4; i--) if (!strcmp(merk[i % 4].ip, f.ip)) {
      memcpy(e->wp(s), merk[i % 4].wp, sizeof merk[0].wp); e->ges(s) = (e->ges(s) & 0x10) | merk[i % 4].ges; break;
    }
  }
  static bool gefunden(const Lage &g, const char *ip) { for (int i = 0; i < g.fundAnz; i++) if (!strcmp(g.funde[i].ip, ip)) return true; return false; }
  int wahlNr(const char *ip) const { for (int i = 0; i < wahlAnz; i++) if (!strcmp(wahl[i], ip)) return i; return -1; }
  void wahlWeg(int i) { for (; i + 1 < wahlAnz; i++) memcpy(wahl[i], wahl[i + 1], sizeof wahl[0]); if (wahlAnz) wahlAnz--; }
  void wahlDazu(const char *ip) { if (wahlAnz < SP_MAX && wahlNr(ip) < 0) snprintf(wahl[wahlAnz++], sizeof wahl[0], "%s", ip); }
  // Vorwahl nach der Suche: die eingetragenen Speicher, bei der ersten Einrichtung alle gefundenen (Eugen 28.12.)
  void vorwahl(const Lage &g) {
    if (wahlDa) return;
    wahlDa = true; wahlAnz = 0;
    if (e->ip[0]) { wahlDazu(e->ip); for (int i = 0; i < e->mehrAnz; i++) wahlDazu(e->mehr[i].ip); }
    else if (!e->ohneSp()) {
      bool dock = false; for (int i = 0; i < g.fundAnz; i++) dock |= istDock(g.funde[i].produkt);
      bool eco = false;                                                // EcoFlow nennt immer die ganze Anlage: nur das erste Gerät
      for (int i = 0; i < g.fundAnz; i++) if ((!dock || !istAnker(g.funde[i].produkt) || istDock(g.funde[i].produkt)) && !istHa(g.funde[i].produkt) && !(istEco(g.funde[i].produkt) && eco)) { wahlDazu(g.funde[i].ip); eco |= istEco(g.funde[i].produkt); }   // das Dock enthält sie schon
    }
  }
  // Zeilen der Liste: gefundene Speicher, danach eingetragene, die gerade nicht antworten
  int spZeilen(const Lage &g, Fund *z, bool *stumm) const {
    int n = 0;
    for (int i = 0; i < g.fundAnz && n < SP_MAX; i++) { stumm[n] = false; z[n++] = g.funde[i]; }
    for (int i = 0; !g.sucheLaeuft && e->ip[0] && i <= e->mehrAnz && n < SP_MAX; i++) {
      const char *ip = i ? e->mehr[i - 1].ip : e->ip; if (gefunden(g, ip)) continue;
      stumm[n] = true; Fund &f = z[n++]; f = Fund(); snprintf(f.ip, sizeof f.ip, "%s", ip); snprintf(f.produkt, sizeof f.produkt, "%s", i ? e->mehr[i - 1].produkt : e->produkt); snprintf(f.host, sizeof f.host, "%s", i ? e->mehr[i - 1].host : e->host);
    }
    return n;
  }
  void spTippe(const Lage &g, const char *ip) {
    const int nr = wahlNr(ip);
    if (nr >= 0) { wahlWeg(nr); return; }
    // Antwortet keiner der bisher gewählten, hat der Speicher wohl eine neue Adresse: der neue ersetzt sie
    bool einer = false; for (int i = 0; i < wahlAnz; i++) einer |= gefunden(g, wahl[i]);
    if (!einer || !strcmp(ip, "ha") || wahlNr("ha") >= 0) wahlAnz = 0;     // entweder Home Assistant oder direkt gelesen, sonst zählt alles doppelt
    wahlDazu(ip);
  }
  // Auswahl übernehmen; true = es hat sich etwas geändert
  bool wahlNehmen(const Lage &g) {
    const int vorher = e->ip[0] ? 1 + e->mehrAnz : 0; bool neuer = false;
    if (!wahlAnz) return false;
    for (int i = e->mehrAnz; i >= 0 && e->ip[0]; i--) if (wahlNr(i ? e->mehr[i - 1].ip : e->ip) < 0) { spWeg(i); neuer = true; }
    for (int i = 0; i < wahlAnz; i++) if (spNr(wahl[i]) < 0) {
      Fund f = {}; snprintf(f.ip, sizeof f.ip, "%s", wahl[i]);   // leer, falls die neue Suche ihn nicht mehr fand (sonst Zufallsinhalt als Name)
      for (int k = 0; k < g.fundAnz; k++) if (!strcmp(g.funde[k].ip, wahl[i])) f = g.funde[k];
      spDazu(f); neuer = true;
    }
    // Andere Zahl an Speichern: die eingetragene Akku-Größe stimmt nicht mehr, wieder aus den Packs rechnen
    if (vorher && vorher != 1 + e->mehrAnz) { e->cap = 0; e->gesetzt &= ~0x10; }
    return neuer;
  }
  // Schritt 4: nur Speicher. Alle gefundenen sind vorgewählt, der Nutzer bestätigt; nichts geht von selbst weiter (Eugen 28.12.)
  void speicher(Leinwand &L, const Lage &g) {
    char unter[96], s1[40] = "", s2[48];
    if (einrichtung) { snprintf(s1, sizeof s1, T(T_SCHRITT), 4); strcat(s1, " \xC2\xB7 "); }
    if (!g.sucheLaeuft) snprintf(s2, sizeof s2, T(T_N_GEFUNDEN), g.fundAnz);
    snprintf(unter, sizeof unter, "%s%s", s1, g.sucheLaeuft ? T(T_SUCHE_GERAETE) : s2);
    titel(L, T(T_SPEICHER_SUCHEN), unter, !einrichtung);
    const bool fertig = !g.sucheLaeuft && g.sucheMdns >= 0;     // eine Suche ist wirklich gelaufen
    if (fertig) vorwahl(g);
    Fund z[SP_MAX]; bool stumm[SP_MAX]; const int n = spZeilen(g, z, stumm);
    auto karte = [&](int zeile, uint16_t farbe, const char *name, uint16_t nameFarbe, const char *klein, bool haken, uint16_t rahmen) {
      float y = 84 + zeile * 64;
      L.karte(20, y, 440, 56, 11, C_CARD, rahmen);
      ikone(L, IK_AKKU, 34, y + 16, 1.0f, 2.0f, farbe);
      const float platz = 444 - 68 - 34;
      L.text(68, klein ? y + 26 : y + 34, name, L.breite(name, R160) <= platz ? R160 : L.breite(name, R150) <= platz ? R150 : R140, nameFarbe);
      if (klein) L.text(68, y + 45, klein, R135, C_MUTED2);
      if (haken) { float p[6] = {426, y + 28, 432, y + 34, 443, y + 22}; L.polylinie(p, 3, 2.6f, C_BAT, false); }
    };
    for (int i = 0; i < n; i++) {
      char name[40]; produktName(z[i].produkt, name, sizeof name);
      const bool gew = fertig && wahlNr(z[i].ip) >= 0;
      if (fertig) knopf(20, 84 + i * 64, 440, 56, K_GERAET, i);
      char klein[72]; snprintf(klein, sizeof klein, stumm[i] ? "%s \xC2\xB7 %s" : "%s", !strcmp(z[i].ip, "ha") ? T(T_HA_UEBER) : z[i].ip, T(T_SP_STUMM));
      karte(i, C_BAT, z[i].produkt[0] ? name : z[i].host[0] ? z[i].host : T(T_SPEICHER), C_TEXT, klein, gew || !fertig, gew ? C_WAHL : C_LINE2);
    }
    if (g.sucheLaeuft) {
      if (n == 0) L.text(240, 220, T(T_SUCHE_GERAETE), R150, C_MUTED, 1);
      else L.text(240, 448, T(T_WAHL_GLEICH), R140, C_MUTED2, 1);          // die Liste reagiert noch nicht (Locke, Forum 29.12.)
      if (84 + n * 64 <= 286) { suchAnim = true; suchPunkte(L, 0); }        // Ring unter der Liste
    } else if (n == 0) {
      const bool ohne = e->ohneSp();
      if (fertig) karte(0, ohne ? C_MUTED : C_WARN, T(T_SPEICHER_FEHLT), ohne ? C_MUTED : C_WARN, nullptr, false, C_LINE2);
      L.text(240, 200, T(T_KEIN_GERAET), R150, C_MUTED, 1);
      if (fertig) { char zl[64]; snprintf(zl, sizeof zl, T(T_SUCHZAHLEN), g.sucheMdns, g.suchePort, g.sucheAntwort); L.text(240, 352, zl, R135, C_DIM, 1); }
    }
    if (fertig) {
      const int m = messListe(g); char t[120];
      if (m && n < 4) { snprintf(t, sizeof t, T(T_MS_DA), m); L.text(240, 84 + (n ? n : 2) * 64 + 24, t, L.breite(t, R150) <= 440 ? R150 : R140, C_TEXT, 1); }
      if (n) L.text(240, 361, T(T_WAHL_ALLE), R135, C_MUTED, 1);
      if (wahlAnz) taste(L, 20, 418, 440, 52, T(T_WEITER), S200, C_BAT, C_ONBAT, K_SP_FERTIG, 0);   // „Weiter“ statt „Diesen Speicher anzeigen“: Es folgen die Messgeräte (berniewet, Forum 30.12.)
      else taste(L, 20, 418, 440, 52, T(T_OHNE_WEITER), S180, C_CARD, C_TEXT, K_OHNE_SP, 0);
    }
    taste(L, 20, 370, 215, 42, T(T_NEU_SUCHEN), R150, C_CARD, g.sucheLaeuft ? C_DIM : C_MUTED2, g.sucheLaeuft ? 0 : K_NEU_SUCHEN, 0);
    taste(L, 245, 370, 215, 42, T(T_IP_EINTIPPEN), R150, C_CARD, C_MUTED2, K_IP, 0);
  }

  // ===================== Messgeräte =====================
  // Schritt 5: je Gerät Netzanschluss (nur eines), Solaranlage oder etwas anderes. Angeboten wird nur, was das Gerät messen kann.
  // Gleich wizMess() in www/index.html (Eugen 28.12.)
  struct Mess { char ip[16], modell[32], name[32]; float w; bool speist, netz, solar, zu; };   // zu = mit Passwort geschützt, nicht auswählbar
  static const int MESS_MAX = 4 + 12 + 1 + SH_MAX + SPERR_MAX;
  Mess mess[MESS_MAX]; int messAnz = 0;
  Mess *messNr(const char *ip) { for (int i = 0; i < messAnz; i++) if (!strcmp(mess[i].ip, ip)) return &mess[i]; return nullptr; }
  Mess &messDazu(const char *ip, const char *modell, const char *name) {
    Mess &m = mess[messAnz < MESS_MAX ? messAnz++ : MESS_MAX - 1]; m = Mess(); m.w = NAN;
    snprintf(m.ip, sizeof m.ip, "%s", ip); snprintf(m.modell, sizeof m.modell, "%s", modell); snprintf(m.name, sizeof m.name, "%s", name); return m;
  }
  int messListe(const Lage &g) {
    messAnz = 0;
    for (int i = 0; i < g.zfundAnz && i < 4; i++) if (!messNr(g.zfunde[i].ip)) messDazu(g.zfunde[i].ip, g.zfunde[i].modell[0] ? g.zfunde[i].modell : T(T_ZAEHLER_NAME), g.zfunde[i].name).netz = true;
    if (e->zaehler[0] && !messNr(e->zaehler)) messDazu(e->zaehler, T(T_ZAEHLER_NAME), "").netz = true;      // eingetragen, antwortet gerade nicht
    const int ab = messAnz;
    for (int i = 0; i < g.shfundAnz && i < 12; i++) {
      const ShFund &f = g.shfunde[i]; Mess *m = messNr(f.ip); if (!m) m = &messDazu(f.ip, f.modell, f.name);
      m->w = f.w; m->speist = f.speist; m->solar = true;
    }
    for (int i = 0; i < e->shAnz; i++) {
      const Einst::Sh &s = e->sh[i]; Mess *m = messNr(s.ip); if (!m) m = &messDazu(s.ip, "", s.name); m->solar = true;
      if (s.name[0] && strcmp(s.name, m->modell) && strcmp(s.name, "Shelly")) snprintf(m->name, sizeof m->name, "%s", s.name);   // in der App vergebener Name (Eugen 30.12.)
    }
    // Einspeisende zuerst, dann nach Leistung
    auto wert = [](const Mess &m) { return (m.speist ? 1e6f : 0) + (isnan(m.w) ? 0 : m.w); };
    for (int i = ab + 1; i < messAnz; i++) { Mess t = mess[i]; int k = i; for (; k > ab && wert(mess[k - 1]) < wert(t); k--) mess[k] = mess[k - 1]; mess[k] = t; }
    for (int i = 0; i < g.sperrAnz && i < SPERR_MAX; i++) { const ZFund &f = g.sperr[i]; Mess *m = messNr(f.ip); if (!m) m = &messDazu(f.ip, f.modell, f.name); m->zu = true; }   // zuletzt
    return messAnz;
  }
  enum Rolle { R_REST, R_NETZ, R_SOLAR };
  Rolle rolle(const char *ip) const { return !strcmp(e->zaehler, ip) ? R_NETZ : e->shNr(ip) >= 0 ? R_SOLAR : R_REST; }
  // Außerhalb der Einrichtung darf eine Anlage ohne Speicher weder ihren Zähler noch ihre letzte Quelle verlieren
  void setzeRolle(const Mess &m, Rolle neuR) {
    const Rolle alt = rolle(m.ip); if (alt == neuR) return;
    if (!einrichtung && e->ohneSp() && ((alt == R_NETZ) || (alt == R_SOLAR && e->shAnz == 1))) return;
    if (neuR == R_SOLAR && e->shAnz >= SH_MAX) return;
    if (alt == R_SOLAR) e->shTippe(m.ip, "");
    if (alt == R_NETZ) { e->zaehler[0] = 0; wuensche |= W_ZAEHLER; }
    if (neuR == R_NETZ) { snprintf(e->zaehler, sizeof e->zaehler, "%s", m.ip); wuensche |= W_ZAEHLER; }
    if (neuR == R_SOLAR) e->shTippe(m.ip, m.name[0] ? m.name : m.modell[0] ? m.modell : "Shelly");
    wuensche |= W_SICHERN;
  }
  float zelleAb = 999;   // Ladestand, ab dem unter dem Akku die Zelle statt der Restzeit steht; 999 = noch nicht
  int tiefSeit = -1; bool tiefRot = false;   // niedrigste Zelle unten: seit wann (Sekunde des Tages), rote Anzeige läuft
  int shBlatt = 0;
  bool ohneWahl = false;                 // „Ich habe keinen Speicher“ getippt: gilt erst mit „Weiter“ auf der nächsten Seite
  void nachSpeicher(const Lage &g, bool ohne) {
    shBlatt = 0; ohneWahl = ohne;
    // Bei der ersten Einrichtung: OpenDTU, AhoyDTU, Fronius, SMA, Huawei und Fox messen nichts als Solarstrom, also vorbelegen
    if (einrichtung && !dtuVor) { dtuVor = true; for (int i = 0; i < messListe(g); i++) { const Mess m = mess[i];
      if (!m.netz && rolle(m.ip) == R_REST && istWr(m.modell)) setzeRolle(m, R_SOLAR); } }
    gehe(ohne || messListe(g) ? S_SHELLY : einrichtung ? S_ANLAGE : S_FLUSS);
  }
  // Misst dieses Gerät fast genau, was ein Speicher gerade abgibt? Dann hängt er vermutlich selbst daran, und seine Abgabe zählte
  // doppelt, einmal als Solar (Andreas 28.12.: 166 W „Solar“ im Dunkeln). Nur ein Hinweis, die Wahl bleibt beim Nutzer.
  bool speicherDran(const Lage &g, float w) const {
    auto gleich = [&](const Werte &x) { const float a = x.n(F_HOME); return x.da && a >= 20 && fabsf(w - a) <= fmaxf(8, a * 0.1f); };
    if (isnan(w) || w < 20 || !e->ip[0]) return false;
    if (gleich(g.w)) return true;
    for (int i = 0; e->mehrAnz && i <= e->mehrAnz && i < SP_MAX; i++) if (gleich(g.einzel[i])) return true;
    return false;
  }
  // Wechselrichter bzw. DTU und dazu ein Messgerät als Solaranlage: Messen beide denselben, zählt der Strom doppelt (berniewet, Forum 30.12.).
  // Ob es so ist, weiß nur der Nutzer, darum nur ein Hinweis; gleich zweiQuellen in www/index.html
  bool zweiQuellen() const {
    int a = 0, m = 0;
    for (int i = 0; i < messAnz; i++) if (rolle(mess[i].ip) == R_SOLAR) { if (istWr(mess[i].modell) || istWr(mess[i].name)) a++; else m++; }
    return a && m;
  }
  void shellySeite(Leinwand &L, const Lage &g) {
    const int n = messListe(g), bl = n > 3 ? (n + 2) / 3 : 1; shBlatt %= bl;
    char b[72], s1[32]; snprintf(s1, sizeof s1, T(T_SCHRITT), 5); snprintf(b, sizeof b, "%s \xC2\xB7 %s", s1, T(T_MS_FRAGE));
    const bool muss = ohneWahl || !e->ip[0];                          // ohne Speicher braucht es Netzanschluss und Solaranlage
    titel(L, T(T_MS_T), einrichtung ? b : T(T_MS_FRAGE), !einrichtung);
    for (int r = 0; r < 3 && shBlatt * 3 + r < n; r++) {
      const int i = shBlatt * 3 + r; const Mess &m = mess[i]; const float y = 78 + r * 101; const Rolle ro = rolle(m.ip);
      L.karte(20, y, 440, 94, 11, C_CARD, C_LINE2);
      fmtW(b, sizeof b, m.w); const float wb = isnan(m.w) ? 0 : L.breite(b, S180);
      if (!isnan(m.w)) L.text(446, y + 26, b, S180, m.speist ? C_SOLAR : C_MUTED2, 2);
      const char *mod = m.modell[0] ? m.modell : "Shelly", *name = m.name[0] ? m.name : mod;
      L.text(34, y + 23, name, L.breite(name, R160) <= 400 - wb ? R160 : R140, C_TEXT);
      const bool dran = ro == R_SOLAR && speicherDran(g, m.w);
      if (dran) snprintf(b, sizeof b, "%s", T(T_SELBST)); else snprintf(b, sizeof b, "%s%s%s", m.name[0] ? mod : m.ip, m.speist ? " \xC2\xB7 " : "", m.speist ? T(T_SPEIST) : "");
      L.text(34, y + 41, b, R135, dran ? C_WARN : C_MUTED2);
      if (m.zu) {                                                     // statt der Knöpfe (Eugen 30.12.)
        L.text(34, y + 65, T(T_MS_SPERRE), R140, C_SOLAR); L.text(34, y + 83, T(T_MS_SPERRE2), R135, C_MUTED2); continue;
      }
      const struct { Rolle r; Txt t; } K[3] = {{R_NETZ, T_MS_NETZ}, {R_SOLAR, T_MS_SOLAR}, {R_REST, T_MS_REST}};
      int k = 0; const int anz = 1 + m.netz + m.solar; const float bb = (420.0f - (anz - 1) * 8) / anz;
      for (const auto &q : K) {
        if ((q.r == R_NETZ && !m.netz) || (q.r == R_SOLAR && !m.solar)) continue;
        const float x = 30 + k++ * (bb + 8); const bool an = ro == q.r;
        L.karte(x, y + 49, bb, 38, 9, C_CARD2, an ? C_WAHL : C_CARD2);
        L.text(x + bb / 2, y + 73, T(q.t), an ? M142 : R140, an ? C_BAT : C_MUTED2, 1);
        knopf((int)x, (int)y + 45, (int)bb, 48, K_SHELLY, i * 4 + q.r);
      }
    }
    const bool geht = !muss || (e->zaehler[0] && e->shAnz > 0);
    if (!n) L.text(240, 200, T(T_MS_KEIN), R150, C_MUTED, 1);
    if (bl > 1) { snprintf(b, sizeof b, "%d/%d", shBlatt + 1, bl); pilleBl(L, 460, 382, b); }
    const bool zwei = zweiQuellen();
    const bool selbst = !ohneWahl && !e->mehrAnz && istAnker(e->produkt[0] ? e->produkt : g.w.produkt);   // die einzelne Solarbank misst das Netz selbst
    if (!geht || zwei || (!e->zaehler[0] && !selbst)) { const char *t = T(!geht ? T_MS_MUSS : zwei ? T_MS_DOPPELT : T_MS_OHNE); L.text(bl > 1 ? 20 : 240, 401, t, L.breite(t, R140) <= (bl > 1 ? 340 : 440) ? R140 : R135, C_SOLAR, bl > 1 ? 0 : 1); }
    taste(L, 20, 418, 440, 52, T(T_WEITER), S200, geht ? C_BAT : C_CARD, geht ? C_ONBAT : C_DIM, geht ? K_SH_WEITER : 0, 0);
  }
  void pilleBl(Leinwand &L, float rx, float y, const char *t) {
    float w = Leinwand::breite(t, R140) + 44; L.rund(rx - w, y, w, 28, KR, C_CARD2); L.text(rx - w + 14, y + 19, t, R140, C_TEXT);
    { float p[6] = {rx - 20, y + 9, rx - 15, y + 14, rx - 20, y + 19}; L.polylinie(p, 3, 2, C_TEXT, false); }
    knopf((int)(rx - w - 12), (int)y - 10, (int)w + 20, 44, K_SH_BL);
  }

  // ===================== Zahleneingabe =====================
  // vier Zahlen bis 255, sonst bleibt „Übernehmen“ grau (Prüfung 26.12.: vorher ging auch „192.168“)
  static bool ipGueltig(const char *s) {
    int teile = 0;
    for (;; s++) {
      int n = 0, z = 0; while (*s >= '0' && *s <= '9' && n < 4) { z = z * 10 + (*s++ - '0'); n++; }
      if (n < 1 || n > 3 || z > 255) return false;
      if (++teile == 4) return !*s;
      if (*s != '.') return false;
    }
  }
  void zahl(Leinwand &L, const Lage &g) {
    char t[48];
    if (zahlFeld < 4) {
      if (zahlSp >= SP_MAX) { const char *en = strchr(T(T_MP_PV), '['); snprintf(t, sizeof t, "%s %s", e->sh[zahlSp - SP_MAX].name[0] ? e->sh[zahlSp - SP_MAX].name : "Shelly", en ? en : ""); kopfZurueck(L, t); }
      else {
      int n = 0; if (spAnz(g) > 1) n = snprintf(t, sizeof t, "%s %d · ", T(T_SPEICHER), zahlSp + 1);
      snprintf(t + n, sizeof t - n, T(T_MP_PV), pvAb(g, zahlSp) + zahlFeld); }
    }
    else snprintf(t, sizeof t, "%s", T(zahlFeld == 4 ? T_KAPAZITAET : zahlFeld == 6 ? T_PLZ : T_IP_ADRESSE));
    kopfZurueck(L, t);
    L.rund(20, 60, 440, 54, 10, C_BAT); L.rund(21, 61, 438, 52, 9, C_CARD);
    float tb = L.text(440, 96, eingabe, S220, C_TEXT, 2, true);
    if (zahlFeld == 6) L.text(36, 93, T(plzStellen(e->zone) == 4 ? T_PLZ_4 : T_PLZ_5), R140, C_MUTED);   // unvollständig wird nicht angenommen
    (void)tb;
    static const char *Z = "123456789";
    float kw = (440 - 2 * 10) / 3.0f, kh = 58;
    for (int i = 0; i < 9; i++) {
      char s[2] = {Z[i], 0};
      taste(L, 20 + (i % 3) * (kw + 10), 126 + (i / 3) * (kh + 8), kw, kh, s, S220, C_TASTE, C_TEXT, K_ZAHL, Z[i]);
    }
    float y = 126 + 3 * (kh + 8);
    if (zahlFeld == 5) taste(L, 20, y, kw, kh, ".", S220, C_TASTE, C_TEXT, K_ZAHL, '.');
    taste(L, 20 + kw + 10, y, kw, kh, "0", S220, C_TASTE, C_TEXT, K_ZAHL, '0');
    L.rund(20 + 2 * (kw + 10), y, kw, kh, 8, C_SONDER);
    ikone(L, IK_LOESCHEN, 20 + 2 * (kw + 10) + kw / 2 - 13, y + kh / 2 - 13, 26 / 24.0f, 2.2f, C_MUTED2);
    knopf(20 + 2 * (kw + 10), y, kw, kh, K_ZAHL, 8);
    const bool ok = zahlFeld != 5 || ipGueltig(eingabe);
    taste(L, 20, 412, 440, 52, T(T_UEBERNEHMEN), S200, ok ? C_BAT : C_CARD, ok ? C_ONBAT : C_DIM, ok ? K_OK : 0, 0);
  }

  // ===================== Meldung =====================
  void zeigeMeldung(const char *t, bool fehler) { snprintf(meldung, sizeof meldung, "%s", t); meldungFehler = fehler; gehe(S_MELDUNG); }
  // Einmalig ein paar Minuten nach dem ersten Start: QR-Code zu Ko-fi (Eugen 4.12.)
  // – wer gerade geflasht hat, schaut aufs Board, nicht aufs Handy.
  void danke(Leinwand &L) {
    static const uint32_t QR[29] = {0x1FC5E37F, 0x1054F141, 0x1741A65D, 0x175D6A5D, 0x1748335D, 0x105B0D41, 0x1FD5557F, 0x000E5500, 0x1F7A08AA, 0x0535EFF1, 0x19F4F8C0, 0x1791813A, 0x02CD7A8C, 0x0E1017F1, 0x1843357C, 0x063251E2, 0x01F6380C, 0x1515D3D5, 0x14E8F1A4, 0x1299B362, 0x1D416BF7, 0x001C111F, 0x1FD7235C, 0x10425513, 0x175209F6, 0x175DDE0F, 0x1758FBFE, 0x1055916A, 0x1FD15244};
    const int n = 29, m = 7, rand = 14, w = n * m + 2 * rand;
    float x0 = 240 - w / 2.0f, y0 = 96;
    L.text(240, 70, T(T_DANKE_T), S200, C_TEXT, 1);
    L.rund(x0, y0, w, w, 16, rgb(0xFFFFFF));
    // je Zeile zusammenhängende Läufe, leicht überlappend – keine hellen Fugen
    for (int r = 0; r < n; r++)
      for (int c = 0; c < n; ) {
        if (!(QR[r] >> (n - 1 - c) & 1)) { c++; continue; }
        int e = c; while (e < n && (QR[r] >> (n - 1 - e) & 1)) e++;
        L.rund(x0 + rand + c * m, y0 + rand + r * m, (e - c) * m + 0.5f, m + 0.6f, 0, rgb(0x000000));
        c = e;
      }
    L.text(240, y0 + w + 30, T(T_DANKE_1), R150, C_MUTED2, 1);
    L.text(240, y0 + w + 54, T(T_DANKE_2), R150, C_MUTED2, 1);
    taste(L, 140, 408, 200, 50, T(T_SCHLIESSEN), S150, C_CARD, C_TEXT, K_DANKE_ZU, 0);
    knopf(0, 0, 480, 480, K_DANKE_ZU);   // überall wegtippen
  }
  void meldungSeite(Leinwand &L, const Lage &g) {
    // Zeilenumbruch an Leerzeichen, höchstens 420 px breit
    char zeile[96]; const char *p = meldung; float y = meldungFehler ? 200 : 236;
    while (*p) {
      int best = 0, i = 0;
      while (p[i]) {
        if (p[i] == ' ' || !p[i + 1]) {
          int l = p[i] == ' ' ? i : i + 1;
          memcpy(zeile, p, l); zeile[l] = 0;
          if (Leinwand::breite(zeile, R180) > 420 && best) break;
          best = l;
        }
        i++;
      }
      if (!best) best = (int)strlen(p);
      memcpy(zeile, p, best); zeile[best] = 0;
      L.text(240, y, zeile, R180, meldungFehler ? C_TEXT : C_MUTED2, 1);
      y += 28; p += best; while (*p == ' ') p++;
    }
    if (meldungFehler) {
      taste(L, 20, 412, 215, 52, T(T_ZURUECK), R150, C_CARD, C_MUTED2, K_NEU_NETZE, 0);
      taste(L, 245, 412, 215, 52, T(T_NOCHMAL), S200, C_BAT, C_ONBAT, K_NOCHMAL, 0);
    }
    (void)g;
  }


  // ===================== Firmware-Update =====================
  void update(Leinwand &L, const Lage &g) {
    bool laeuft = g.updStatus == 2 || g.updStatus == 3;
    kopfZurueck(L, T(T_FIRMWARE), !laeuft);
    if (!laeuft) drehKnopf(L, 380, 18);         // Bild drehen – hier statt in den Einstellungen (Eugen 6.12.)
    char b[64];
    L.karte(20, 64, 440, 118, 11, C_CARD, C_LINE2);
    L.text(34, 96, T(T_INSTALLIERT), R140, C_MUTED);
    fwName(b, sizeof b, g.build); L.text(446, 96, b, S160, C_TEXT, 2, true);
    L.flaeche(34, 122, 412, 1, C_LINE);
    L.text(34, 156, T(T_VERFUEGBAR), R140, C_MUTED);
    if (g.updStatus == 1) snprintf(b, sizeof b, "%s", T(T_PRUEFE));
    else if (!g.updGeprueft) snprintf(b, sizeof b, "%s", T(T_NICHT_GEPRUEFT));
    else if (g.updBuild > g.build) fwName(b, sizeof b, g.updBuild);
    else snprintf(b, sizeof b, "%s", T(T_AKTUELL));
    L.text(446, 156, b, S160, g.updBuild > g.build ? C_SOLAR : C_MUTED2, 2, true);
    // Wann zuletzt nachgesehen - Rückmeldung für "Jetzt prüfen"
    if (g.updZeit) {
      struct tm t; localtime_r(&g.updZeit, &t);
      snprintf(b, sizeof b, T(T_GEPRUEFT), t.tm_hour, t.tm_min, t.tm_sec);
      L.text(446, 208, b, R135, C_MUTED, 2, true);
    }
    // Neuerungen der übersprungenen Builds (nur die noch nicht installierten, Eugen 7.12.),
    // sonst der Hinweis. Während Laden/Fehler bleibt der Hinweis, darunter der Status.
    bool liste = g.updBuild > g.build && g.neuAnz > 0 && g.updStatus != 2 && g.updStatus != 3 && g.updStatus != 4;
    if (liste) {
      // Was ist neu? – öffnet das Fenster mit allen übersprungenen Builds (Eugen 7.12.)
      snprintf(b, sizeof b, T(T_WAS_NEU), g.neuAnz + g.neuMehr);
      taste(L, 20, 236, 440, 48, b, S150, C_CARD2, C_SOLAR, K_NEU_AUF, 0);
      zeilen(L, T(T_UPD_HINWEIS), 34, 310, 412, R140, C_MUTED2);    } else zeilen(L, T(T_UPD_HINWEIS), 34, 244, 412, R140, C_MUTED2);
    if (g.updStatus == 2 || g.updStatus == 3) {
      if (g.updStatus == 2) { char fw[20]; fwName(fw, sizeof fw, g.updBuild); snprintf(b, sizeof b, T(T_LADE), fw, g.updProzent); }
      else snprintf(b, sizeof b, "%s", T(T_NEUSTART));
      L.text(240, 330, b, R160, C_TEXT, 1, true);
      L.rund(34, 346, 412, 8, 4, C_CARD2);
      L.rund(34, 346, fmaxf(8, 412 * g.updProzent / 100.0f), 8, 4, C_BAT);
      return;
    }
    if (g.updStatus == 4) {
      snprintf(b, sizeof b, "%s", T(T_UPD_FEHLER)); L.text(240, 318, b, S160, C_WARN, 1);
      L.text(240, 344, g.updFehler, R135, C_MUTED, 1);
    }
    // Zurücksetzen: selten gebraucht, darum hier und klein (Monitor weitergeben)
    L.text(240, 378, T(T_ZURUECKSETZEN), R140, C_MUTED, 1);
    knopf(140, 352, 200, 40, K_RESET_SEITE);
    bool neuer = g.updBuild > g.build && g.updStatus != 1;
    taste(L, 20, 412, neuer ? 215 : 440, 52, T(T_JETZT_PRUEFEN), R150, C_CARD, C_MUTED2, K_UPD_PRUEFEN, 0);
    if (neuer) taste(L, 245, 412, 215, 52, T(T_INSTALLIEREN), S200, C_SOLAR, C_ONBAT, K_UPD_INSTALL, 0);
  }
  // Zurücksetzen: zwei Möglichkeiten, jede braucht zwei Tipps
  void zuruecksetzen(Leinwand &L, const Lage &g) {
    kopfZurueck(L, T(T_ZURUECKSETZEN));
    for (int i = 0; i < 2; i++) {
      float y = 70 + i * 170;
      L.karte(20, y, 440, 156, 11, C_CARD, C_LINE2);
      zeilen(L, T(i ? T_RS_ALLES_TXT : T_RS_VERLAUF_TXT), 34, y + 34, 412, R140, C_MUTED);
      bool scharf = resetScharf == i + 1;
      taste(L, 34, y + 86, 412, 54, T(scharf ? T_RS_SICHER : i ? T_RS_ALLES : T_RS_VERLAUF), S160,
            scharf ? C_WARN : C_CARD2, scharf ? C_ONBAT : (i ? C_WARN : C_TEXT), K_RESET, i + 1);
    }
    // Bildlage: 3D-Ständer (Board gedreht) oder fertige Halterung (Board gerade)
    taste(L, 20, 412, 440, 54, T(T_DREHEN), S160, C_CARD, C_TEXT, K_DREHEN, 0);
  }
  // Text an Leerzeichen umbrechen; gibt die Höhe zurück
  float zeilen(Leinwand &L, const char *t, float x, float y, float breit, const Schrift &f, uint16_t c) {
    char z[160]; const char *p = t; float y0 = y;
    while (*p) {
      int best = 0;
      for (int i = 0; p[i]; i++) {
        if (p[i] == ' ' || !p[i + 1]) {
          int l = p[i] == ' ' ? i : i + 1; if (l >= (int)sizeof z) break;
          memcpy(z, p, l); z[l] = 0;
          if (Leinwand::breite(z, f) > breit && best) break;
          best = l;
        }
      }
      if (!best) best = (int)strlen(p) < (int)sizeof z - 1 ? (int)strlen(p) : (int)sizeof z - 1;
      memcpy(z, p, best); z[best] = 0;
      L.text(x, y, z, f, c);
      y += f.asc + f.desc + 4; p += best; while (*p == ' ') p++;
    }
    return y - y0;
  }

  // ===================== Zeichnen und Tippen =====================
  bool updDa = false;                    // neues Build gefunden: Punkt am Reiter Einstellungen
  void zeichne(Leinwand &L, const Lage &g) {
    suchAnim = false; tippDa = false;
    knAnz = 0;
    updDa = g.updBuild > g.build;
    L.fuellen(C_BG);
    switch (seite) {
      case S_FLUSS: fluss(L, g); break;
      case S_ZUSTAND: zustand(L, g); break;
      case S_VERLAUF: verlauf(L, g); break;
      case S_START: start(L, g); break;
      case S_ANLAGE: anlage(L, g); break;
      case S_EINST: einst(L, g); break;
      case S_NETZE: netze(L, g); break;
      case S_TASTATUR: tastatur(L, g); break;
      case S_SPEICHER: speicher(L, g); break;
      case S_ZAHL: zahl(L, g); break;
      case S_MODULE: moduleSeite(L, g); break;
      case S_SHELLY: shellySeite(L, g); break;
      case S_MELDUNG: meldungSeite(L, g); break;
      case S_UPDATE: update(L, g); break;
      case S_NEU: neuFenster(L, g); break;
      case S_RESET: zuruecksetzen(L, g); break;
      case S_DANKE: danke(L); break;
    }
    if (seite != S_FLUSS) drahtAnz = 0;
    if (tippDa) tippBlase(L); else tippNr = -1;
    neu = false;
  }
  // Seiten mit Reiterleiste: Fluss, Zustand, Verlauf, Einstellungen
  bool hauptseite() const { return seite <= S_EINST; }
  void zahlStart(int feldNr, const Lage &g) {
    zahlSp = feldNr / 16; feldNr %= 16; zahlFeld = feldNr;       // Modulleistung: 16 × Speicher + Eingang
    zahlZurueck = seite == S_START || seite == S_ANLAGE || seite == S_MODULE ? seite : S_EINST;
    if (feldNr < 4) snprintf(eingabe, sizeof eingabe, "%d", e->wp(zahlSp)[feldNr]);
    else if (feldNr == 4) snprintf(eingabe, sizeof eingabe, "%d", capWert(g));
    else if (feldNr == 6) snprintf(eingabe, sizeof eingabe, "%s", e->plz);
    else snprintf(eingabe, sizeof eingabe, "%s", strcmp(e->ip, "ha") ? e->ip : "");
    gehe(S_ZAHL);
  }
  // Welcher Knopf liegt unter (x, y)? -1 = keiner. Gleiche Reihenfolge wie tippe().
  int treffer(int x, int y) const {
    for (int i = knAnz - 1; i >= 0; i--) {
      const Knopf &k = kn[i];
      if (x >= k.x && y >= k.y && x < k.x + k.w && y < k.y + k.h) return i;
    }
    return -1;
  }
  void tippe(int x, int y, const Lage &g) {
    if (preisInfo) { preisInfo = false; neu = true; }               // jede Berührung schließt die Sprechblase
    const int tippVor = tippNr; if (tippNr >= 0) { tippNr = -1; neu = true; }
    for (int i = knAnz - 1; i >= 0; i--) {
      const Knopf &k = kn[i];
      if (x < k.x || y < k.y || x >= k.x + k.w || y >= k.y + k.h) continue;
      if (ohneEinst && seite == S_MODULE && k.id != K_ZURUECK) return;   // zweite Vollbildhälfte: nur ansehen, nichts verstellen
      switch (k.id) {
        case K_TAB: if (k.arg == 3) wuensche |= W_UPD_PRUEFEN; gehe(k.arg == 3 ? S_EINST : (Seite)k.arg); break;
        case K_UPDATE: wuensche |= W_UPD_PRUEFEN; gehe(S_UPDATE); break;
        case K_UPD_PRUEFEN: wuensche |= W_UPD_PRUEFEN; neu = true; break;
        case K_UPD_INSTALL: wuensche |= W_UPD_LADEN; neu = true; break;
        case K_LOGO: wuensche |= W_LOGO; break;
        case K_HAUS: weihnacht = (weihnacht + 1) % 3; neu = true; break;
        case K_SPAETER: if (seite == S_START) { netzSeite = 0; gehe(S_NETZE); break; } einrichtung = false; gehe(S_FLUSS); break;
        case K_DANKE_ZU: gehe(S_FLUSS); break;
        case K_MODULE: if (seite == S_MODULE) modAendern = true; else { modVonFluss = seite == S_FLUSS; modAendern = false; } gehe(S_MODULE); break;
        case K_TIPP: if (tippVor != k.arg) tippNr = k.arg; neu = true; break;
        case K_PREIS: preisInfo = !g.preisAn; wuensche |= W_PREIS; neu = true; break;
        case K_SH_BL: shBlatt++; neu = true; break;
        case K_OHNE_SP: nachSpeicher(g, true); break;
        case K_SH_WEITER:
          if (ohneWahl) {                                              // jetzt erst den bisherigen Speicher vergessen
            ohneWahl = false; while (e->mehrAnz) spWeg(e->mehrAnz);
            if (e->ip[0]) spWeg(0);
            wuensche |= W_GERAET | W_SICHERN;
          }
          gehe(einrichtung ? S_ANLAGE : S_FLUSS); break;
        case K_SHELLY: if (k.arg / 4 < messListe(g) && !mess[k.arg / 4].zu) { const Mess m = mess[k.arg / 4]; setzeRolle(m, (Rolle)(k.arg % 4)); } neu = true; break;
        case K_SOLAR: e->ges(k.arg) ^= SOLAR_AUS; wuensche |= W_SICHERN; neu = true; break;
        case K_DREHEN: e->lage = (e->lage + 1) & 3; wuensche |= W_SICHERN | W_LAGE; neu = true; break;
        case K_LAND: {      // blättern: arg 0 = zurück, 1 = vor
          int neuL = (e->zone + (k.arg ? 1 : ZONEN_ANZ - 1)) % ZONEN_ANZ;
          // passt die PLZ nicht zum neuen Land (5 bzw. 4 Stellen), wird sie geleert
          if ((int)strlen(e->plz) != plzStellen(neuL)) e->plz[0] = 0;
          e->zone = neuL; wuensche |= W_SICHERN | W_ZONE; neu = true; break;
        }
        case K_RESET_SEITE: resetScharf = 0; gehe(S_RESET); break;
        case K_NEU_AUF: neuSeite = 0; gehe(S_NEU); break;
        case K_NEU_BL: neuSeite += k.arg ? 1 : -1; if (neuSeite < 0) neuSeite = 0; neu = true; break;
        case K_NEU_ZU: gehe(S_UPDATE); break;
        case K_RESET:
          if (resetScharf != k.arg) resetScharf = k.arg;               // erster Tipp: scharf machen
          else { wuensche |= k.arg == 1 ? W_RESET_VERLAUF : W_RESET_ALLES; resetScharf = 0; if (k.arg == 1) gehe(S_VERLAUF); }
          neu = true; break;
        case K_MODUL: if (k.arg >= 100) zustNr = k.arg - 99; else zustModul = k.arg; snVoll = false; neu = true; break;   // ab 100: Speicher in „Gesamt“
        case K_SERIENNR: snVoll = !snVoll; neu = true; break;
        case K_ZUST_SP: zustNr = (zustNr + k.arg + zustAnz) % zustAnz; neu = true; break;
        case K_KURVE: { const uint8_t a = verlAus ^ (1 << k.arg); if (verlDa & ~a) { verlAus = a; neu = true; } break; }
        case K_VERL_TAG: verlTag += k.arg; if (verlTag < 0) verlTag = 0; if (verlTag > TAGE_MAX - 1) verlTag = TAGE_MAX - 1; wuensche |= W_VERL_TAG; neu = true; break;
        case K_NETZ:
          snprintf(zielSsid, sizeof zielSsid, "%s", g.netze[k.arg].ssid);
          eingabe[0] = 0; tastZweck = 0; tastModus = 0;
          if (g.netze[k.arg].offen) { bestaetige(); break; }
          gehe(S_TASTATUR); break;
        case K_WEITERE: netzSeite++; neu = true; break;
        case K_NEU_NETZE: netzSeite = 0; wuensche |= W_SCAN; gehe(S_NETZE); break;
        case K_NAME: eingabe[0] = 0; tastZweck = 1; tastModus = 0; gehe(S_TASTATUR); break;
        case K_TASTE: tippeTaste(k.arg); neu = true; break;
        case K_ZEIGEN: zeigen = !zeigen; neu = true; break;
        case K_VERBINDEN: bestaetige(); neu = true; break;
        case K_NOCHMAL: tastZweck = 0;   // im Feld steht noch das eben Eingetippte; e->pass gehört schon wieder zum alten WLAN
          gehe(S_TASTATUR); break;
        case K_ZURUECK:
          if (seite == S_EINST) gehe(S_FLUSS);
          else if (seite == S_UPDATE) gehe(S_EINST);
          else if (seite == S_RESET) gehe(S_UPDATE);
          else if (seite == S_MODULE && modAendern && !einrichtung) { modAendern = false; gehe(S_MODULE); }
          else if (seite == S_MODULE) gehe(einrichtung ? S_ANLAGE : modVonFluss || ohneEinst ? S_FLUSS : S_EINST);
          else if (seite == S_SHELLY) { ohneWahl = false; gehe(S_SPEICHER); }
          else if (seite == S_TASTATUR) gehe(S_NETZE);
          else if (seite == S_ZAHL) gehe(zahlFeld == 5 ? S_SPEICHER : zahlZurueck);
          else gehe(einrichtung ? S_NETZE : S_EINST);
          break;
        case K_GERAET: { Fund z[SP_MAX]; bool stumm[SP_MAX]; if (k.arg < spZeilen(g, z, stumm)) spTippe(g, z[k.arg].ip); neu = true; break; }
        case K_SP_FERTIG: if (wahlNehmen(g)) wuensche |= W_GERAET | W_SICHERN; nachSpeicher(g, false); break;
        case K_NEU_SUCHEN: wahlDa = false; wuensche |= W_SUCHE; neu = true; break;
        case K_IP: zahlStart(5, g); break;
        case K_SP_AENDERN: wahlDa = false; wuensche |= W_SUCHE; gehe(S_SPEICHER); break;
        case K_WLAN_AENDERN: netzSeite = 0; wuensche |= W_SCAN; gehe(S_NETZE); break;
        case K_FELD: zahlStart(k.arg, g); break;
        case K_SPRACHE: {   // blättern: arg 0 = zurück, 1 = vor
          int pos = 0; for (int i = 0; i < SPRACHEN_ANZ; i++) if (SPRACH_REIHE[i] == sprache % SPRACHEN_ANZ) pos = i;
          pos = (pos + (k.arg ? 1 : SPRACHEN_ANZ - 1)) % SPRACHEN_ANZ;
          sprache = e->sprache = SPRACH_REIHE[pos];
          wuensche |= W_SICHERN; neu = true; break;
        }
        case K_REGLER: {
          int p = (int)lroundf((x - 34) / 412.0f * 20) * 5;
          e->nachtHell = p < 5 ? 5 : p > 100 ? 100 : p;
          wuensche |= W_SICHERN | W_HELL; neu = true; break;
        }
        case K_ZAHL: {
          int n = (int)strlen(eingabe);
          if (k.arg == 8) { if (n) eingabe[n - 1] = 0; }
          else if (n < (zahlFeld == 5 ? 15 : zahlFeld == 6 ? plzStellen(e->zone) : 5)) { eingabe[n] = (char)k.arg; eingabe[n + 1] = 0; }
          neu = true; break;
        }
        case K_OK:
          if (zahlFeld < 4) { int v = atoi(eingabe); if ((eingabe[0] || zahlSp < SP_MAX) && v >= (zahlSp >= SP_MAX) && v <= (zahlSp >= SP_MAX ? 30000 : 3000)) {   // 0 oder leer = Eingang nicht belegt (André, 22.12., Patrizia, 29.12.)
            e->wp(zahlSp)[zahlFeld] = v; e->ges(zahlSp) |= 1 << zahlFeld; } }
          else if (zahlFeld == 4) {
            int v = atoi(eingabe);
            if (v >= 0 && v <= 100000) { e->cap = v; if (v > 0) e->gesetzt |= 0x10; else e->gesetzt &= ~0x10; }   // 0 = wieder aus den Packs
          }
          else if (zahlFeld == 6) { if (eingabe[0] && (int)strlen(eingabe) != plzStellen(e->zone)) break; snprintf(e->plz, sizeof e->plz, "%s", eingabe); wuensche |= W_ZONE; }   // Kanaren: andere Zeitzone
          else {
            if (!ipGueltig(eingabe)) break;
            // Kommt zur Auswahl dazu. Antwortet der eingetragene nicht (oder lief noch keine Suche), ersetzt die neue Adresse ihn
            if (!wahlDa && !e->ohneSp()) { wahlAnz = 0; for (int i = 0; i < e->mehrAnz; i++) wahlDazu(e->mehr[i].ip); }
            else for (int i = wahlAnz - 1; i >= 0; i--) if (!gefunden(g, wahl[i]) && !strcmp(wahl[i], e->ip)) wahlWeg(i);
            if (wahlNr("ha") >= 0) wahlAnz = 0;
            if (wahlAnz >= SP_MAX) wahlWeg(wahlAnz - 1);
            wahlDazu(eingabe);
            if (wahlNehmen(g)) wuensche |= W_GERAET | W_SICHERN;
            nachSpeicher(g, false); break;
          }
          wuensche |= W_SICHERN; gehe(zahlZurueck); break;
        case K_WEITER_START: netzSeite = 0; wuensche |= W_SCAN | W_SICHERN; gehe(S_NETZE); break;
        case K_FERTIG: einrichtung = false; wuensche |= W_SICHERN; gehe(S_FLUSS); break;
      }
      return;
    }
  }
};

// Intro nach dem Einschalten: der PV-Monitor (wie das App-Icon), darunter
// Name und Firmware. Steht ein paar Sekunden.
static void intro(Leinwand &L, int build) {
  L.fuellen(C_BG);
  const float k = 12;                       // 24er Kachel -> 288 px
  pvmZeichnung(L, 240 - 12 * k, 186 - 12 * k, k, 6, C_BAT);
  L.text(240, 392, "PV-Monitor", S261, C_TEXT, 1);
  char t[40], fw[20]; fwName(fw, sizeof fw, build);
  snprintf(t, sizeof t, "Firmware %s", fw);
  L.text(240, 432, t, M142, C_MUTED, 1);
}
