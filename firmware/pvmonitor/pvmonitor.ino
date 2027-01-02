// PV-Monitor - Firmware für das Wandbild (Guition ESP32-S3-4848S040, 480 x 480)
//
// Liest den Speicher im WLAN über dessen lokale Schnittstelle
// (GET http://<IP>/properties/report) und zeigt dieselben Seiten wie die App:
// Energiefluss, Zustand und den Tagesverlauf, den der Monitor selbst mitschreibt.
// Nur lesen - der Monitor schreibt nichts an den Speicher.
//
// Aufteilung:
//   Kern 0  Netz-Task: WLAN, Suche nach Netzen und Speichern, Abfrage alle 3 s,
//           Uhrzeit, Verlauf mitschreiben
//   Kern 1  loop(): Touch, Zeichnen, laufende Striche
// Das Zeichnen selbst steckt in seiten.h und leinwand.h und hat keine
// Arduino-Abhängigkeit; wasm/monitor.cpp zeichnet damit dieselben Seiten in der App.
//
// Einbaulage: Der Halter dreht das Board um 90 Grad im Uhrzeigersinn, die
// USB-Buchse zeigt nach unten. Die Leinwand liegt deshalb im Speicher schon in
// der Lage des Panels (siehe leinwand.h), der Touch wird zurückgerechnet.

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <time.h>
#include <WiFiClientSecure.h>
#include <Update.h>
#include "esp_ota_ops.h"
#include "lwip/sockets.h"
#include "seiten.h"
#include "bildlage.h"
#include "demo.h"
#include "zertifikate.h"
#include "preis.h"
#include "plz.h"
#include "hass.h"
#include "fremd.h"
#include "mdns.h"

#ifndef FW_BUILD
#define FW_BUILD 0
#endif

static const int PIN_LICHT = 38;        // Hintergrundlicht, PWM
static const int PIN_SDA   = 19;        // I2C zum Touch GT911
static const int PIN_SCL   = 45;
static const uint8_t GT911_ADDRS[2] = {0x5D, 0x14};

// ---------- Panel wie im Herstellerdemo (Build 6/7 auf dem Board bestätigt) ----------
Arduino_ESP32RGBPanel *bus = new Arduino_ESP32RGBPanel(
  39 /* CS */, 48 /* SCK */, 47 /* SDA */,
  18 /* DE */, 17 /* VSYNC */, 16 /* HSYNC */, 21 /* PCLK */,
  11 /* R0 */, 12 /* R1 */, 13 /* R2 */, 14 /* R3 */,  0 /* R4 */,
   8 /* G0 */, 20 /* G1 */,  3 /* G2 */, 46 /* G3 */,  9 /* G4 */, 10 /* G5 */,
   4 /* B0 */,  5 /* B1 */,  6 /* B2 */,  7 /* B3 */, 15 /* B4 */);
// Startfolge des ST7701 wortgleich aus der Bibliothekskopie im Herstellerpaket
// (1-Demo/Demo_Arduino/Libraries/Arduino_GFX-master). Die gleichnamige Fassung
// 1.2.9 aus dem Bibliotheksverwalter ist nicht dieselbe: Der Hersteller hat
// COLCTRL (0xCD) auf 0x00 gesetzt (sein Kommentar nennt das Original 0x08) und "Umkehr an" (0x21)
// herausgenommen. 0xCD legt fest, wie die 16 Datenleitungen auf die Farbbits
// des Panels verteilt werden. Mit 0x08 kamen reine Farben richtig an, Mischtöne
// aber verdreht - der fast schwarze Grund wurde orange (Build 9). Die
// Farbumkehr braucht das Panel trotzdem, siehe setup().
static const uint8_t herstellerInit[] = {
    BEGIN_WRITE,
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x10,

    WRITE_C8_D16, 0xC0, 0x3B, 0x00,
    WRITE_C8_D16, 0xC1, 0x0D, 0x02,
    WRITE_C8_D16, 0xC2, 0x31, 0x05,
    WRITE_C8_D8, 0xCD, 0x00,//0x08

    WRITE_COMMAND_8, 0xB0, // Positive Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x11, 0x18, 0x0E,
    0x11, 0x06, 0x07, 0x08,
    0x07, 0x22, 0x04, 0x12,
    0x0F, 0xAA, 0x31, 0x18,

    WRITE_COMMAND_8, 0xB1, // Negative Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x11, 0x19, 0x0E,
    0x12, 0x07, 0x08, 0x08,
    0x08, 0x22, 0x04, 0x11,
    0x11, 0xA9, 0x32, 0x18,

    // PAGE1
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x11,

    WRITE_C8_D8, 0xB0, 0x60, // Vop=4.7375v
    WRITE_C8_D8, 0xB1, 0x32, // VCOM=32
    WRITE_C8_D8, 0xB2, 0x07, // VGH=15v
    WRITE_C8_D8, 0xB3, 0x80,
    WRITE_C8_D8, 0xB5, 0x49, // VGL=-10.17v
    WRITE_C8_D8, 0xB7, 0x85,
    WRITE_C8_D8, 0xB8, 0x21, // AVDD=6.6 & AVCL=-4.6
    WRITE_C8_D8, 0xC1, 0x78,
    WRITE_C8_D8, 0xC2, 0x78,

    WRITE_COMMAND_8, 0xE0,
    WRITE_BYTES, 3, 0x00, 0x1B, 0x02,

    WRITE_COMMAND_8, 0xE1,
    WRITE_BYTES, 11,
    0x08, 0xA0, 0x00, 0x00,
    0x07, 0xA0, 0x00, 0x00,
    0x00, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE2,
    WRITE_BYTES, 12,
    0x11, 0x11, 0x44, 0x44,
    0xED, 0xA0, 0x00, 0x00,
    0xEC, 0xA0, 0x00, 0x00,

    WRITE_COMMAND_8, 0xE3,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE4, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 16,
    0x0A, 0xE9, 0xD8, 0xA0,
    0x0C, 0xEB, 0xD8, 0xA0,
    0x0E, 0xED, 0xD8, 0xA0,
    0x10, 0xEF, 0xD8, 0xA0,

    WRITE_COMMAND_8, 0xE6,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE7, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE8,
    WRITE_BYTES, 16,
    0x09, 0xE8, 0xD8, 0xA0,
    0x0B, 0xEA, 0xD8, 0xA0,
    0x0D, 0xEC, 0xD8, 0xA0,
    0x0F, 0xEE, 0xD8, 0xA0,

    WRITE_COMMAND_8, 0xEB,
    WRITE_BYTES, 7,
    0x02, 0x00, 0xE4, 0xE4,
    0x88, 0x00, 0x40,

    WRITE_C8_D16, 0xEC, 0x3C, 0x00,

    WRITE_COMMAND_8, 0xED,
    WRITE_BYTES, 16,
    0xAB, 0x89, 0x76, 0x54,
    0x02, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0x20,
    0x45, 0x67, 0x98, 0xBA,

    //-----------VAP & VAN---------------
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x13,

    WRITE_C8_D8, 0xE5, 0xE4,

    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x00,

    WRITE_C8_D8, 0x3A, 0x60, // 0x70 RGB888, 0x60 RGB666, 0x50 RGB565

    //WRITE_COMMAND_8, 0x21,0X00,
    //END_WRITE,
     
    DELAY, 10,
    WRITE_COMMAND_8, 0x11, // Sleep Out
    END_WRITE,

    DELAY, 120,

    BEGIN_WRITE,
    WRITE_COMMAND_8, 0x29, // Display On

    END_WRITE};

Arduino_ST7701_RGBPanel *gfx = new Arduino_ST7701_RGBPanel(
  bus, GFX_NOT_DEFINED, 0, true /* IPS */, 480, 480,
  herstellerInit, sizeof(herstellerInit), true /* BGR */,
  10, 8, 50, 10, 8, 20);

// ---------- gemeinsamer Zustand ----------
static Einst ein;
static Lage lage;                       // vom Netz-Task gefüllt, unter Sperre
static Verlauf verl;                    // vom Netz-Task geschrieben, unter Sperre
static Verlauf verlUI;                  // Kopie fürs Zeichnen
static Oberflaeche ui;
static SemaphoreHandle_t sperre;

enum { A_SCAN = 1, A_VERBINDEN = 2, A_SUCHE = 4, A_ZEIT = 8, A_UPD_PRUEFEN = 16, A_UPD_LADEN = 32 };
static volatile uint32_t anfragen = 0;
static portMUX_TYPE anfrageMux = portMUX_INITIALIZER_UNLOCKED;
static void anfrage(uint32_t bit) { portENTER_CRITICAL(&anfrageMux); anfragen |= bit; portEXIT_CRITICAL(&anfrageMux); }
static uint32_t holeAnfragen() {
  portENTER_CRITICAL(&anfrageMux); uint32_t a = anfragen; anfragen = 0; portEXIT_CRITICAL(&anfrageMux);
  return a;
}
static volatile uint32_t letzteOk = 0;  // millis() des letzten guten Berichts, 0 = nie
static volatile bool datenNeu = false, listeNeu = false;
static volatile int verbindErgebnis = 0;    // 0 nichts, 2 ok, 3 Fehler

static uint16_t *fb = nullptr, *basisBuf = nullptr, *arbeitBuf = nullptr, *teilBuf = nullptr;
// Zwei Leinwände: "basis" ist das, was gerade zu sehen ist (Grund für die
// Striche), in "arbeit" wird die nächste Seite gezeichnet. So laufen die
// Striche weiter, während neu gezeichnet wird - vorher stockten sie bei jedem
// Bericht (alle 3 s) für die Dauer des Neuzeichnens.
static Leinwand basis, arbeit;
static SemaphoreHandle_t bildSperre;
static int bildLage = 0;              // wie das Board eingebaut ist, siehe bildlage.h
static bool ersterAufbau = true;      // beim ersten Bild alles kopieren   // fb und basis: Striche-Task gegen Seitenwechsel
static const int TEIL_PX = 12288;   // Striche, Suchring und Weihnachts-Funkeln (13.12.: 8192 -> 12288)

// Eigene Sperre für die Tagesdateien: Schreiben in den Flash dauert, darauf soll die Oberfläche nicht warten (21.12.).
// Reihenfolge immer dateiSperre vor sperre, nie umgekehrt.
static SemaphoreHandle_t dateiSperre;
static void sperren() { xSemaphoreTake(sperre, portMAX_DELAY); }
static void freigeben() { xSemaphoreGive(sperre); }

// =====================================================================
// Einstellungen
// =====================================================================
static void einstLaden() {
  Preferences prefs;   // je Aufruf eigenes Objekt - beide Kerne sichern
  prefs.begin("pvm", true);
  prefs.getString("ssid", ein.ssid, sizeof ein.ssid);
  prefs.getString("pass", ein.pass, sizeof ein.pass);
  prefs.getString("ip", ein.ip, sizeof ein.ip);
  prefs.getString("host", ein.host, sizeof ein.host);
  prefs.getString("prod", ein.produkt, sizeof ein.produkt);
  prefs.getString("plz", ein.plz, sizeof ein.plz);
  prefs.getString("zip", ein.zaehler, sizeof ein.zaehler);
  ein.mehrAnz = 0;
  if (prefs.isKey("mehr")) { size_t l = prefs.getBytesLength("mehr"); if (l && l <= sizeof ein.mehr && l % sizeof(Fund) == 0) { prefs.getBytes("mehr", ein.mehr, l); ein.mehrAnz = l / sizeof(Fund); } }
  for (int i = 0; i < ein.mehrAnz; i++) { Fund &f = ein.mehr[i]; f.ip[sizeof f.ip - 1] = f.host[sizeof f.host - 1] = f.produkt[sizeof f.produkt - 1] = 0; }
  if (prefs.getBytesLength("peaks") == sizeof ein.peaks) prefs.getBytes("peaks", ein.peaks, sizeof ein.peaks);
  // Weitere Speicher (20.12.). Kürzer ist erlaubt: bis Firmware 2026-12-20.2 waren es höchstens drei Speicher, der Rest bleibt Vorgabe
  { size_t l = prefs.isKey("mwp") ? prefs.getBytesLength("mwp") : 0; if (l && l <= sizeof ein.mehrWp && l % sizeof ein.mehrWp[0] == 0) prefs.getBytes("mwp", ein.mehrWp, l); }
  { size_t l = prefs.isKey("mgs") ? prefs.getBytesLength("mgs") : 0; if (l && l <= sizeof ein.mehrGes) prefs.getBytes("mgs", ein.mehrGes, l); }
  ein.shAnz = 0;                                               // Shellys als zweite Solarquelle
  { size_t l = prefs.isKey("sh") ? prefs.getBytesLength("sh") : 0; if (l && l <= sizeof ein.sh && l % sizeof(Einst::Sh) == 0) { prefs.getBytes("sh", ein.sh, l); ein.shAnz = l / sizeof(Einst::Sh); } }
  for (int i = 0; i < ein.shAnz; i++) ein.sh[i].ip[sizeof ein.sh[i].ip - 1] = ein.sh[i].name[sizeof ein.sh[i].name - 1] = 0;
  ein.cap = prefs.getInt("cap", 0);
  // Was eingetragen ist (grün) und was Vorgabe (gelb). Ältere Boards kennen das noch nicht: dort gilt alles,
  // was von der Vorgabe 200 Wp abweicht, als eingetragen.
  if (prefs.isKey("gs")) ein.gesetzt = prefs.getUChar("gs", 0);
  else { ein.gesetzt = ein.cap > 0 ? 0x10 : 0; for (int i = 0; i < 4; i++) if (ein.peaks[i] != 200) ein.gesetzt |= 1 << i; }
  ein.nachtHell = prefs.getInt("hell", 20);
  ein.zone = prefs.getInt("zone", 0);
  ein.sprache = prefs.getInt("spr", 0);
  ein.lage = lageGueltig(prefs.getInt("lage", 0));
  prefs.end();
  if (ein.zone < 0 || ein.zone >= ZONEN_ANZ) ein.zone = 0;
  if (ein.sprache < 0 || ein.sprache >= SPRACHEN_ANZ) ein.sprache = 0;
  sprache = ein.sprache;
}
// ---------------------------------------------------------------------
// Einstellungen aus der App übernehmen (Eugen 4.12.)
// Direkt nach dem Flashen schickt die App über dasselbe USB-Kabel eine Zeile
//   PVMCFG ip=<Speicher>&pr=<Modell>&z=<Zähler>&plz=..&zo=..&sp=..&p0..p3=..&cap=..
// (Werte URL-kodiert, fehlende Schlüssel bleiben unverändert). Der Monitor
// lauscht dafür kurz beim Start, speichert alles und antwortet "PVMCFG OK".
// Das WLAN wird nicht übertragen – das wählt man wie gewohnt am PV-Monitor.
// ---------------------------------------------------------------------
static void urlDecode(const char *a, const char *e, char *ziel, size_t n) {
  size_t k = 0;
  auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; };
  while (a < e && k + 1 < n) {
    if (*a == '%' && a + 2 < e && hex(a[1]) >= 0 && hex(a[2]) >= 0) { ziel[k++] = (char)(hex(a[1]) * 16 + hex(a[2])); a += 3; }
    else if (*a == '+') { ziel[k++] = ' '; a++; }
    else ziel[k++] = *a++;
  }
  ziel[k] = 0;
}
static bool konfigAnwenden(const char *z) {
  if (strncmp(z, "PVMCFG ", 7)) return false;
  const char *p = z + 7;
  bool etwas = false;
  while (*p) {
    const char *gl = strchr(p, '='), *amp = strchr(p, '&');
    if (!amp) amp = p + strlen(p);
    if (gl && gl < amp) {
      char k[8] = ""; size_t kl = gl - p; if (kl < sizeof k) { memcpy(k, p, kl); k[kl] = 0; }
      char v[80]; urlDecode(gl + 1, amp, v, sizeof v);
      auto setz = [&](char *ziel, size_t n) { snprintf(ziel, n, "%s", v); etwas = true; };
      // Adressen nur übernehmen, wenn es echte IPv4-Adressen sind (Prüfung 6.12.)
      auto ipOk = [&]() { IPAddress a; return !v[0] || a.fromString(v); };
      if (!strcmp(k, "os")) { if (atoi(v)) { ein.ip[0] = ein.host[0] = ein.produkt[0] = 0; ein.mehrAnz = 0; etwas = true; } }   // PV-Anlage ohne Speicher
      else if (!strcmp(k, "ip")) { if (ipOk()) { setz(ein.ip, sizeof ein.ip); ein.mehrAnz = 0; } }
      else if (!strcmp(k, "ha")) { if (atoi(v)) { snprintf(ein.ip, sizeof ein.ip, HA_IP); snprintf(ein.produkt, sizeof ein.produkt, HA_PRODUKT); ein.host[0] = 0; ein.mehrAnz = 0; etwas = true; } }   // Home Assistant
      else if (!strcmp(k, "m")) {                          // weitere Speicher: IPs mit Komma, steht hinter "ip"
        ein.mehrAnz = 0; for (int i = 0; i < SP_MAX - 1; i++) ein.mehrLeer(i);
        for (char *q = strtok(v, ","); q && ein.mehrAnz < SP_MAX - 1; q = strtok(nullptr, ",")) {
          IPAddress a; if (!a.fromString(q)) continue;
          ein.mehr[ein.mehrAnz] = Fund(); snprintf(ein.mehr[ein.mehrAnz++].ip, sizeof(Fund::ip), "%s", q); etwas = true;
        }
      }
      else if (!strcmp(k, "h")) setz(ein.host, sizeof ein.host);
      else if (!strcmp(k, "pr")) setz(ein.produkt, sizeof ein.produkt);
      else if (!strcmp(k, "z")) { if (ipOk()) setz(ein.zaehler, sizeof ein.zaehler); }
      else if (!strcmp(k, "plz")) setz(ein.plz, sizeof ein.plz);
      else if (!strcmp(k, "zo")) { int x = atoi(v); if (x >= 0 && x < ZONEN_ANZ) { ein.zone = x; etwas = true; } }
      else if (!strcmp(k, "sp")) { int x = atoi(v); if (x >= 0 && x < SPRACHEN_ANZ) { ein.sprache = x; etwas = true; } }
      else if (k[0] == 'w' && k[1] >= '1' && k[1] < '0' + SP_MAX && !k[2]) {   // weiterer Speicher: Bits, dann 4 × Wp, mit Komma
        int s = k[1] - '0', i = -1;
        for (char *q = strtok(v, ","); q && i < 4; q = strtok(nullptr, ","), i++) {
          int x = atoi(q); if (i < 0) ein.ges(s) = x & (0x0F | SOLAR_AUS); else if (x >= 0 && x <= 5000) ein.wp(s)[i] = x;
        }
        etwas = true;
      }
      else if (k[0] == 'x' && k[1] >= '0' && k[1] < '0' + SH_MAX && !k[2]) {   // Shelly mit Solar: IP,Bits,Wp,Name – x0 fängt die Liste neu an
        if (k[1] == '0') ein.shAnz = 0;
        char *t[4] = {v, nullptr, nullptr, nullptr}; int n = 1;
        for (char *q = v; *q && n < 4; q++) if (*q == ',') { *q = 0; t[n++] = q + 1; }
        IPAddress a;
        if (n == 4 && a.fromString(t[0]) && ein.shNr(t[0]) < 0 && strcmp(t[0], ein.zaehler) && ein.shTippe(t[0], t[3])) {
          Einst::Sh &s = ein.sh[ein.shAnz - 1]; int x = atoi(t[2]); if (x > 0 && x <= 30000) s.wp = x; s.ges = atoi(t[1]) & 1; etwas = true;
        }
      }
      else if (!strcmp(k, "so")) { if (atoi(v)) ein.gesetzt &= ~SOLAR_AUS; else ein.gesetzt |= SOLAR_AUS; etwas = true; }
      else if (!strcmp(k, "ro")) { ein.lage = lageGueltig(atoi(v)); etwas = true; }
      else if (!strcmp(k, "cap")) { int x = atoi(v); if (x >= 0 && x <= 100000) { ein.cap = x; if (x > 0) ein.gesetzt |= 0x10; etwas = true; } }
      else if (k[0] == 'p' && k[1] >= '0' && k[1] <= '3' && !k[2]) { int x = atoi(v); if (*v && x >= 0 && x <= 5000) { ein.peaks[k[1] - '0'] = x; ein.gesetzt |= 1 << (k[1] - '0'); etwas = true; } }
    }
    p = *amp ? amp + 1 : amp;
  }
  return etwas;
}
static void einstSichern();
static void konfigEmpfangen(uint32_t ms) {
  static char zeile[1600]; size_t n = 0; uint32_t bytes = 0;
  while (Serial.available()) Serial.read();   // Reste aus dem Start verwerfen
  // Die App wartet auf dieses Zeichen und schickt ihre Zeile erst danach -
  // vorher lief der Empfangspuffer während des Starts über (Eugen 11.12.).
  Serial.println("PVMCFG?");
  uint32_t ab = millis();
  while (millis() - ab < ms) {
    while (Serial.available()) {
      int c = Serial.read(); bytes++;
      if (c == '\r') continue;
      if (c == '\n') {
        zeile[n] = 0; n = 0;
        if (konfigAnwenden(zeile)) {
          if (ein.sprache < 0 || ein.sprache >= SPRACHEN_ANZ) ein.sprache = 0;
          sprache = ein.sprache;
          einstSichern();
          Serial.printf("PVMCFG OK (Speicher %s)\n", ein.ip[0] ? "ja" : ein.ohneSp() ? "ohne" : "nein");
          return;
        }
      } else if (n + 1 < sizeof zeile) zeile[n++] = (char)c;
    }
    delay(10);
  }
  Serial.printf("PVMCFG: keine Einstellungen (%u Byte empfangen)\n", (unsigned)bytes);
}
static volatile bool wlanProbe = false;        // neues WLAN wird gerade ausprobiert: noch nicht sichern, sonst bliebe ein falsches Passwort stehen
static void einstSichern() {
  // Unter der Sperre: sonst schreibt der eine Kern halb geänderte Einstellungen des anderen (Prüfung 21.12.).
  // Aufrufer halten die Sperre nie selbst.
  sperren();
  Preferences prefs;   // je Aufruf eigenes Objekt - beide Kerne sichern
  prefs.begin("pvm", false);
  if (!wlanProbe) { prefs.putString("ssid", ein.ssid); prefs.putString("pass", ein.pass); }
  prefs.putString("ip", ein.ip); prefs.putString("host", ein.host); prefs.putString("prod", ein.produkt); prefs.putString("plz", ein.plz); prefs.putString("zip", ein.zaehler);
  if (ein.mehrAnz) prefs.putBytes("mehr", ein.mehr, ein.mehrAnz * sizeof(Fund)); else if (prefs.isKey("mehr")) prefs.remove("mehr");
  prefs.putBytes("peaks", ein.peaks, sizeof ein.peaks);
  if (ein.mehrAnz) { prefs.putBytes("mwp", ein.mehrWp, sizeof ein.mehrWp); prefs.putBytes("mgs", ein.mehrGes, sizeof ein.mehrGes); }
  else if (prefs.isKey("mwp")) { prefs.remove("mwp"); prefs.remove("mgs"); }
  if (ein.shAnz) prefs.putBytes("sh", ein.sh, ein.shAnz * sizeof(Einst::Sh)); else if (prefs.isKey("sh")) prefs.remove("sh");
  prefs.putInt("cap", ein.cap); prefs.putUChar("gs", ein.gesetzt); prefs.putInt("hell", ein.nachtHell);
  prefs.putInt("zone", ein.zone); prefs.putInt("spr", ein.sprache); prefs.putInt("lage", ein.lage);
  prefs.end();
  freigeben();
}
// Nur WLAN-Zugang zurückholen, z. B. nach einem misslungenen Wechsel
static void wlanAusSpeicher(char *ssid, char *pass) {
  Preferences prefs;   // je Aufruf eigenes Objekt - beide Kerne sichern
  prefs.begin("pvm", true);
  prefs.getString("ssid", ssid, 33); prefs.getString("pass", pass, 65);
  prefs.end();
}

// =====================================================================
// Verlauf: 5-Minuten-Mittel und Tagesenergie, alle 15 min gesichert
// =====================================================================
static Buchung buchung;                  // 5-Minuten-Mittel und Integration (seiten.h, gleich in der App)
// Auf- und Untergang lernt der Monitor aus dem eigenen Verlauf: erste und
// letzte Minute mit Solarleistung des Vortags. Er kennt keinen Standort, und
// so braucht es keine weitere Einstellung. Am ersten Tag ist die Sonne nicht zu sehen.
static int sonneAuf = -1, sonneUnter = -1;
static void sonneLernen(const Verlauf &v) {
  int a = -1, u = -1;
  for (int i = 0; i < SLOTS; i++) if (v.solar[i] > 5) { if (a < 0) a = i; u = i; }
  if (a < 0 || u - a < 24) return;                 // weniger als 2 h Sonne: nichts lernen
  sonneAuf = a * 5; sonneUnter = (u + 1) * 5;
  Preferences p; p.begin("sonne", false); p.putInt("auf", sonneAuf); p.putInt("unter", sonneUnter); p.end();
}
static uint32_t letzteSicherung = 0;

// Verlauf einer Woche im Dateibereich (Partition "spiffs" ab 0x810000, LittleFS).
// Der liegt hinter dem Programm: weder das Update über WLAN noch das Flashen
// über USB aus der App schreibt dorthin - die Statistik bleibt also erhalten.
// Je Tag eine Datei /vJJJJMMTT.bin (2,3 KB), die sieben neuesten bleiben.
// Bis Firmware 20 lag nur ein Tag im NVS; der wird beim ersten Start übernommen.
static bool fsOk = false;
static const int TAGE = TAGE_MAX;               // ein Monat (Eugen 21.12., vorher 7)
static const int TAGE_PUF = TAGE + 16;           // Liste aller Tagesdateien, mit Luft für Reste
static void tagPfad(char *b, int n, uint32_t tag) { snprintf(b, n, "/v%08lu.bin", (unsigned long)tag); }
// Gespeicherte Tage, neuester zuerst
static volatile bool tageNeu = true;            // Tagesdateien geändert: die Anzeige liest ihre Liste neu
static int tageListe(uint32_t *t, int max) {
  int n = 0;
  if (!fsOk) return 0;
  File d = LittleFS.open("/");
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    const char *nm = f.name(); if (*nm == '/') nm++;
    if (nm[0] == 'v' && (f.size() == sizeof(Verlauf) || f.size() == VERLAUF_ALT)) {
      uint32_t tg = strtoul(nm + 1, nullptr, 10);
      if (tg > 20000000 && n < max) t[n++] = tg;
    }
    f.close();
  }
  d.close();
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && t[j] > t[j - 1]; j--) { uint32_t x = t[j]; t[j] = t[j - 1]; t[j - 1] = x; }
  return n;
}
static bool tagLesen(uint32_t tag, Verlauf &v) {
  char p[24]; tagPfad(p, sizeof p, tag);
  File f = LittleFS.open(p, "r");
  if (!f) return false;
  // Dateien vor Firmware 46 haben noch keinen Ladestand: nur den vorderen Teil lesen, soc bleibt leer
  unsigned gr = f.size();
  v.leeren(0);
  bool ok = (gr == sizeof(Verlauf) || gr == VERLAUF_ALT) && f.read((uint8_t *)&v, gr) == gr;
  f.close();
  return ok && v.tag == tag;
}
// Aufräumen bei jedem Start: Im Dateibereich bleibt nur, was die Firmware
// kennt - die neuesten TAGE Tagesdateien in der aktuellen Größe. Alles
// andere (Reste abgebrochener Schreibvorgänge, Dateien eines älteren
// Formats, Versuche) wird gelöscht. So sammelt sich über die Jahre nichts an.
static void verlaufSichern();
static void aufraeumen() {
  if (!fsOk) return;
  uint32_t t[TAGE_PUF]; int n = tageListe(t, TAGE_PUF);     // nur gültige, neueste zuerst
  char weg[16][32]; int w = 0;
  File d = LittleFS.open("/");
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    const char *nm = f.name(); if (*nm == '/') nm++;
    bool behalten = false;
    if (nm[0] == 'v' && (f.size() == sizeof(Verlauf) || f.size() == VERLAUF_ALT) && !f.isDirectory()) {
      uint32_t tg = strtoul(nm + 1, nullptr, 10);
      for (int i = 0; i < n && i < TAGE; i++) if (t[i] == tg) behalten = true;
    }
    if (nm[0] == 'n' && !f.isDirectory() && atoi(nm + 1) > FW_BUILD) behalten = true;       // Neuerungsliste einer neueren Firmware
    if (!behalten && w < 16) snprintf(weg[w++], 32, "/%s", nm);
    f.close();
  }
  d.close();
  for (int i = 0; i < w; i++) { Serial.printf("Aufräumen: %s\n", weg[i]); LittleFS.remove(weg[i]) || LittleFS.rmdir(weg[i]); }
  Serial.printf("Dateibereich: %u von %u KB belegt\n", (unsigned)(LittleFS.usedBytes() / 1024), (unsigned)(LittleFS.totalBytes() / 1024));
}
static void verlaufLaden() {
  verl.leeren(0);
  uint32_t t[TAGE_PUF];
  bool ausDatei = fsOk && tageListe(t, TAGE_PUF) > 0 && tagLesen(t[0], verl);
  Preferences prefs;   // Übernahme aus dem NVS (bis Firmware 20), danach dort löschen
  prefs.begin("verlauf", false);
  if (!ausDatei && prefs.getBytesLength("tag") == sizeof(Verlauf)) prefs.getBytes("tag", &verl, sizeof(Verlauf));
  if (fsOk) prefs.clear();
  prefs.end();
  if (fsOk && !ausDatei && verl.tag) verlaufSichern();
}
// Schreibt eine Kopie des Verlaufs, ohne die Sperre der Oberfläche; der Aufrufer hält dateiSperre.
static void verlaufSchreiben(const Verlauf &v) {
  if (!v.tag) return;
  if (!fsOk) {                                   // Notlösung ohne Dateibereich
    Preferences prefs; prefs.begin("verlauf", false);
    prefs.putBytes("tag", &v, sizeof(Verlauf)); prefs.end();
    return;
  }
  // erst in eine Hilfsdatei, dann umbenennen - ein Stromausfall mitten im
  // Schreiben lässt so den alten Stand stehen
  char p[24]; tagPfad(p, sizeof p, v.tag);
  File f = LittleFS.open("/neu.tmp", "w");
  if (!f) return;
  bool ok = f.write((const uint8_t *)&v, sizeof(Verlauf)) == sizeof(Verlauf);
  f.close();
  if (!ok) return;
  // LittleFS ersetzt beim Umbenennen eine vorhandene Datei in einem Schritt -
  // nicht vorher löschen, sonst gäbe es einen Moment ganz ohne den Tag
  if (!LittleFS.rename("/neu.tmp", p)) { Serial.println("Verlauf: Sichern fehlgeschlagen"); return; }   // dann auch nichts Altes löschen
  // Ältere als die TAGE neuesten löschen
  uint32_t t[TAGE_PUF]; int n = tageListe(t, TAGE_PUF);
  for (int i = TAGE; i < n; i++) { tagPfad(p, sizeof p, t[i]); LittleFS.remove(p); }
  tageNeu = true;
}
static Verlauf verlKopie;                // Abzug zum Schreiben, nur unter dateiSperre
static void verlaufSichern() {
  xSemaphoreTake(dateiSperre, portMAX_DELAY);
  sperren(); verlKopie = verl; freigeben();
  verlaufSchreiben(verlKopie);
  xSemaphoreGive(dateiSperre);
}
// Letzte Vollladung je Akkumodul (NVS "voll", ein fester Block)
static VollListe vollListe; static bool vollNeu = false;   // vollNeu: erster Start mit dieser Funktion
static uint32_t datumHeute() { time_t j = time(nullptr); struct tm t; localtime_r(&j, &t); return t.tm_year < 124 ? 0 : (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }
static void vollLaden() {
  Preferences p; p.begin("voll", true);
  size_t l = p.isKey("l") ? p.getBytesLength("l") : 0;         // kürzer: aus der Zeit mit höchstens drei Speichern, bleibt gültig
  vollNeu = !l || l > sizeof vollListe || l % sizeof vollListe.e[0]; if (!vollNeu) p.getBytes("l", &vollListe, l);
  p.end();
}
static void vollSichern() { Preferences p; p.begin("voll", false); p.putBytes("l", &vollListe, sizeof vollListe); p.end(); }
// Beim ersten Mal die gespeicherte Woche nachholen. Sie kennt nur den Gesamt-Ladestand: bei einem einzigen Modul
// ist das dessen eigener, bei mehreren waren erst bei vollen 100 % alle voll.
static void vollNachholen(const Werte *w, int n) {
  int module = 0; for (int i = 0; i < n; i++) module += w[i].packs;
  static Verlauf v; uint32_t t[TAGE_PUF]; int tage = tageListe(t, TAGE_PUF);
  for (int k = 0; k < tage; k++) {
    if (!tagLesen(t[k], v)) continue;
    int16_t hoch = -1; for (int s = 0; s < SLOTS; s++) if (v.soc[s] > hoch) hoch = v.soc[s];
    if (hoch < (module == 1 ? VOLL_AB : 100)) continue;
    for (int i = 0; i < n; i++) for (int m = 0; m < w[i].packs; m++) if (w[i].pack[m].sn[0]) vollListe.merke(w[i].pack[m].sn, t[k]);
    return;                                        // neuester zuerst: der erste Treffer genügt
  }
}
static Verlauf verlAlt;                  // ein Vortag für die Anzeige
static uint32_t verlAltTag = 0;
// extra: Ertrag einer zweiten Solaranlage am Shelly (0 = keine)
static void verlaufBuchen(const Werte &w, float z, float extra) {
  time_t jetzt = time(nullptr); struct tm t; localtime_r(&jetzt, &t);
  if (t.tm_year < 124) return;                       // Uhr noch nicht gestellt
  uint32_t tag = (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
  uint32_t ms = millis();
  // Nur dieser Task bucht. Unter der Sperre wird bloß kopiert; geschrieben wird danach, damit Touch und Anzeige weiterlaufen.
  bool gestern = false, sichern = ms - letzteSicherung > 15UL * 60 * 1000;
  sperren(); bool wechsel = verl.tag != tag; freigeben();
  if (wechsel || sichern) xSemaphoreTake(dateiSperre, portMAX_DELAY);
  sperren();
  if (wechsel) {
    if (verl.tag) { verlKopie = verl; gestern = true; }
    verl.leeren(tag); buchung.neu();
  }
  buchung.buche(verl, t.tm_hour, t.tm_min, ms, w, z, extra);
  if (sichern && !gestern) verlKopie = verl;
  freigeben();
  if (gestern) { verlaufSchreiben(verlKopie); sonneLernen(verlKopie); }   // gestern festhalten und daraus lernen
  else if (sichern) { verlaufSchreiben(verlKopie); letzteSicherung = ms; }
  if (wechsel || sichern) xSemaphoreGive(dateiSperre);
}

// =====================================================================
// Netz-Task (Kern 0)
// =====================================================================
static bool zeitGestellt() { time_t j = time(nullptr); struct tm t; localtime_r(&j, &t); return t.tm_year >= 124; }

static void scanNetze() {
  // Ist das gespeicherte Netz nicht da (z. B. Hotel), versucht der ESP32 dauernd
  // neu zu verbinden und der Scan liefert nichts. Darum: Verbindungsversuch
  // anhalten, scannen (bei Fehler einmal wiederholen), danach weiter versuchen.
  bool getrennt = WiFi.status() != WL_CONNECTED;
  if (getrennt) { WiFi.setAutoReconnect(false); WiFi.disconnect(false, false); delay(200); }
  int n = WiFi.scanNetworks(false, false);
  if (n < 0) { WiFi.scanDelete(); delay(300); n = WiFi.scanNetworks(false, false); }
  Netz tmp[24]; int anz = 0;
  for (int i = 0; i < n && anz < 24; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    int dup = -1;
    for (int k = 0; k < anz; k++) if (!strcmp(tmp[k].ssid, s.c_str())) dup = k;
    if (dup >= 0) { if (WiFi.RSSI(i) > tmp[dup].rssi) tmp[dup].rssi = WiFi.RSSI(i); continue; }
    snprintf(tmp[anz].ssid, 33, "%s", s.c_str());
    tmp[anz].rssi = WiFi.RSSI(i);
    tmp[anz].offen = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    anz++;
  }
  WiFi.scanDelete();
  if (getrennt) {
    WiFi.setAutoReconnect(true);
    char s0[33], p0[65];
    sperren(); snprintf(s0, sizeof s0, "%s", ein.ssid); snprintf(p0, sizeof p0, "%s", ein.pass); freigeben();
    if (s0[0]) WiFi.begin(s0, p0);
  }
  for (int i = 0; i < anz; i++) for (int k = i + 1; k < anz; k++)
    if (tmp[k].rssi > tmp[i].rssi) { Netz x = tmp[i]; tmp[i] = tmp[k]; tmp[k] = x; }
  sperren();
  memcpy(lage.netze, tmp, sizeof(Netz) * anz); lage.netzAnz = anz; lage.scanLaeuft = false;
  freigeben();
  listeNeu = true;
  Serial.printf("WLAN: %d Netze gefunden\n", anz);
}

static bool verbinden(const char *ssid, const char *pass, uint32_t warteMs) {
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.begin(ssid, pass);
  uint32_t t0 = millis();
  while (millis() - t0 < warteMs) {
    if (WiFi.status() == WL_CONNECTED) return true;
    delay(200);
  }
  return false;
}

static bool mdnsLaeuft = false;
static void mdnsStart() {
  if (!mdnsLaeuft && MDNS.begin("pv-monitor")) mdnsLaeuft = true;
}

// Antwort höchstens 16 KB lesen. Beim Suchen antworten auch Router oder NAS
// mit großen Webseiten – die sollen den Speicher nicht füllen (Prüfung 6.12.).
struct Kappe : public Stream {
  String &s; size_t max;
  Kappe(String &z, size_t m) : s(z), max(m) {}
  size_t write(uint8_t c) override { if (s.length() >= max) return 0; s += (char)c; return 1; }
  size_t write(const uint8_t *b, size_t n) override {
    if (s.length() + n > max) return 0;
    for (size_t i = 0; i < n; i++) s += (char)b[i];
    return n;
  }
  int available() override { return 0; } int read() override { return -1; } int peek() override { return -1; } void flush() override {}
};
static bool holeText(HTTPClient &http, String &b, int max = 16384) {
  int len = http.getSize();
  if (len > max) return false;
  b.reserve(len > 0 ? len + 1 : 4096);
  Kappe k(b, max);
  return http.writeToStream(&k) > 0;
}

// Eine Antwort von http://<ip><pfad> holen. Ergebnis: HTTP-Code, 200 nur mit
// vollständig gelesenem Text; ≤ 0 = keine Verbindung oder keine Antwort.
static int holeAntwort(const char *ip, const char *pfad, int timeoutMs, String &b, const char *frage = nullptr) {   // frage: per POST als JSON
  HTTPClient http;
  char url[64]; snprintf(url, sizeof url, "http://%s%s", ip, pfad);
  http.setConnectTimeout(timeoutMs); http.setTimeout(timeoutMs);
  if (!http.begin(url)) return 0;
  if (frage) http.addHeader("Content-Type", "application/json");
  int code = frage ? http.POST((uint8_t *)frage, strlen(frage)) : http.GET();
  if (code == 200 && !holeText(http, b)) code = 0;
  http.end();
  return code;
}

// ---------- Modbus TCP (Anker Solarbank 4 Pro) ----------
// Liest anz Register (Funktion fc) ab start. 1 = gelesen, 0 = Fehlerantwort (spricht Modbus), -1 = keine Antwort.
static int modbusFrage(WiFiClient &c, uint8_t unit, uint8_t fc, uint16_t start, uint16_t anz, uint16_t *ziel, int timeoutMs) {
  static uint16_t nr = 0; nr++;
  const uint8_t q[12] = { (uint8_t)(nr >> 8), (uint8_t)nr, 0, 0, 0, 6, unit, fc,
                          (uint8_t)(start >> 8), (uint8_t)start, (uint8_t)(anz >> 8), (uint8_t)anz };
  while (c.available()) c.read();
  if (c.write(q, 12) != 12) return -1;
  uint8_t k[9]; int n = 0; uint32_t t0 = millis();
  auto lies = [&](uint8_t *z, int m) {
    int g = 0;
    while (g < m && millis() - t0 < (uint32_t)timeoutMs) {
      if (!c.connected() && !c.available()) return false;
      int v = c.available(); if (v <= 0) { delay(2); continue; }
      int r = c.read(z + g, m - g); if (r > 0) g += r;
    }
    return g == m;
  };
  if (!lies(k, 8)) return -1;                                       // Kopf + Funktionscode
  if (k[2] || k[3]) return -1;                                      // kein Modbus
  if (k[7] & 0x80) { lies(k + 8, 1); return 0; }                    // Fehlerantwort
  if (k[7] != fc || !lies(k + 8, 1) || k[8] != anz * 2) return -1;
  static uint8_t d[250]; if (!lies(d, anz * 2)) return -1;
  for (int i = 0; i < anz; i++) ziel[i] = (uint16_t)(d[2 * i] << 8 | d[2 * i + 1]);
  n = anz; return n ? 1 : -1;
}
// Fremd-PV der Solarbank nicht zählen: ein Anker Smart Plug ist als Solarquelle gewählt oder eine andere Solarquelle
// und Solar der Solarbank steht auf „aus“. Ohne eigene Solarquelle zählt sie immer, sonst fehlte sie beim Haus.
static bool ankerOhneFremd(const char *ip) {
  bool weg = false; sperren();
  for (int i = 0; i < ein.shAnz; i++) if (strstr(ein.sh[i].name, PLUG_NAME)) weg = true;
  for (int i = 0; ein.shAnz && ein.ip[0] && i <= ein.mehrAnz && i < SP_MAX; i++) if (!strcmp(i ? ein.mehr[i - 1].ip : ein.ip, ip) && (ein.ges(i) & SOLAR_AUS)) weg = true;
  freigeben(); return weg;
}
static bool modbusOffen = false;                                  // hat die letzte Frage eine Verbindung an Port 502 bekommen?
// Bericht einer Anker Solarbank. Die Geräteadresse wird beim ersten Mal gesucht (1, sonst 2 oder 247) und gemerkt.
static bool holeAnker(const char *ip, Werte &w, int timeoutMs) {
  static char fuer[SP_MAX + 2][16]; static uint8_t einheit[SP_MAX + 2]; static char namen[SP_MAX + 2][32]; static uint8_t versuche[SP_MAX + 2]; static int frei = 0;
  int platz = -1; for (int i = 0; i < SP_MAX + 2; i++) if (!strcmp(fuer[i], ip)) platz = i;
  WiFiClient c;                                                     // Wartezeiten regelt modbusFrage selbst
  IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  modbusOffen = true;
  uint16_t ra[ANKER_A_ANZ], rb[ANKER_B_ANZ]; bool ok = false; uint8_t u = platz >= 0 ? einheit[platz] : 1;
  static const uint8_t VERSUCH[] = { 1, 2, 247 };
  for (int v = 0; v < (platz >= 0 ? 1 : 3) && !ok; v++) {
    if (platz < 0) u = VERSUCH[v];
    int e = modbusFrage(c, u, 4, ANKER_A, ANKER_A_ANZ, ra, timeoutMs);
    if (e == 1) ok = true; else if (e < 0) break;                   // gar keine Antwort: andere Adressen helfen nicht
  }
  if (!ok) { c.stop(); return false; }
  bool mitB = modbusFrage(c, u, 4, ANKER_B, ANKER_B_ANZ, rb, timeoutMs) == 1;
  char modell[12] = "", name[32] = ""; if (platz >= 0) snprintf(name, sizeof name, "%s", namen[platz]);
  if (platz < 0) {                                                  // Modellname nur beim ersten Mal
    uint16_t rm[ANKER_MODELL_ANZ];
    if (modbusFrage(c, u, 4, ANKER_MODELL, ANKER_MODELL_ANZ, rm, timeoutMs) == 1)
      for (int i = 0, k = 0; i < ANKER_MODELL_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? rm[i] & 255 : rm[i] >> 8; if (z > 32 && z < 127) { modell[k++] = z; modell[k] = 0; } }
  }
  if (!name[0] && (platz < 0 || versuche[platz] < 20)) {            // schlägt es fehl, beim nächsten Bericht wieder (Prüfung 26.12.)
    if (platz >= 0) versuche[platz]++;
    uint16_t rs[ANKER_SN_ANZ];                                      // nur für das Modell, die Nummer selbst wird nirgends gemerkt
    if (modbusFrage(c, u, 4, ANKER_SN, ANKER_SN_ANZ, rs, timeoutMs) == 1) snprintf(name, sizeof name, "%s", ankerName(rs));
    if (platz >= 0) snprintf(namen[platz], sizeof namen[platz], "%s", name);
  }
  // Ladegrenzen höchstens einmal je Minute; antwortet das Gerät darauf gar nicht, erst nach zehn Minuten wieder
  static uint16_t kann[SP_MAX + 2], gr[SP_MAX + 2][ANKER_GRENZEN_ANZ]; static uint32_t grAb[SP_MAX + 2]; static bool grDa[SP_MAX + 2];
  if (platz >= 0 && (!grAb[platz] || (int32_t)(millis() - grAb[platz]) >= 0)) {
    uint16_t k = 0xFFFF, r[ANKER_GRENZEN_ANZ]; int e1 = modbusFrage(c, u, 4, ANKER_KANN, 1, &k, timeoutMs), e2 = e1 < 0 ? -1 : modbusFrage(c, u, 3, ANKER_GRENZEN, ANKER_GRENZEN_ANZ, r, timeoutMs);
    if (e2 == 1) { grDa[platz] = true; kann[platz] = e1 == 1 ? k : 0xFFFF; memcpy(gr[platz], r, sizeof r); }
    grAb[platz] = millis() + (e2 == 1 ? 60000UL : 600000UL); if (!grAb[platz]) grAb[platz] = 1;
  }
  c.stop();
  if (!ankerWerte(ra, mitB ? rb : nullptr, modell, w, name, ankerOhneFremd(ip))) return false;
  if (platz >= 0 && grDa[platz]) ankerGrenzen(kann[platz], gr[platz], w);
  if (platz < 0) {
    platz = frei; frei = (frei + 1) % (SP_MAX + 2);
    snprintf(fuer[platz], 16, "%s", ip); einheit[platz] = u; versuche[platz] = 0; grAb[platz] = 0; grDa[platz] = false; snprintf(namen[platz], sizeof namen[platz], "%s", name);
    Serial.printf("Anker: Solarbank antwortet (Adresse %d%s%s)\n", u, modell[0] ? ", " : "", modell);
  }
  return true;
}

// Bericht eines Solakon ONE oder baugleichen FoxESS, alles auf einer Verbindung. Der Name wird beim ersten Mal gelesen und gemerkt.
static bool holeFox(const char *ip, Werte &w, int timeoutMs) {
  struct Platz { char ip[16]; const char *name; FoxRoh x; uint32_t ab; }; static Platz pl[SP_MAX]; static int frei = 0;
  Platz *p = nullptr; for (auto &q : pl) if (q.name && !strcmp(q.ip, ip)) p = &q;
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  if (!p) {
    uint16_t m[FOX_MODELL_ANZ]; const char *n = modbusFrage(c, 1, 3, FOX_MODELL, FOX_MODELL_ANZ, m, timeoutMs) == 1 ? foxName(m) : nullptr;
    if (!n) { c.stop(); return false; }
    p = &pl[frei]; frei = (frei + 1) % SP_MAX; snprintf(p->ip, sizeof p->ip, "%s", ip); p->name = n; p->ab = 0; p->x.lda = 0;
    Serial.printf("Modbus: %s antwortet\n", n);
  }
  int e = 0; p->x.da = 0;                                           // e < 0: gar keine Antwort mehr, dann nicht weiter fragen
  for (int i = 0; i < FX_BLOECKE && e >= 0; i++) if ((e = modbusFrage(c, 1, 3, FOX_BLOCK[i][0], FOX_BLOCK[i][1], p->x.r[i], timeoutMs)) == 1) p->x.da |= 1 << i;
  if (e >= 0 && (!p->ab || (int32_t)(millis() - p->ab) >= 0)) {
    for (int i = 0; i < FL_BLOECKE && e >= 0; i++) if ((e = modbusFrage(c, 1, 3, FOX_LANGSAM[i][0], FOX_LANGSAM[i][1], p->x.l[i], timeoutMs)) == 1) p->x.lda |= 1 << i;
    p->ab = (millis() + (e >= 0 ? 60000UL : 600000UL)) | 1;
  }
  c.stop();
  return foxWerte(p->x, p->name, w);
}
// Marstek Venus A, D, E 3.0: nur die bekannten Register, mit kleiner Pause dazwischen (Regeln in daten.h)
static bool holeVenus(const char *ip, Werte &w, int timeoutMs) {
  struct Platz { char ip[16]; const char *name; VenusRoh x; uint32_t ab; }; static Platz pl[SP_MAX]; static int frei = 0;
  Platz *p = nullptr; for (auto &q : pl) if (q.name && !strcmp(q.ip, ip)) p = &q;
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  modbusOffen = true;
  if (!p) {
    uint16_t m[MK_MODELL_ANZ]; char t[MK_MODELL_ANZ * 2 + 1] = "";
    if (modbusFrage(c, 1, 3, MK_MODELL, MK_MODELL_ANZ, m, timeoutMs) == 1) for (int i = 0, k = 0; i < MK_MODELL_ANZ; i++) for (int h = 0; h < 2; h++) { char z = h ? m[i] & 255 : m[i] >> 8; if (z > 32 && z < 127) { t[k++] = z; t[k] = 0; } }
    const char *n = venusName(t); if (!n) { c.stop(); return false; }
    p = &pl[frei]; frei = (frei + 1) % SP_MAX; snprintf(p->ip, sizeof p->ip, "%s", ip); p->name = n; p->ab = 0; p->x.lda = 0;
    Serial.printf("Modbus: %s antwortet\n", n); delay(60);
  }
  int e = 0; p->x.da = 0;                                           // e < 0: gar keine Antwort mehr, dann nicht weiter fragen
  for (int i = 0; i < (venusMitPv(p->name) ? MK_BLOECKE : MK_PV) && e >= 0; i++) {
    const uint16_t reg = i == MK_SOC && !venusMitPv(p->name) ? MK_SOC_E3 : MK_BLOCK[i][0];
    if ((e = modbusFrage(c, 1, 3, reg, MK_BLOCK[i][1], p->x.r[i], timeoutMs)) == 1) p->x.da |= 1 << i;
    delay(60);
  }
  if (e >= 0 && (!p->ab || (int32_t)(millis() - p->ab) >= 0)) {
    for (int i = 0; i < ML_BLOECKE && e >= 0; i++) { if ((e = modbusFrage(c, 1, 3, MK_LANGSAM[i][0], 1, &p->x.l[i], timeoutMs)) == 1) p->x.lda |= 1 << i; delay(60); }
    p->ab = (millis() + 60000UL) | 1;
  }
  c.stop();
  return venusWerte(p->x, p->name, w);
}
// ---------- EcoFlow, AECC, Indevolt, SunEnergyXT (fremd.h) ----------
static bool holeEco(const char *ip, Werte &w, int timeoutMs) {
  struct Platz { char ip[16]; const char *name; EcoRoh x; uint32_t ab; }; static Platz pl[SP_MAX]; static int frei = 0;
  Platz *p = nullptr; for (auto &q : pl) if (q.name && !strcmp(q.ip, ip)) p = &q;
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  modbusOffen = true;
  if (!p) {                                                         // die Seriennummer nur für das Modell, gemerkt wird sie nicht
    uint16_t m[EF_TEXT_ANZ]; char nr[2 * EF_TEXT_ANZ + 1] = "", marke[2 * EF_TEXT_ANZ + 1] = "";
    const int e = modbusFrage(c, 1, 3, EF_NR, EF_TEXT_ANZ, m, timeoutMs); if (e == 1) regText(m, EF_TEXT_ANZ, nr);
    if (e >= 0 && modbusFrage(c, 1, 3, EF_MARKE, EF_TEXT_ANZ, m, timeoutMs) == 1) regText(m, EF_TEXT_ANZ, marke);
    const char *n = ecoName(nr, marke); if (!n) { c.stop(); return false; }
    p = &pl[frei]; frei = (frei + 1) % SP_MAX; snprintf(p->ip, sizeof p->ip, "%s", ip); p->name = n; p->ab = 0; p->x.lda = 0;
    Serial.printf("Modbus: %s antwortet\n", n);
  }
  int e = 0; p->x.da = 0;
  for (int i = 0; i < EF_BLOECKE && e >= 0; i++) if ((e = modbusFrage(c, 1, 3, EF_BLOCK[i][0], EF_BLOCK[i][1], p->x.r[i], timeoutMs)) == 1) p->x.da |= 1 << i;
  if (e >= 0 && (!p->ab || (int32_t)(millis() - p->ab) >= 0)) {     // ändert sich selten
    for (int i = 0; i < EL_BLOECKE && e >= 0; i++) if ((e = modbusFrage(c, 1, 3, EF_LANGSAM[i][0], EF_LANGSAM[i][1], p->x.l[i], timeoutMs)) == 1) p->x.lda |= 1 << i;
    p->ab = (millis() + 60000UL) | 1;
  }
  c.stop();
  return ecoWerte(p->x, p->name, w);
}
// AECC nimmt nur eine Verbindung an, darum bleibt sie offen. Nach einem Fehler erst warten, bei jedem weiteren länger
static WiFiClient aeccCl;
static bool holeAecc(const char *ip, Werte &w, int timeoutMs) {
  WiFiClient &c = aeccCl; static char fuer[16] = ""; static int nr = 0, leer = 0, fehler = 0; static uint32_t warte = 0;
  if (strcmp(fuer, ip)) { c.stop(); snprintf(fuer, sizeof fuer, "%s", ip); leer = fehler = 0; warte = 0; }
  auto weg = [&]() { c.stop(); leer = 0; if (fehler < 5) fehler++; warte = (millis() + (1000UL << fehler)) | 1; return false; };
  if (!c.connected()) {
    if (warte && (int32_t)(millis() - warte) < 0) return false;
    c.stop(); IPAddress a; if (!a.fromString(ip) || !c.connect(a, AECC_PORT, timeoutMs)) return weg();
  }
  while (c.available()) c.read();                                   // verspätete Antwort auf die letzte Frage
  char f[96]; const int n = snprintf(f, sizeof f, AECC_FRAGE, ++nr); if (c.write((const uint8_t *)f, n) != (size_t)n) return weg();
  String b; b.reserve(2048); int tief = 0; bool text = false, flucht = false;
  for (const uint32_t t0 = millis(); millis() - t0 < (uint32_t)timeoutMs + 1500;) {
    if (c.available() <= 0) { if (!c.connected()) break; delay(5); continue; }
    const char z = c.read(); if (b.length() >= 8192 || (!b.length() && z != '{')) { if (!b.length() && (z == '\n' || z == '\r' || z == ' ')) continue; return weg(); }   // kein JSON: ein anderer Dienst
    b += z;
    if (text) { if (flucht) flucht = false; else if (z == '\\') flucht = true; else if (z == '"') text = false; continue; }
    if (z == '"') text = true; else if (z == '{') tief++; else if (z == '}' && !--tief) {
      if (fremdZahl(b.c_str(), "SerialNumber") == nr && aeccWerte(b.c_str(), w)) { leer = fehler = 0; warte = 0; return true; }
      b = "";                                                       // gehört zu einer älteren Frage oder ist unvollständig
    }
  }
  return !c.connected() || ++leer >= 3 ? weg() : false;             // einmal keine Antwort ist noch kein Grund, neu zu verbinden
}
static int holeHttp(const char *ip, const char *pfad, int timeoutMs, String &b, bool post) {
  HTTPClient http; char url[240]; snprintf(url, sizeof url, "http://%s%s", ip, pfad);
  http.setConnectTimeout(timeoutMs); http.setTimeout(timeoutMs); if (!http.begin(url)) return 0;
  int code = post ? http.POST((uint8_t *)"", 0) : http.GET(); if (code == 200 && !holeText(http, b)) code = 0;
  http.end(); return code;
}
static bool holeInd(const char *ip, Werte &w, int timeoutMs) {
  static char fuer[SP_MAX][16], name[SP_MAX][32]; static int frei = 0; int p = -1; for (int i = 0; i < SP_MAX; i++) if (!strcmp(fuer[i], ip)) p = i;
  String b;
  if (p < 0) {
    char n[32]; if (holeHttp(ip, IND_WER, timeoutMs, b, false) != 200 || !indName(b.c_str(), n, sizeof n)) return false;
    p = frei; frei = (frei + 1) % SP_MAX; snprintf(fuer[p], 16, "%s", ip); snprintf(name[p], 32, "%s", n); b = ""; delay(1000);   // höchstens eine Frage je Sekunde
  }
  return holeHttp(ip, IND_PFAD, timeoutMs, b, true) == 200 && indWerte(b.c_str(), name[p], w);
}
static bool holeSun(const char *ip, Werte &w, int timeoutMs) { String b; return holeHttp(ip, SUN_PFAD, timeoutMs, b, false) == 200 && sunWerte(b.c_str(), w); }

// Speicher ohne Zendures Webserver: 0 Anker, 1 Solakon/FoxESS, 2 Marstek, 3 EcoFlow, 4 AECC, 5 Indevolt, 6 SunEnergyXT. Wer schon bekannt ist (eingetragen, gemerkt oder am Rundruf erkannt), bekommt
// nur noch die passende Frage; -1 = unbekannt
static char mbIp[SP_MAX + 4][16]; static int8_t mbArt[SP_MAX + 4]; static int mbFrei = 0;
static int modbusArt(const char *ip) {
  if (!ip[0]) return -1;
  for (int i = 0; i < SP_MAX + 4; i++) if (mbArt[i] >= 0 && !strcmp(mbIp[i], ip)) return mbArt[i];
  int art = -1; sperren();
  for (int i = 0; ein.ip[0] && i <= ein.mehrAnz && i < SP_MAX; i++) {
    const char *x = i ? ein.mehr[i - 1].ip : ein.ip, *pr = i ? ein.mehr[i - 1].produkt : ein.produkt;
    if (!strcmp(x, ip)) art = istMarstek(pr) ? 2 : istFox(pr) ? 1 : istAnker(pr) ? 0 : istEco(pr) ? 3 : istAecc(pr) ? 4 : istInd(pr) ? 5 : istSun(pr) ? 6 : -1;
  }
  freigeben(); return art;
}
static void modbusMerken(const char *ip, int art) {
  for (int i = 0; i < SP_MAX + 4; i++) if (!strcmp(mbIp[i], ip)) { mbArt[i] = art; return; }
  snprintf(mbIp[mbFrei], 16, "%s", ip); mbArt[mbFrei] = art; mbFrei = (mbFrei + 1) % (SP_MAX + 4);
}
static bool holeModbusSp(const char *ip, Werte &w, int timeoutMs) {
  typedef bool (*Leser)(const char *, Werte &, int); static const Leser L[] = { holeAnker, holeFox, holeVenus, holeEco, holeAecc, holeInd, holeSun }; static const uint8_t FOLGE[] = { 0, 2, 1, 3 };
  const int art = modbusArt(ip); if (art >= 0) return L[art](ip, w, timeoutMs);
  modbusOffen = false;
  for (int i = 0; i < 4; i++) {
    if (i) { if (!modbusOffen) return false; delay(500); }          // die alte Verbindung erst loslassen
    if (L[FOLGE[i]](ip, w, timeoutMs)) { modbusMerken(ip, FOLGE[i]); return true; }
  }
  return false;
}
static bool holePort8080(const char *ip, Werte &w, int timeoutMs) {  // AECC zuerst: Er hat nur eine Verbindung und soll keine fremde Frage bekommen
  if (holeAecc(ip, w, timeoutMs)) { modbusMerken(ip, 4); return true; }
  aeccCl.stop();
  if (holeInd(ip, w, timeoutMs)) { modbusMerken(ip, 5); return true; }
  return false;
}
// Marstek ruft sich jede Sekunde aus: zuhören statt fragen. Liefert die Adressen, die sich gemeldet haben
static int venusHorchen(char (*ips)[16], int max, uint32_t ms) {
  WiFiUDP u; int n = 0; if (!u.begin(MK_RUF)) return 0;
  for (uint32_t t0 = millis(); millis() - t0 < ms; delay(10)) {
    if (u.parsePacket() <= 0) continue;
    uint8_t p[96]; const int k = u.read(p, sizeof p); char ip[16]; snprintf(ip, sizeof ip, "%s", u.remoteIP().toString().c_str());
    if (k <= 0 || !venusRuf(p, k)) continue;
    bool da = false; for (int i = 0; i < n; i++) da |= !strcmp(ips[i], ip);
    if (!da && n < max) { snprintf(ips[n++], 16, "%s", ip); modbusMerken(ip, 2); }
  }
  u.stop(); return n;
}

// Ein Bericht vom Speicher. Gibt true zurück, wenn es einer war. Zendure über HTTP; antwortet dort niemand,
// vielleicht eine Anker Solarbank oder ein Solakon ONE über Modbus TCP. Bekannte solche Adressen gehen gleich zu Modbus.
// ---------- Home Assistant (hass.h): läuft ganz im Netz-Task, darum ohne Sperre ----------
static Hass hass; static WiFiServer hassSrv(6053); static WiFiClient hassCl;
static void hassLaden() {
  Preferences p; if (!p.begin("hass", true)) return;
  for (int i = 0; i < Hass::FELDER; i++) { const char k[3] = {'f', (char)('0' + i), 0}; if (p.isKey(k)) p.getString(k, hass.feld[i], sizeof hass.feld[i]); }
  p.end(); hass.lesen();
}
static void hassTakt(bool verbunden) {
  static bool an = false; static uint32_t sichern = 0;
  sperren(); const bool soll = verbunden && mdnsLaeuft && !strcmp(ein.ip, HA_IP); freigeben();
  if (soll != an) {
    an = soll;
    if (an) {
      uint8_t m[6]; WiFi.macAddress(m); char klein[13];
      snprintf(hass.mac, sizeof hass.mac, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]); snprintf(klein, sizeof klein, "%02x%02x%02x%02x%02x%02x", m[0], m[1], m[2], m[3], m[4], m[5]);
      snprintf(hass.name, sizeof hass.name, "pv-monitor-%s", klein + 6); snprintf(hass.fw, sizeof hass.fw, "%d", FW_BUILD);
      hass.sende = [](const uint8_t *b, size_t n) { hassCl.write(b, n); };
      hassLaden(); hassSrv.begin(); hassSrv.setNoDelay(true);
      MDNS.addService("esphomelib", "tcp", 6053);
      MDNS.addServiceTxt("esphomelib", "tcp", "mac", (const char *)klein); MDNS.addServiceTxt("esphomelib", "tcp", "friendly_name", "PV-Monitor");
      MDNS.addServiceTxt("esphomelib", "tcp", "version", "2026.12.0"); MDNS.addServiceTxt("esphomelib", "tcp", "platform", "ESP32"); MDNS.addServiceTxt("esphomelib", "tcp", "network", "wifi");
      Serial.println("Home Assistant: wartet auf Verbindung");
    } else { hassCl.stop(); hass.getrennt(); hassSrv.end(); mdns_service_remove("_esphomelib", "_tcp"); }
  }
  uint8_t stand = 0;
  if (an) {
    WiFiClient neu = hassSrv.available();
    if (neu) { hassCl.stop(); hassCl = neu; hassCl.setNoDelay(true); hass.neu(millis()); Serial.println("Home Assistant: verbunden"); }
    if (hass.verbunden) {
      uint8_t b[256];
      for (int i = 0; i < 40 && !hass.schluss; i++) { const int n = hassCl.available() > 0 ? hassCl.read(b, sizeof b) : 0; if (n <= 0) break; hass.empfangen(b, n, millis()); }
      if (hass.schluss || !hassCl.connected() || millis() - hass.zuletzt > 150000) { hassCl.stop(); hass.getrennt(); Serial.println("Home Assistant: getrennt"); }   // er meldet sich sonst alle 20 s
    }
    if (hass.geaendert) { hass.geaendert = false; sichern = millis() | 1; }
    if (sichern && millis() - sichern > 2000) {          // die App schreibt die vier Felder kurz nacheinander
      sichern = 0; Preferences p; p.begin("hass", false);
      for (int i = 0; i < Hass::FELDER; i++) { const char k[3] = {'f', (char)('0' + i), 0}; p.putString(k, hass.feld[i]); }
      p.end();
    }
    stand = hass.gewaehlt(Hass::AKKU) ? 2 : hass.verbunden ? 1 : 0;
  }
  sperren(); const bool anders = lage.haStand != stand; lage.haStand = stand; freigeben(); if (anders) datenNeu = true;
}
static bool holeBericht(const char *ip, Werte &w, int timeoutMs) {
  if (!strcmp(ip, HA_IP)) return hass.werte(w, millis());
  if (modbusArt(ip) >= 0) return holeModbusSp(ip, w, timeoutMs);
  String b; int code = holeAntwort(ip, ZENDURE_PFAD, timeoutMs, b);
  if (code == 200 && leseBericht(b.c_str(), w)) { acOhneSolar(w); return true; }
  // Als Zendure eingetragen und nur gerade stumm: nicht auch noch auf Modbus warten
  bool zendure = false;
  sperren();
  for (int i = 0; i <= ein.mehrAnz && i < SP_MAX; i++) {
    const char *x = i ? ein.mehr[i - 1].ip : ein.ip, *pr = i ? ein.mehr[i - 1].produkt : ein.produkt;
    if (!strcmp(x, ip) && pr[0] && !istModbusSp(pr)) zendure = true;
  }
  freigeben();
  if (zendure) return false;
  if (code > 0) { if (holeSun(ip, w, timeoutMs)) { modbusMerken(ip, 6); return true; } return false; }   // ein Webserver, aber kein Zendure
  static uint32_t gehorcht = 0;                                     // Art noch unbekannt (gerade geflasht): erst hören, ob es ein Marstek ist, fremde Fragen verträgt er schlecht
  if (!gehorcht || millis() - gehorcht > 60000) { char x[4][16]; venusHorchen(x, 4, 1500); gehorcht = millis() | 1; }
  return holeModbusSp(ip, w, timeoutMs) || holePort8080(ip, w, timeoutMs);
}
static const char *holeAnkerZaehler(const char *ip, float &tp, int timeoutMs, bool pruefen) {   // liefert den Namen; pruefen: erst das Modell nachsehen. nullptr = nichts
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return nullptr;
  uint16_t r[AZ_SN_ANZ]; const char *name = ZAEHLER_ART[Z_ANKER];
  if (pruefen) name = modbusFrage(c, 1, 4, AZ_SN, AZ_SN_ANZ, r, timeoutMs) == 1 ? ankerZaehlerName(r) : nullptr;
  if (name && (modbusFrage(c, 1, 4, AZ_WATT, 2, r, timeoutMs) != 1 || !ankerZaehlerWatt(r, tp))) name = nullptr;
  c.stop(); return name;
}
// Welcher Zähler spricht dort? ab = erste Art, die probiert wird.
static int zaehlerArt(const char *ip, int ab, float &tp, int timeoutMs) {
  for (int art = ab; art < Z_ARTEN; art++) {
    if (!ZAEHLER_PFAD[art]) continue;                      // Anker: kein Webserver, siehe holeAnkerZaehler()
    String b; int code = holeAntwort(ip, ZAEHLER_PFAD[art], timeoutMs, b);
    if (code <= 0) return Z_KEINE;                         // antwortet gar nicht – nicht weiter warten
    if (code == 200 && leseZaehler(art, b.c_str(), tp)) return art;
  }
  return Z_KEINE;
}
// Abfragetakt nach Benutzung (Eugen 29.12., Anregung von Surfer1264 im Forum): nach einer Berührung 10 min lang alle 3 s, sonst
// tagsüber alle 5 s, nachts abgedunkelt alle 20 s. Eine Berührung stellt sofort wieder auf schnell. Ein einzelner Aussetzer zählt noch
// nicht als Ausfall, die Fristen für „veraltet“ sind deshalb länger als zwei Abfragen; nachts gelten sie noch 15 s nach dem Aufwecken,
// sonst stünde kurz „Offline“ da. Der Verlauf rechnet Lücken bis 45 s mit (Buchung::buche in seiten.h).
static const uint32_t ABFRAGE_FLOTT_S = 3, ABFRAGE_TAG_S = 5, ABFRAGE_NACHT_S = 20, FLOTT_MS = 600000, TAG_FRIST = 3000, NACHT_FRIST = 34000;
static volatile bool flott = false;
// Nachts fragt das Display zwischendurch nur den Smart Meter (eigenes Gerät, belastet den Speicher nicht) und holt bei einem Sprung sofort
// alles (Idee von Henry im Forum, Eugen 29.12.: nur nachts). Der 20-s-Takt bleibt, denn bei Nulleinspeisung ändern sich Solar und Akku ohne Sprung.
static const uint32_t HORCH_S = 5; static const float SPRUNG_W = 30;
static volatile bool ruhig = false; static volatile uint32_t ruhigZuletzt = 0;
static uint32_t frist(uint32_t ms) { return ruhig || (ruhigZuletzt && millis() - ruhigZuletzt < 15000) ? ms + NACHT_FRIST : ms + TAG_FRIST; }

// Zähler abfragen. Die Art wird beim ersten Mal erkannt und gemerkt, nach
// mehreren Fehlschlägen neu bestimmt (z. B. Zähler getauscht).
static int zaehlerBekannt = Z_KEINE; static uint32_t zaehlerStumm = 0;   // Art des eingetragenen Zählers; schweigt seit (0 = antwortet)
static bool holeZaehler(const char *ip, float &tp, int timeoutMs) {
  static char fuer[16] = ""; static int art = Z_KEINE, fehler = 0;
  const bool neu = strcmp(fuer, ip);
  if (neu) { snprintf(fuer, sizeof fuer, "%s", ip); art = zaehlerBekannt = Z_KEINE; fehler = 0; zaehlerStumm = 0; }
  if (!zaehlerStumm) zaehlerStumm = millis() | 1;                 // unten gelöscht, wenn er antwortet
  if (art == Z_KEINE) {
    art = zaehlerArt(ip, Z_ZENDURE, tp, timeoutMs); fehler = 0;
    static uint32_t azWann = 0;                                   // ohne Webserver vielleicht ein Anker; ist nur der eigentliche Zähler aus, nicht jedes Mal darauf warten
    if (art == Z_KEINE && (neu || millis() - azWann > 30000)) { azWann = millis(); if (holeAnkerZaehler(ip, tp, timeoutMs, true)) art = Z_ANKER; }
    if (art != Z_KEINE) { zaehlerBekannt = art; zaehlerStumm = 0; Serial.printf("Smart Meter: %s\n", ZAEHLER_ART[art]); }
    return art != Z_KEINE;
  }
  String b;
  if (art == Z_ANKER ? holeAnkerZaehler(ip, tp, timeoutMs, false) != nullptr : holeAntwort(ip, ZAEHLER_PFAD[art], timeoutMs, b) == 200 && leseZaehler(art, b.c_str(), tp)) { fehler = 0; zaehlerStumm = 0; return true; }
  if (++fehler >= 10) art = Z_KEINE;
  return false;
}
// Schweigt der eingetragene Zähler, hat ihm vielleicht der Router eine neue Adresse gegeben (Youri, 29.12.). Ein Zendure meldet
// sich per mDNS, das geht ohne die lange Suche: nach 30 s, dann alle 10 min. Andere Zähler findet nur die Suche in den Einstellungen.
static void zaehlerNeueAdresse() {
  static uint32_t zuletzt = 0; static bool gesucht = false;
  if (!zaehlerStumm) { gesucht = false; return; }
  if (millis() - zaehlerStumm < 30000 || (gesucht && millis() - zuletzt < 600000UL) || !mdnsLaeuft) return;
  if (zaehlerBekannt != Z_KEINE && zaehlerBekannt != Z_ZENDURE) return;
  gesucht = true; zuletzt = millis();
  char alt[16]; sperren(); snprintf(alt, sizeof alt, "%s", ein.zaehler); freigeben();
  if (!alt[0]) return;
  char neu[16] = ""; int anz = 0;
  for (int i = 0, n = MDNS.queryService("zendure", "tcp"); i < n; i++) {
    char ip[16]; snprintf(ip, sizeof ip, "%s", MDNS.IP(i).toString().c_str());
    if (!strcmp(ip, neu)) continue;
    String b; float tp;
    if (holeAntwort(ip, ZENDURE_PFAD, 2000, b) != 200 || !leseZaehler(Z_ZENDURE, b.c_str(), tp)) continue;
    if (!strcmp(ip, alt)) return;                                 // er ist wieder da
    snprintf(neu, sizeof neu, "%s", ip); anz++;
  }
  if (anz != 1) return;
  bool ok = false;
  sperren(); if (!strcmp(ein.zaehler, alt)) { snprintf(ein.zaehler, sizeof ein.zaehler, "%s", neu); ok = true; } freigeben();
  if (ok) { einstSichern(); Serial.println("Smart Meter: neue Adresse uebernommen"); }
}
// Was antwortet unter dieser Adresse? 1 = Speicher, 2 = Zähler (art), 0 = nichts davon.
// code: Antwort auf den Zendure-Pfad; 404 heißt sicher „kein Zendure-Gerät“.
static int frage(const char *ip, Werte &w, int timeoutMs, int &art, int &code) {
  String b; float tp;
  art = Z_KEINE; if (modbusArt(ip) >= 2 && holeModbusSp(ip, w, 2500)) { code = 200; return 1; }   // Marstek und andere schon erkannte: nichts anderes fragen. Schweigt er, hat die Adresse vielleicht ein anderes Gerät
  code = holeAntwort(ip, ZENDURE_PFAD, timeoutMs, b);
  if (code == 200 && leseBericht(b.c_str(), w)) return 1;
  if (code <= 0 && holeModbusSp(ip, w, 2500)) { code = 200; return 1; }   // Port 80 zu, aber Modbus: Anker Solarbank oder Solakon ONE
  if (code == 200 && leseZaehler(Z_ZENDURE, b.c_str(), tp)) { art = Z_ZENDURE; return 2; }
  return 0;
}
// Eigener Name eines Shellys: der des Geräts (text = Antwort auf /shelly), sonst der des Kanals. Den Namen aus der Shelly-App
// gibt er lokal oft nicht heraus (berniewet, 30.12.); eigene Namen vergibt man in der App. bauart wie SH_PFAD; gleich shellyName() in DiscoveryPlugin.java
static void shellyName(const char *ip, const char *text, int bauart, char *ziel, int max) {
  static const char *const KANAL[] = { "/rpc/Switch.GetConfig?id=0", "/rpc/PM1.GetConfig?id=0", "/settings/relay/0", "/rpc/EM.GetConfig?id=0" };
  if (textFeld(text, "name", ziel, max) || bauart < 0 || bauart > SH_EM) return;
  String b; if (holeAntwort(ip, KANAL[bauart], 2000, b) == 200) textFeld(b.c_str(), "name", ziel, max);
}
// Modell und eigener Name eines gefundenen Zählers; was das Gerät nicht nennt, bleibt leer
static void zaehlerName(ZFund &z, const char *host, const char *produkt) {
  if (z.art == Z_ZENDURE) {
    char h[56]; snprintf(h, sizeof h, "Zendure-%s-", produkt);       // nennt der Bericht das Modell, gilt das
    zendureModell(produkt[0] ? h : host, z.modell, sizeof z.modell);
  } else if (z.art == Z_ECOTRACKER) {
    // Der IOmeter liefert dasselbe Format (/v1/json); nur er kennt /v1/status mit "iometer.status.v1"
    String b; bool io = holeAntwort(z.ip, "/v1/status", 2000, b) == 200 && strstr(b.c_str(), "iometer");
    snprintf(z.modell, sizeof z.modell, io ? "IOmeter" : "EcoTracker");
  } else if (z.art == Z_HOMEWIZARD || z.art == Z_TASMOTA || z.art == Z_FRONIUS) {
    snprintf(z.modell, sizeof z.modell, "%s", ZAEHLER_ART[z.art]);
  } else {
    String b; char code[24] = "";
    if (holeAntwort(z.ip, "/shelly", 2000, b) == 200) {
      if (!textFeld(b.c_str(), "model", code, sizeof code)) textFeld(b.c_str(), "type", code, sizeof code);   // 1. Generation: "type"
      shellyName(z.ip, b.c_str(), SH_EM, z.name, sizeof z.name);
    }
    shellyModell(code, z.modell, sizeof z.modell);
  }
}
static float zaehlerW = NAN; static uint32_t zaehlerZeit = 0;   // letzter Zählerwert
// nur nachts, nur mit eigenem Smart Meter, der zuletzt geantwortet hat; der Wert dient nur zum Vergleich mit dem der letzten Abfrage
static bool zaehlerSprung(uint32_t letzteAbfrage) {
  static uint32_t zuletzt = 0; char zip[16]; float tp;
  if (!ruhig || !zaehlerZeit || zaehlerStumm || isnan(zaehlerW) || millis() - letzteAbfrage < HORCH_S * 1000UL || millis() - zuletzt < HORCH_S * 1000UL) return false;
  sperren(); const bool geht = ein.ip[0] && ein.zaehler[0]; snprintf(zip, sizeof zip, "%s", ein.zaehler); freigeben();
  if (!geht) return false;
  zuletzt = millis();
  return holeZaehler(zip, tp, 1500) && fabsf(tp - zaehlerW) > SPRUNG_W;
}
static volatile bool zaehlerEigen = false;                        // Wert kommt vom Speicher selbst (Anker Solarbank)

// ---------- Shelly als zweite Solarquelle (nur lesen) ----------
static bool holePlug(const char *ip, float &w, int timeoutMs, bool pruefen) {   // Anker Smart Plug; pruefen: zuerst die Seriennummer (Suche)
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  uint16_t sn[PLUG_SN_ANZ], r[PLUG_ANZ];
  bool ok = (!pruefen || (modbusFrage(c, 1, 4, PLUG_SN, PLUG_SN_ANZ, sn, timeoutMs) == 1 && plugSn(sn))) && modbusFrage(c, 1, 4, PLUG_WERTE, PLUG_ANZ, r, timeoutMs) == 1 && plugWatt(r, w);
  c.stop(); return ok;
}
static bool holeSma(const char *ip, float &w, uint8_t &adr, int timeoutMs) {   // adr 0: noch unbekannt, dann auch die Geräteklasse prüfen
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  modbusOffen = true; uint16_t r[4]; uint8_t u = adr; bool ok = true;
  if (!u) {
    u = modbusFrage(c, 1, 3, SMA_ADR, 4, r, timeoutMs) == 1 && r[3] >= 3 && r[3] <= 123 ? r[3] : 3;
    ok = modbusFrage(c, u, 3, SMA_KLASSE, 2, r, timeoutMs) == 1 && r[0] == 0 && r[1] == 8001;
  }
  ok = ok && modbusFrage(c, u, 3, SMA_WATT, 2, r, timeoutMs) == 1 && smaWatt(r, w);
  if (ok) adr = u;
  c.stop(); return ok;
}
// Huawei über den SDongle: verträgt nur eine Verbindung und braucht danach einen Moment, darum alles auf einer. adr 0: noch unbekannt, dann Modell
// und Akku prüfen; sonst Geräteadresse + 1, denn am eigenen WLAN des Wechselrichters gilt die 0.
static bool holeHuawei(const char *ip, float &w, uint8_t &adr, int timeoutMs) {
  IPAddress a; if (!a.fromString(ip)) return false;
  for (int u = adr ? adr - 1 : 1; u >= 0; u--) {
    WiFiClient c; if (!c.connect(a, ANKER_PORT, 2000)) return false;
    delay(HUA_PAUSE);
    uint16_t r[HUA_NAME_ANZ];
    const bool passt = adr || (modbusFrage(c, u, 3, HUA_MODELL, HUA_NAME_ANZ, r, timeoutMs) == 1 && huaweiDa(r));
    const bool ok = passt && (adr || (modbusFrage(c, u, 3, HUA_AKKU, 1, r, timeoutMs) == 1 && r[0] == 0)) && modbusFrage(c, u, 3, HUA_WATT, 2, r, timeoutMs) == 1 && huaweiWatt(r, w);
    c.stop();
    if (ok) { adr = u + 1; return true; }
    if (adr || passt) return false;
    delay(400);
  }
  return false;
}
static bool holeFoxWr(const char *ip, float &w, uint8_t &adr, int timeoutMs) {   // FoxESS H3 Smart und H3-Pro; adr 0: noch unbekannt, dann Modell und Akku prüfen
  WiFiClient c; IPAddress a; if (!a.fromString(ip) || !c.connect(a, ANKER_PORT, timeoutMs)) return false;
  uint16_t r[FXW_NAME_ANZ]; bool ok = true;
  if (!adr) {
    const int e = modbusFrage(c, FXW_ADR, 3, FXW_MODELL, FXW_NAME_ANZ, r, timeoutMs); ok = e == 1 && foxWrDa(r);
    if (!ok && e >= 0 && !(e == 1 && huaweiDa(r))) {              // anderer Name, aber alle drei Werte an genau diesen Stellen: baugleich (Michael, 1.1.2027)
      ok = true; for (uint16_t reg : { FXW_WATT, FXW_MODUL, FXW_AKKUW }) ok = ok && modbusFrage(c, FXW_ADR, 3, reg, 2, r, timeoutMs) == 1;
    }
  }
  ok = ok && modbusFrage(c, FXW_ADR, 3, FXW_WATT, 2, r, timeoutMs) == 1 && foxWrWatt(r, w);
  if (ok && !adr) {                                               // ohne Akku schweigt er hier vielleicht, das ist kein Fehler; danach neu verbinden, sonst passt die Antwort nicht mehr
    uint16_t z = 0, s = 0; int zd = modbusFrage(c, FXW_ADR, 3, FXW_AKKU, 1, &z, timeoutMs), sd = -1;
    if (zd < 0) { c.stop(); delay(400); if (!c.connect(a, ANKER_PORT, timeoutMs)) return false; }
    if (zd != 1) sd = modbusFrage(c, FXW_ADR, 3, FXW_SOC, 1, &s, timeoutMs);
    ok = !foxWrAkku(zd == 1, z, sd == 1, s);
  }
  if (ok) adr = FXW_ADR;
  c.stop(); return ok;
}
static int modbusQuelle(const char *ip, float &w, uint8_t *adr, int timeoutMs) {   // SMA, Huawei oder Fox, adr = gemerkte Geräteadresse
  if (!adr) return -1;
  *adr = 0; modbusOffen = false; if (holeSma(ip, w, *adr, timeoutMs)) return SH_SMA;
  if (modbusOffen) delay(400);                                    // der Dongle muss die alte Verbindung erst loslassen
  *adr = 0; if (holeHuawei(ip, w, *adr, 2500)) return SH_HUA;
  *adr = 0; if (modbusOffen) { delay(400); if (holeFoxWr(ip, w, *adr, 2500)) return SH_FXW; }   // zuletzt, damit Huaweis Dongle keine fremde Frage bekommt
  *adr = 0; return -1;
}
static int shellyPfad(const char *ip, float &w, bool &speist, int timeoutMs, String *zst = nullptr, uint8_t *adr = nullptr) {   // welche Bauart? -1 = keine Messung; zst = Zählerstände (3EM)
  for (int i = 0; i < SH_PFADE; i++) {
    String b; int code = holeAntwort(ip, SH_PFAD[i], i >= SH_FRO ? 3000 : timeoutMs, b);
    if (code <= 0) {                                       // kein Webserver: vielleicht ein Smart Plug oder SMA
      speist = false; if (i) return -1;
      if (holePlug(ip, w, timeoutMs, true)) return SH_PLUG;
      return modbusQuelle(ip, w, adr, timeoutMs);
    }
    if (code == 200 && i == SH_EM) {                       // ohne Zählerstände wäre die Richtung geraten: später noch einmal
      String z; if (holeAntwort(ip, SH_EM_ZAEHLER, timeoutMs, z) != 200) return -1;
      b += z; if (zst) *zst = z;
    }
    if (code == 200 && leseShelly(b.c_str(), w, speist)) return i;
  }
  speist = false; return modbusQuelle(ip, w, adr, timeoutMs);   // SMA mit Weboberfläche
}
// Gewählten Shelly abfragen. Schweigt er, nur alle 15 s wieder fragen, damit der Speicher nicht warten muss.
static float shellyW[SH_MAX] = {NAN, NAN, NAN, NAN}; static uint32_t shellyZeit[SH_MAX] = {}; static bool shellyRuhig[SH_MAX] = {};   // ruhig = AhoyDTU, SMA, Huawei und Fox, seltener gefragt
static void holeShelly(int nr, const char *ip, const char *name) {
  static String zst[SH_MAX]; static uint8_t adr[SH_MAX] = {};
  static char fuer[SH_MAX][16] = {}; static int pfad[SH_MAX], fehler[SH_MAX] = {}; static uint32_t wann[SH_MAX] = {};
  if (strcmp(fuer[nr], ip)) { snprintf(fuer[nr], sizeof fuer[nr], "%s", ip); pfad[nr] = -1; fehler[nr] = 0; shellyZeit[nr] = 0; adr[nr] = 0; }
  if (pfad[nr] < 0 && !strcmp(name, HUA_NAME)) { pfad[nr] = SH_HUA; adr[nr] = 0; }   // steht schon fest: nicht erst alle anderen Arten probieren, der Dongle verträgt das schlecht
  if (pfad[nr] < 0 && !strcmp(name, FXW_NAME)) { pfad[nr] = SH_FXW; adr[nr] = 0; }
  if (fehler[nr] >= 2 && millis() - wann[nr] < 15000) return;
  if ((pfad[nr] == SH_AHOY || pfad[nr] >= SH_SMA) && !fehler[nr] && millis() - wann[nr] < (pfad[nr] == SH_SMA ? SMA_TAKT : pfad[nr] == SH_FXW ? FXW_TAKT : pfad[nr] == SH_HUA ? HUA_TAKT : AHOY_TAKT)) return;
  wann[nr] = millis();
  float w = 0; bool speist; String b; bool ok;
  if (pfad[nr] < 0) ok = (pfad[nr] = shellyPfad(ip, w, speist, 1500, &zst[nr], &adr[nr])) >= 0;
  else if (pfad[nr] == SH_PLUG) ok = holePlug(ip, w, 1500, false);
  else if (pfad[nr] == SH_SMA) ok = holeSma(ip, w, adr[nr], 2000);
  else if (pfad[nr] == SH_HUA) ok = holeHuawei(ip, w, adr[nr], 2500);
  else if (pfad[nr] == SH_FXW) ok = holeFoxWr(ip, w, adr[nr], 2500);
  else { ok = holeAntwort(ip, SH_PFAD[pfad[nr]], pfad[nr] >= SH_FRO ? 3000 : 1500, b) == 200; if (ok && pfad[nr] == SH_EM) b += zst[nr]; ok = ok && leseShelly(b.c_str(), w, speist); }
  shellyRuhig[nr] = pfad[nr] == SH_AHOY || pfad[nr] >= SH_SMA;
  if (ok) { shellyW[nr] = w; shellyZeit[nr] = millis(); fehler[nr] = 0; }
  else if (++fehler[nr] % 10 == 0) pfad[nr] = -1;
}

// Alle Adressen des eigenen /24-Netzes auf Port 80 abklopfen, je 8 zugleich.
// Gibt die letzte Stelle jeder Adresse zurück, die eine Verbindung annimmt.
// lebt: merkt sich je Adresse, ob dort überhaupt ein Gerät ist (nimmt an oder lehnt ab). nur: allein diese Adressen fragen.
static int klopfeNetz(uint8_t *offen, int max, uint16_t port = 80, uint8_t *lebt = nullptr, const uint8_t *nur = nullptr) {
  IPAddress ich = WiFi.localIP();
  const int ZUGLEICH = 8;                 // lwIP hat nur wenige Sockets frei
  int anz = 0;
  for (int i = 1; i < 255;) {
    int fd[ZUGLEICH], nr[ZUGLEICH], n = 0;
    for (int m = 0; m < ZUGLEICH && i < 255; i++) {
      if (i == ich[3] || (nur && !(nur[i >> 3] >> (i & 7) & 1))) continue;
      m++;
      int so = socket(AF_INET, SOCK_STREAM, 0);
      if (so < 0) continue;
      fcntl(so, F_SETFL, O_NONBLOCK);
      struct sockaddr_in a; memset(&a, 0, sizeof a);
      a.sin_family = AF_INET; a.sin_port = htons(port);
      a.sin_addr.s_addr = (uint32_t)IPAddress(ich[0], ich[1], ich[2], i);
      connect(so, (struct sockaddr *)&a, sizeof a);
      fd[n] = so; nr[n] = i; n++;
    }
    bool fertig[ZUGLEICH] = {};
    uint32_t t0 = millis();
    while (millis() - t0 < 500) {
      fd_set w; FD_ZERO(&w); int hoch = -1;
      for (int k = 0; k < n; k++) if (!fertig[k]) { FD_SET(fd[k], &w); if (fd[k] > hoch) hoch = fd[k]; }
      if (hoch < 0) break;
      struct timeval tv = {0, 50000};
      if (select(hoch + 1, nullptr, &w, nullptr, &tv) <= 0) continue;
      for (int k = 0; k < n; k++) if (!fertig[k] && FD_ISSET(fd[k], &w)) {
        int fehler = 0; socklen_t l = sizeof fehler;
        getsockopt(fd[k], SOL_SOCKET, SO_ERROR, &fehler, &l);
        fertig[k] = true;
        if (lebt && (!fehler || fehler == ECONNREFUSED)) lebt[nr[k] >> 3] |= 1 << (nr[k] & 7);
        if (!fehler && anz < max) offen[anz++] = (uint8_t)nr[k];
      }
    }
    for (int k = 0; k < n; k++) close(fd[k]);
  }
  return anz;
}

// Wie die App: erst mDNS, dann immer das ganze Netz absuchen. Manche Geräte
// melden sich per mDNS nicht oder nicht rechtzeitig - beim ersten echten Test
// am 24.11. fand mDNS allein den Speicher nicht.
static void sucheSpeicher() {
  for (auto &x : mbArt) if (x >= 2) x = -1;                        // Adressen können gewechselt haben; wer noch da ist, ruft sich gleich wieder
  mdnsStart();
  Fund tmp[6]; int anz = 0, antworten = 0;
  static Werte probe;
  // Bis zu dreimal fragen, mit Geduld: Kleine Webserver wie der im SolarFlow
  // brauchen nach einer kurz geöffneten und gleich wieder geschlossenen
  // Verbindung (dem Anklopfen) einen Moment, bevor sie wieder antworten.
  ZFund zf[4]; int zanz = 0;                       // gefundene Smart Meter
  static ShFund sf[12]; int sanz = 0;              // Shellys mit Messung, an denen Solar hängen könnte
  static ZFund zu[SPERR_MAX]; int zuAnz = 0;       // Shellys mit Passwort
  sperren(); lage.zfundAnz = lage.shfundAnz = lage.sperrAnz = 0; freigeben();
  auto aufnehmen = [&](const char *host, const char *ip) {
    for (int k = 0; k < anz; k++) if (!strcmp(tmp[k].ip, ip)) return;
    for (int k = 0; k < zanz; k++) if (!strcmp(zf[k].ip, ip)) return;
    for (int k = 0; k < sanz; k++) if (!strcmp(sf[k].ip, ip)) return;
    for (int k = 0; k < zuAnz; k++) if (!strcmp(zu[k].ip, ip)) return;
    if (anz >= 6) return;
    int was = 0, art = Z_KEINE, code = 0;
    for (int v = 0; v < 3 && !was && code != 404; v++) { if (v) delay(600); was = frage(ip, probe, 3500, art, code); }
    // Kein Zendure-Gerät, aber ein Webserver: vielleicht Shelly oder EcoTracker
    if (!was && code > 0) { float tp; art = zaehlerArt(ip, Z_ZENDURE + 1, tp, 2000); if (art != Z_KEINE) was = 2; }
    if (!was && code > 0 && holeSun(ip, probe, 2000)) { was = 1; modbusMerken(ip, 6); }
    const char *azName = nullptr;
    if (!was && code <= 0) { float tp; if ((azName = holeAnkerZaehler(ip, tp, 2000, true))) { art = Z_ANKER; was = 2; } }   // kein Webserver: vielleicht Ankers Smart Meter
    if (was == 2) {
      if (zanz < 4) {
        ZFund &z = zf[zanz]; z.art = art; snprintf(z.ip, sizeof z.ip, "%s", ip);
        if (azName) snprintf(z.modell, sizeof z.modell, "%s", azName); else zaehlerName(z, host, art == Z_ZENDURE ? probe.produkt : "");
        zanz++;
        sperren(); for (int i = 0; i < zanz; i++) lage.zfunde[i] = zf[i]; lage.zfundAnz = zanz; freigeben(); listeNeu = true;
        // Ein 3EM kann auch vor einem Wechselrichter sitzen: zusätzlich als mögliche Solarquelle merken
        ShFund f;
        if (art == Z_SHELLY && sanz < 12 && shellyPfad(ip, f.w, f.speist, 2000) == SH_EM) {
          snprintf(f.ip, sizeof f.ip, "%s", ip); snprintf(f.name, sizeof f.name, "%s", z.name); snprintf(f.modell, sizeof f.modell, "%s", z.modell); sf[sanz++] = f;
        }
      }
      Serial.printf("Suche: Smart Meter gefunden (%s)\n", ZAEHLER_ART[art]); return;
    }
    if (!was && code > 0 && sanz < 12) {           // ein anderer Webserver: vielleicht ein messender Shelly
      ShFund f; String b; char kennung[24] = ""; int bauart = -1;
      const bool istSh = holeAntwort(ip, "/shelly", 2000, b) == 200 && strstr(b.c_str(), "\"mac\"");
      if (istSh && shellyGesperrt(b.c_str())) {      // nennt nur Modell und Namen, keine Messwerte
        if (zuAnz < SPERR_MAX) {
          ZFund &z = zu[zuAnz] = ZFund(); snprintf(z.ip, sizeof z.ip, "%s", ip);
          if (!textFeld(b.c_str(), "model", kennung, sizeof kennung)) textFeld(b.c_str(), "type", kennung, sizeof kennung);
          textFeld(b.c_str(), "name", z.name, sizeof z.name); shellyModell(kennung, z.modell, sizeof z.modell);
          sperren(); lage.sperr[zuAnz] = z; lage.sperrAnz = ++zuAnz; freigeben();
        }
        Serial.println("Suche: Shelly mit Passwort");
      } else if (istSh && (bauart = shellyPfad(ip, f.w, f.speist, 2000)) >= 0) {
        if (!textFeld(b.c_str(), "model", kennung, sizeof kennung)) textFeld(b.c_str(), "type", kennung, sizeof kennung);
        shellyName(ip, b.c_str(), bauart, f.name, sizeof f.name); shellyModell(kennung, f.modell, sizeof f.modell);
        snprintf(f.ip, sizeof f.ip, "%s", ip); sf[sanz++] = f;
        Serial.println("Suche: Shelly mit Messung gefunden");
      } else if (b = "", holeAntwort(ip, SH_PFAD[SH_DTU], 2000, b) == 200 && leseShelly(b.c_str(), f.w, f.speist)) {
        snprintf(f.modell, sizeof f.modell, "%s", DTU_NAME); snprintf(f.ip, sizeof f.ip, "%s", ip); sf[sanz++] = f;
        Serial.println("Suche: OpenDTU gefunden");
      } else if (b = "", holeAntwort(ip, SH_PFAD[SH_AHOY], 2000, b) == 200 && leseShelly(b.c_str(), f.w, f.speist)) {
        snprintf(f.modell, sizeof f.modell, "%s", AHOY_NAME); snprintf(f.ip, sizeof f.ip, "%s", ip); sf[sanz++] = f;
        Serial.println("Suche: AhoyDTU gefunden");
      } else if (b = "", holeAntwort(ip, SH_PFAD[SH_FRO], 3000, b) == 200 && leseShelly(b.c_str(), f.w, f.speist)) {   // mit Smart Meter steht er schon bei den Zählern
        snprintf(f.modell, sizeof f.modell, "%s", FRO_NAME); snprintf(f.ip, sizeof f.ip, "%s", ip); sf[sanz++] = f;
        Serial.println("Suche: Fronius gefunden");
      }
    }
    if (!was && code <= 0 && sanz < 12) {          // kein Webserver, aber vielleicht ein Anker Smart Plug
      ShFund f; if (holePlug(ip, f.w, 2000, true)) { snprintf(f.ip, sizeof f.ip, "%s", ip); snprintf(f.modell, sizeof f.modell, "%s", PLUG_NAME); sf[sanz++] = f; Serial.println("Suche: Anker Smart Plug gefunden"); }
    }
    bool neu = sanz < 12; for (int k = 0; k < sanz; k++) neu = neu && strcmp(sf[k].ip, ip); for (int k = 0; k < zuAnz; k++) neu = neu && strcmp(zu[k].ip, ip);
    if (!was && neu) {                             // SMA hat je nach Modell eine Weboberfläche oder nicht
      ShFund f; uint8_t adr = 0; const int q = modbusQuelle(ip, f.w, &adr, code > 0 ? 800 : 2000);
      if (q >= 0) { const char *nm = q == SH_SMA ? SMA_NAME : q == SH_HUA ? HUA_NAME : FXW_NAME; snprintf(f.ip, sizeof f.ip, "%s", ip); snprintf(f.modell, sizeof f.modell, "%s", nm); sf[sanz++] = f; Serial.printf("Suche: %s gefunden\n", nm); return; }
    }
    if (was != 1) return;
    antworten++;
    Fund &f = tmp[anz++];
    snprintf(f.host, sizeof f.host, "%s", host);
    snprintf(f.ip, sizeof f.ip, "%s", ip);
    snprintf(f.produkt, sizeof f.produkt, "%s", probe.produkt);
    // gleich zeigen, nicht erst am Ende der Suche (Eugen 6.12.)
    sperren(); memcpy(lage.funde, tmp, sizeof(Fund) * anz); lage.fundAnz = anz; freigeben();
    listeNeu = true;
  };
  // Der Speicher, der gerade Daten liefert, gehört immer dazu
  char akt[SP_MAX][16] = {}; sperren(); snprintf(akt[0], 16, "%s", ein.ip); for (int i = 0; i < ein.mehrAnz; i++) snprintf(akt[i + 1], 16, "%s", ein.mehr[i].ip); freigeben();
  const bool haAn = !strcmp(akt[0], HA_IP);
  for (auto &a : akt) if (a[0] && strcmp(a, HA_IP)) aufnehmen("", a);
  // Der eingetragene Smart Meter auch: ihn direkt fragen, statt sich aufs Anklopfen zu verlassen (beim Vater verpasst, 20.12.)
  { char z[16]; sperren(); snprintf(z, sizeof z, "%s", ein.zaehler); freigeben(); if (z[0]) aufnehmen("", z); }
  for (int i = 0; i < SH_MAX; i++) { char z[16] = ""; sperren(); if (i < ein.shAnz) snprintf(z, sizeof z, "%s", ein.sh[i].ip); freigeben(); if (z[0]) aufnehmen("", z); }
  int n = mdnsLaeuft ? MDNS.queryService("zendure", "tcp") : 0;
  for (int i = 0; i < n; i++) aufnehmen(MDNS.hostname(i).c_str(), MDNS.IP(i).toString().c_str());
  Serial.printf("Suche: mDNS %d Treffer\n", n);
  // Zweiter Durchgang, wenn Speicher oder Smart Meter fehlt: bei schwachem WLAN geht eine Anfrage leicht verloren.
  // Beim Vater antwortete so nur ein einziges Gerät, nicht einmal der Router (20.12.). Die App sucht ebenso zweimal.
  uint8_t offen[40], lebt[32] = {}; int k = 0;
  for (int lauf = 0; lauf < 2 && (lauf == 0 || !anz || !zanz); lauf++) {
    uint8_t jetzt[40]; int kj = klopfeNetz(jetzt, 40, 80, lebt), neu = 0;
    for (int i = 0; i < kj; i++) {
      bool da = false; for (int m = 0; m < k; m++) if (offen[m] == jetzt[i]) da = true;
      if (!da && k < 40) { offen[k++] = jetzt[i]; neu++; }
    }
    Serial.printf("Suche: Durchgang %d, %d Geraete mit Port 80, %d neu\n", lauf + 1, kj, neu);
    delay(1500);                                 // den Geräten Zeit geben, sich zu fangen
    IPAddress ich = WiFi.localIP();
    for (int i = lauf ? 0 : k - neu; i < k; i++) {   // im zweiten Durchgang alle noch einmal fragen; Bekannte überspringt aufnehmen()
      char ip[16]; snprintf(ip, sizeof ip, "%d.%d.%d.%d", ich[0], ich[1], ich[2], offen[i]);
      aufnehmen("", ip);
    }
  }
  // Anker Solarbank: kein Webserver, nur Modbus TCP (Port 502). Seit 26.12. auch neben einem Zendure: dann werden nur Adressen
  // gefragt, an denen eben ein Gerät war, das kostet kaum Zeit. Ohne jeden Speicher wird das ganze Netz abgesucht.
  {
    int na = mdnsLaeuft ? MDNS.queryService("anker_power", "udp") : 0;
    for (int i = 0; i < na; i++) aufnehmen(MDNS.hostname(i).c_str(), MDNS.IP(i).toString().c_str());
    char mk[4][16]; const int nm = venusHorchen(mk, 4, 2500);
    if (nm) Serial.printf("Suche: Marstek ruft sich aus (%d)\n", nm);
    for (int i = 0; i < nm; i++) aufnehmen("", mk[i]);
    uint8_t mb[24]; int km = klopfeNetz(mb, 24, ANKER_PORT, nullptr, anz ? lebt : nullptr);
    Serial.printf("Suche: Anker mDNS %d, Port 502 offen bei %d\n", na, km);
    IPAddress ich = WiFi.localIP();
    for (int i = 0; i < km; i++) { char ip[16]; snprintf(ip, sizeof ip, "%d.%d.%d.%d", ich[0], ich[1], ich[2], mb[i]); aufnehmen("", ip); }
    // Wer dabei unerkannt blieb, ist vielleicht ein Fox, den die Fragen für andere Hersteller beschäftigt haben: in Ruhe noch einmal (Michael, 1.1.2027)
    bool gewartet = false;
    for (int i = 0; i < km && sanz < 12; i++) {
      char ip[16]; snprintf(ip, sizeof ip, "%d.%d.%d.%d", ich[0], ich[1], ich[2], mb[i]);
      bool da = false; for (int k = 0; k < anz; k++) da |= !strcmp(tmp[k].ip, ip); for (int k = 0; k < zanz; k++) da |= !strcmp(zf[k].ip, ip);
      for (int k = 0; k < sanz; k++) da |= !strcmp(sf[k].ip, ip); for (int k = 0; k < zuAnz; k++) da |= !strcmp(zu[k].ip, ip);
      if (da) continue;
      if (!gewartet) { delay(8000); gewartet = true; }
      ShFund f; uint8_t adr = 0; if (holeFoxWr(ip, f.w, adr, 4000)) { snprintf(f.ip, sizeof f.ip, "%s", ip); snprintf(f.modell, sizeof f.modell, "%s", FXW_NAME); sf[sanz++] = f; Serial.println("Suche: Fox gefunden"); }
    }
  }
  // Sunpura, Lunergy und andere mit AECC-Technik, Indevolt: Port 8080, nur an Adressen, an denen eben ein Gerät war (Eugen 2.1.2027)
  {
    uint8_t p8[16]; const int n8 = klopfeNetz(p8, 16, AECC_PORT, nullptr, lebt); IPAddress ich = WiFi.localIP();
    if (n8) delay(1000);                                            // nach dem Anklopfen die einzige Verbindung wieder freigeben lassen
    for (int i = 0; i < n8; i++) {
      char ip[16]; snprintf(ip, sizeof ip, "%d.%d.%d.%d", ich[0], ich[1], ich[2], p8[i]);
      bool da = modbusArt(ip) >= 0; for (int k = 0; k < anz; k++) da |= !strcmp(tmp[k].ip, ip); for (int k = 0; k < zanz; k++) da |= !strcmp(zf[k].ip, ip); for (int k = 0; k < sanz; k++) da |= !strcmp(sf[k].ip, ip);
      if (!da && anz < 6 && holePort8080(ip, probe, 2500)) aufnehmen("", ip);
    }
  }
  // Kein Speicher direkt lesbar, aber ein Home Assistant im Netz: dann ihn anbieten, sonst nicht (Eugen 1.1.2027)
  if (anz < SP_MAX && (haAn || (!anz && mdnsLaeuft && MDNS.queryService("home-assistant", "tcp") > 0))) {
    tmp[anz] = Fund(); snprintf(tmp[anz].ip, sizeof tmp[anz].ip, HA_IP); snprintf(tmp[anz].produkt, sizeof tmp[anz].produkt, HA_PRODUKT); anz++;
  }
  // Smart Meter übernehmen, bevor die Suche als fertig gilt; ohne eindeutigen Fund bleibt der
  // bisherige Eintrag stehen, bei mehreren tippt der Nutzer den richtigen an
  // Ist eine Anker Solarbank der einzige Speicher, nennt sie den Wert ihres Zählers schon selbst: ihn dann nicht von selbst dazunehmen
  const bool selbst = anz == 1 && istAnker(tmp[0].produkt) && !ein.zaehler[0];
  sperren(); int zw = waehleZaehler(zf, zanz, ein.zaehler, zaehlerBekannt, [&](const char *ip) {
    if (selbst) for (int i = 0; i < zanz; i++) if (zf[i].art == Z_ANKER && !strcmp(zf[i].ip, ip)) return true;
    return ein.shNr(ip) >= 0; });
  if (zw >= 0) snprintf(ein.zaehler, sizeof ein.zaehler, "%s", zf[zw].ip);
  freigeben();
  if (zw >= 0) einstSichern();
  sperren();
  memcpy(lage.funde, tmp, sizeof(Fund) * anz); lage.fundAnz = anz; lage.sucheLaeuft = false;
  for (int i = 0; i < sanz; i++) lage.shfunde[i] = sf[i]; lage.shfundAnz = sanz;
  lage.sucheMdns = n; lage.suchePort = k; lage.sucheAntwort = antworten;
  freigeben();
  listeNeu = true;
  Serial.printf("Suche: %d Speicher gefunden\n", anz);
}

// =====================================================================
// Update über WLAN aus den GitHub-Freigaben
// =====================================================================
// Der Bau legt neben dem USB-Abbild (alles ab 0x0) die reine Programmdatei
// PV-Monitor_Update_Build-N.bin an die Freigabe fw-N. Nur die wird hier
// geladen und in den freien App-Bereich geschrieben; Vorlader, Partitionen
// und NVS bleiben unberührt - WLAN, Speicher und Verlauf überleben.
// Verbindung nur mit geprüftem Zertifikat (zertifikate.h), Quelle fest
// eingetragen.
static const char *UPD_LISTE = "https://api.github.com/repos/student100tech/balkonstrom/releases?per_page=20&page=%d";
static const char *UPD_QUELLE = "https://github.com/student100tech/balkonstrom/releases/download/fw-%d/PV-Monitor_Update_Build-%d.bin";

static void updStatus(int st, const char *fehler = nullptr) {
  sperren();
  lage.updStatus = st;
  if (fehler) snprintf(lage.updFehler, sizeof lage.updFehler, "%s", fehler);
  freigeben();
  listeNeu = true;
}
static void neuerungenLaden(int neuestes);
static volatile bool pruefLaeuft = false, pruefOk = false;
static void updatePruefen() {
  updStatus(1);
  WiFiClientSecure cl; cl.setCACert(GITHUB_WURZELN);
  HTTPClient http; http.setConnectTimeout(8000); http.setTimeout(12000);
  int neuestes = 0; bool ok = false;
  // Zwischen zwei Firmwares können viele App-Freigaben liegen: weiterblättern, bis eine Firmware auftaucht (21.12.)
  for (int seite = 1; seite <= 5 && !ok; seite++) {
    char url[128]; snprintf(url, sizeof url, UPD_LISTE, seite);
    if (!http.begin(cl, url)) break;
    http.setUserAgent("PV-Monitor");
    http.addHeader("Accept", "application/vnd.github+json");
    int code = http.GET();
    if (code != 200) { Serial.printf("Update: GitHub antwortet %d\n", code); http.end(); break; }
    String t = http.getString();
    http.end();
    // Statt das ganze JSON zu zerlegen: nach den Dateinamen suchen
    const char *m = "PV-Monitor_Update_Build-";
    int i = 0;
    while ((i = t.indexOf(m, i)) >= 0) {
      i += strlen(m);
      int n = atoi(t.c_str() + i);
      if (n > neuestes) neuestes = n;
    }
    // Leere oder abgeschnittene Antwort (kommt vor) ergab früher 0 = "kein Update" - die gelbe Pille sprang kurz
    // auf grün. Ohne Fund: Fehlschlag, der alte Stand bleibt.
    ok = neuestes > 0;
    if (!ok) {
      Serial.printf("Update: Seite %d ohne Firmware (%u Byte)\n", seite, (unsigned)t.length());
      if (t.indexOf("\"tag_name\"") < 0) break;            // keine Freigaben mehr
    }
  }
  sperren(); lage.updGeprueft = ok; if (ok) { lage.updBuild = neuestes; lage.updZeit = time(nullptr); if (neuestes <= FW_BUILD) lage.neuAnz = lage.neuMehr = 0; } freigeben();
  updStatus(ok ? 0 : 4, ok ? nullptr : "GitHub nicht erreichbar");
  if (ok) Serial.printf("Update: neuestes Build %d, installiert %d\n", neuestes, FW_BUILD);
  if (ok && neuestes > FW_BUILD) neuerungenLaden(neuestes);
}
// Neuerungen der Builds zwischen installiertem und neuestem laden (aenderungen.txt
// am neuesten Firmware-Release). Zeilen: Build|Deutsch|Русский|English|Français|Español
static const char *UPD_NEU = "https://github.com/student100tech/balkonstrom/releases/download/fw-%d/aenderungen.txt";
// Je Firmware nur einmal laden, vorher jede Stunde (Eugen 30.12.): Die Liste liegt danach als /nNUMMER.txt im Dateibereich und
// übersteht einen Neustart; nach dem Update räumt aufraeumen() sie weg.
static int neuDa = 0;                    // für diese Firmware steht die Liste schon in lage
static bool neuLesen(const char *pfad, String &t) {
  if (!fsOk) return false;
  xSemaphoreTake(dateiSperre, portMAX_DELAY);
  File f = LittleFS.open(pfad, "r"); size_t l = f ? f.size() : 0, da = 0;
  if (l > 0 && l <= 65536) { t.reserve(l + 1); uint8_t p[257]; for (size_t k; da < l && (k = f.read(p, 256)) > 0 && k <= 256; da += k) { p[k] = 0; t += (const char *)p; } }
  if (f) f.close();
  xSemaphoreGive(dateiSperre);
  return l > 0 && da == l && t.length() == l;
}
static void neuMerken(const char *pfad, const String &t) {
  if (!fsOk) return;
  xSemaphoreTake(dateiSperre, portMAX_DELAY);
  File f = LittleFS.open("/liste.tmp", "w");
  if (f) { const bool gut = f.write((const uint8_t *)t.c_str(), t.length()) == t.length(); f.close(); if (gut) LittleFS.rename("/liste.tmp", pfad); else LittleFS.remove("/liste.tmp"); }
  xSemaphoreGive(dateiSperre);
}
static void neuerungenLaden(int neuestes) {
  if (neuDa == neuestes) return;
  char pfad[24]; snprintf(pfad, sizeof pfad, "/n%d.txt", neuestes);
  String t;
  if (!neuLesen(pfad, t)) {
    t = "";
    char url[160]; snprintf(url, sizeof url, UPD_NEU, neuestes);
    WiFiClientSecure cl; cl.setCACert(GITHUB_WURZELN);
    HTTPClient http; http.setConnectTimeout(8000); http.setTimeout(12000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    bool ok = http.begin(cl, url) && http.GET() == 200 && holeText(http, t, 65536);   // wächst mit jeder Firmware (21.12.: über 16 KB kam nichts mehr)
    http.end();
    if (!ok) { Serial.println("Update: keine Neuerungsliste"); return; }
    neuMerken(pfad, t);
  }
  int anz = 0, mehr = 0, nr[Lage::NEU_MAX] = {}; static char tx[Lage::NEU_MAX][5][Lage::NEU_LEN];
  memset(tx, 0, sizeof tx);
  int pos = 0;
  while (pos < (int)t.length()) {
    int ende = t.indexOf('\n', pos); if (ende < 0) ende = t.length();
    String z = t.substring(pos, ende); pos = ende + 1;
    z.trim();
    if (!z.length() || z[0] == '#') continue;
    int b = z.toInt();
    if (b <= FW_BUILD || b > neuestes) continue;          // installierte Builds nicht zeigen
    if (anz >= Lage::NEU_MAX) { mehr++; continue; }
    int a = z.indexOf('|');
    for (int s = 0; s < 5 && a >= 0; s++) {
      int e = z.indexOf('|', a + 1); if (e < 0) e = z.length();
      snprintf(tx[anz][s], Lage::NEU_LEN, "%s", z.substring(a + 1, e).c_str());
      { // abgeschnitten? dann nicht mitten in einem UTF-8-Zeichen enden
        char *q = tx[anz][s]; int n = strlen(q);
        if (n == Lage::NEU_LEN - 1) { while (n > 0 && (q[n - 1] & 0xC0) == 0x80) n--; if (n > 0 && (q[n - 1] & 0x80)) n--; q[n] = 0; }
      }
      a = e < (int)z.length() ? e : -1;
    }
    if (!tx[anz][3][0]) memcpy(tx[anz][3], tx[anz][2], Lage::NEU_LEN);   // ältere Zeilen ohne Französisch: Englisch
    if (!tx[anz][4][0]) memcpy(tx[anz][4], tx[anz][2], Lage::NEU_LEN);   // ohne Spanisch: Englisch
    nr[anz++] = b;
  }
  sperren();
  lage.neuAnz = anz; lage.neuMehr = mehr;
  memcpy(lage.neuNr, nr, sizeof nr); memcpy(lage.neuText, tx, sizeof tx);
  freigeben(); listeNeu = true; neuDa = neuestes;
  Serial.printf("Update: %d Neuerungen (+%d)\n", anz, mehr);
}
static void updateLaden() {
  int n; sperren(); n = lage.updBuild; lage.updProzent = 0; freigeben();
  if (n <= FW_BUILD) return;
  updStatus(2);
  char url[200]; snprintf(url, sizeof url, UPD_QUELLE, n, n);
  WiFiClientSecure cl; cl.setCACert(GITHUB_WURZELN);
  HTTPClient http; http.setConnectTimeout(8000); http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);     // GitHub leitet auf seinen Dateispeicher um
  const char *fehler = nullptr;
  if (!http.begin(cl, url)) fehler = "Adresse ungueltig";
  else {
    http.setUserAgent("PV-Monitor");
    int code = http.GET(), len = http.getSize();
    if (code != 200 || len <= 0) { fehler = "Datei nicht gefunden"; Serial.printf("Update: HTTP %d\n", code); }
    else if (!Update.begin(len, U_FLASH)) fehler = "kein Platz fuer das Update";
    else {
      WiFiClient *st = http.getStreamPtr();
      static uint8_t puf[4096];
      int geschrieben = 0; uint32_t zuletzt = millis();
      while (geschrieben < len && millis() - zuletzt < 20000) {
        int v = st->available();
        if (v <= 0) { delay(5); continue; }
        int r = st->readBytes(puf, v < (int)sizeof puf ? v : sizeof puf);
        if (r <= 0) continue;
        if (Update.write(puf, r) != (size_t)r) { fehler = "Schreiben fehlgeschlagen"; break; }
        geschrieben += r; zuletzt = millis();
        int pz = (int)((int64_t)geschrieben * 100 / len);
        sperren(); if (pz != lage.updProzent) { lage.updProzent = pz; listeNeu = true; } freigeben();
      }
      if (!fehler && geschrieben < len) fehler = "Download abgebrochen";
      // end(true) prüft auch die Prüfsumme im Programmabbild selbst
      if (!fehler && !Update.end(true)) fehler = "Abbild ungueltig";
      if (fehler) Update.abort();
    }
    http.end();
  }
  if (fehler) { Serial.printf("Update: %s\n", fehler); updStatus(4, fehler); return; }
  Serial.printf("Update: Build %d geschrieben, Neustart\n", n);
  { Preferences p; p.begin("ota", false); p.putInt("neu", 1); p.putInt("versuch", 0); p.end(); }
  verlaufSichern();
  updStatus(3);
  delay(1500);
  ESP.restart();
}
// Läuft eine frisch geladene Fassung nicht stabil an, zurück zur alten.
// Der Vorlader des Arduino-Kerns kann das nicht selbst, also zählt die
// Firmware ihre eigenen Startversuche: Drei Abstürze vor der Bestätigung nach
// 60 s, und der vorige App-Bereich wird wieder Startbereich.
static void startPruefen() {
  Preferences p; p.begin("ota", false);
  if (p.getInt("neu", 0)) {
    int v = p.getInt("versuch", 0) + 1; p.putInt("versuch", v);
    if (v > 3) {
      p.putInt("neu", 0); p.putInt("versuch", 0); p.end();
      const esp_partition_t *alt = esp_ota_get_next_update_partition(nullptr);
      Serial.println("Update: neue Fassung startet nicht, zurueck zur alten");
      if (alt && esp_ota_set_boot_partition(alt) == ESP_OK) { delay(100); ESP.restart(); }
      return;
    }
  }
  p.end();
}
static void startBestaetigen() {
  Preferences p; p.begin("ota", false);
  if (p.getInt("neu", 0)) { p.putInt("neu", 0); p.putInt("versuch", 0); Serial.println("Update: neue Fassung laeuft stabil"); }
  p.end();
}

// Demomodus: dreimal auf Logo/PV-Monitor tippen. Zeigt die Beispielanlage aus demo.h, auch in den Einstellungen;
// ein einzelner Tipp aufs Logo schaltet zur nächsten Situation. Nicht gespeichert, nach einem Neustart ist er aus;
// die eigene Anlage und ihr Verlauf bleiben unberührt.
static volatile bool demoAn = false;
static Einst demoEin; static int demoSzene = 0; static bool demoGesucht = false;   // nur in loop() benutzt
static bool ip0() { bool b; sperren(); b = ein.ip[0] != 0 || ein.ohneSp(); freigeben(); return b; }   // eingerichtet
// ---------- Börsenpreis (Eugen 30.12.) ----------
// Nur eingeschaltet (Tipp auf den Netzkreis) geht der PV-Monitor dafür ins Internet: einmal am Tag alle Viertelstunden von heute, ab
// etwa 14 Uhr die von morgen. Zuerst Energy-Charts, antwortet das nicht, SMARD. Eigener Task, damit die Werte weiterlaufen.
static volatile bool preisAn = false, preisLaeuft = false, preisGleich = false;
static PreisTag preisTage[2]; static int preisLandNr = -1;            // unter der Sperre
static int64_t tagAnfang(int plus) { time_t j = time(nullptr); struct tm t; localtime_r(&j, &t); t.tm_mday += plus; t.tm_hour = t.tm_min = t.tm_sec = 0; t.tm_isdst = -1; return mktime(&t); }
static float preisUm(int64_t t) { float w = preisWert(preisTage[0], t); return isnan(w) ? preisWert(preisTage[1], t) : w; }   // nur unter der Sperre
static bool preisHolen(const char *url, String &t) {
  // Ohne Prüfung des Zertifikats: öffentliche Zahlen, es wird nichts Eigenes übertragen, und preisLesen() nimmt nur vollständige Tage
  WiFiClientSecure cl; cl.setInsecure(); cl.setHandshakeTimeout(10);
  HTTPClient http; http.setConnectTimeout(6000); http.setTimeout(8000);
  t = ""; t.reserve(24000);
  bool ok = false;
  if (http.begin(cl, url)) { http.setUserAgent("PV-Monitor"); int code = http.GET(); ok = code == 200 && holeText(http, t, 65536); if (!ok) Serial.printf("Preis: HTTP %d\n", code); }
  http.end();
  return ok;
}
static void preisTask(void *) {
  int land; sperren(); land = preisLandNr; freigeben();
  if (preisLand(land)) {                                                                  // Klammer: vTaskDelete kehrt nicht zurück, alles muss vorher freigegeben sein
    bool heuteDa; const int64_t h = tagAnfang(0), m = tagAnfang(1), u = tagAnfang(2);
    sperren(); heuteDa = !isnan(preisUm(h)); freigeben();
    const int64_t von = heuteDa ? m : h, bis = heuteDa ? u : m;
    static PreisTag neu[2]; neu[0] = neu[1] = PreisTag();
    char url[128]; String t; time_t v = von; struct tm d; localtime_r(&v, &d);
    char tag[12]; strftime(tag, sizeof tag, "%Y-%m-%d", &d);
    snprintf(url, sizeof url, "https://api.energy-charts.info/price?bzn=%s&start=%s&end=%s", PREIS_ZONE[land], tag, tag);
    bool ok = preisHolen(url, t) && preisLesen(t.c_str(), von, bis, neu[0]);
    if (!ok) {                                                       // je Datei eine Woche ab Montag 0 Uhr, morgen steht meist schon mit drin
      struct tm mo = d; mo.tm_mday -= (d.tm_wday + 6) % 7; mo.tm_hour = mo.tm_min = mo.tm_sec = 0; mo.tm_isdst = -1;
      snprintf(url, sizeof url, "https://www.smard.de/app/chart_data/%d/DE/%d_DE_quarterhour_%lu000.json", PREIS_SMARD[land], PREIS_SMARD[land], (unsigned long)mktime(&mo));
      if (preisHolen(url, t)) { ok = preisLesen(t.c_str(), von, bis, neu[0]); if (ok && !heuteDa) preisLesen(t.c_str(), m, u, neu[1]); }
    }
    sperren();
    if (ok && land == preisLandNr) {
      if (heuteDa) { if (isnan(preisWert(preisTage[0], h))) preisTage[0] = preisTage[1]; preisTage[1] = neu[0]; }
      else { preisTage[0] = neu[0]; preisTage[1] = neu[1]; }
    }
    freigeben();
    Serial.printf("Preis: %s\n", ok ? "geladen" : "nicht erreichbar");
    if (ok) datenNeu = true;
  }
  preisLaeuft = false;
  vTaskDelete(nullptr);
}
// Im Netz-Task: Fehlt heute, nach 1, 2, 4 … höchstens 30 min wieder; morgen ab 14 Uhr mit zufälligem Versatz, damit nicht alle Displays zugleich fragen
static void preisPlanen(bool frei) {
  static uint32_t zuletzt = 0, warte = 0; static int fehl = 0; static const uint32_t versatz = esp_random() % 1800;
  sperren();
  if (ein.zone != preisLandNr) { preisLandNr = ein.zone; preisTage[0] = preisTage[1] = PreisTag(); warte = zuletzt ? 60000 : 0; fehl = 0; }
  const int land = preisLandNr; freigeben();
  if (preisGleich) { preisGleich = false; fehl = 0; if (warte > 60000) warte = 60000; }
  if (!preisAn || !frei || preisLaeuft || pruefLaeuft || !preisLand(land) || (warte && millis() - zuletzt < warte)) return;
  const int64_t h = tagAnfang(0), m = tagAnfang(1);
  sperren(); const bool heute = !isnan(preisUm(h)), morgen = !isnan(preisUm(m)); freigeben();
  if (heute) { fehl = 0; if (morgen || time(nullptr) < h + 14 * 3600 + (int64_t)versatz) return; }
  zuletzt = millis(); warte = heute ? 1800000 : 60000UL << (fehl < 5 ? fehl : 5); if (warte > 1800000) warte = 1800000;
  if (fehl < 5) fehl++;
  preisLaeuft = true;
  if (xTaskCreatePinnedToCore(preisTask, "preis", 12288, nullptr, 1, nullptr, 0) != pdPASS) preisLaeuft = false;
}
static void pruefTask(void *) {
  updatePruefen();
  sperren(); pruefOk = lage.updGeprueft; freigeben();
  pruefLaeuft = false;
  vTaskDelete(nullptr);
}
// Läuft schon in setup(), während der PV-Monitor auf Einstellungen über USB wartet (21.12.: vorher erst danach, 4 s später)
static void wlanStarten() {
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname("PV-Monitor");
  if (ein.ssid[0]) { Serial.println("WLAN: verbinde"); WiFi.begin(ein.ssid, ein.pass); }
}
static void netzTask(void *) {
  bool warVerbunden = false, zeitAngestossen = false, zeitGemeldet = false;
  uint32_t letzteAbfrage = 0; bool ersteAntwort = true;
  for (;;) {
    uint32_t a = holeAnfragen();
    if (a & A_SCAN) scanNetze();
    if (a & A_VERBINDEN) {
      char ssid[33], pass[65];
      sperren(); snprintf(ssid, sizeof ssid, "%s", ein.ssid); snprintf(pass, sizeof pass, "%s", ein.pass); freigeben();
      Serial.println("WLAN: verbinde mit neuem Netz");
      if (verbinden(ssid, pass, 20000)) {
        Serial.println("WLAN: verbunden");
        wlanProbe = false; einstSichern(); verbindErgebnis = 2;
      } else {
        Serial.println("WLAN: Verbindung fehlgeschlagen");
        // Altes Netz wiederherstellen, damit der Monitor nicht ohne WLAN dasteht
        char s0[33], p0[65]; wlanAusSpeicher(s0, p0);
        sperren(); snprintf(ein.ssid, sizeof ein.ssid, "%s", s0); snprintf(ein.pass, sizeof ein.pass, "%s", p0); wlanProbe = false; freigeben();
        if (s0[0]) WiFi.begin(s0, p0);
        verbindErgebnis = 3;
      }
    }
    bool verbunden = WiFi.status() == WL_CONNECTED;
    if (verbunden && !warVerbunden) {
      Serial.printf("WLAN: verbunden nach %lu ms\n", (unsigned long)millis());
      mdnsStart();
      a |= A_ZEIT;
    }
    warVerbunden = verbunden;
    hassTakt(verbunden);
    if ((a & A_ZEIT) && verbunden) {
      configTzTime(zeitzone(ein.zone, ein.plz), "pool.ntp.org", "time.cloudflare.com", "time.google.com");
      zeitAngestossen = true;
    }
    if (zeitAngestossen && !zeitGemeldet && zeitGestellt()) { zeitGemeldet = true; Serial.println("Zeit: gestellt"); }
    // Selbst nachsehen: gleich nach dem Start, dann stündlich; ist GitHub nicht
    // erreichbar, nach 2 Minuten wieder (bisher erst nach 6 Stunden).
    static uint32_t letztePruefung = 0; static bool erstePruefung = true;
    uint32_t abstand = pruefOk ? 3600UL * 1000 : 120UL * 1000;
    // Die erste Prüfung erst nach dem ersten Bericht (oder 60 s nach dem
    // Verbinden): Sie dauert bis zu 20 s und hielt sonst die erste Anzeige auf.
    static uint32_t verbundenSeit = 0;
    if (!verbunden) verbundenSeit = 0; else if (!verbundenSeit) verbundenSeit = millis();
    bool ersteFrei = zeitGestellt() && (!ersteAntwort || !ip0() || millis() - verbundenSeit > 60000);
    if (verbunden && !preisLaeuft && (erstePruefung ? ersteFrei : millis() - letztePruefung > abstand)) a |= A_UPD_PRUEFEN;
    // Nie zwei verschlüsselte Verbindungen zugleich (Arbeitsspeicher): Von Hand Gewünschtes wartet, bis der Preis da ist
    if (preisLaeuft && (a & (A_UPD_PRUEFEN | A_UPD_LADEN))) { anfrage(a & (A_UPD_PRUEFEN | A_UPD_LADEN)); a &= ~(uint32_t)(A_UPD_PRUEFEN | A_UPD_LADEN); }
    // Eigener Task (Eugen 13.12.: die Werte froren beim Prüfen bis zu 20 s ein) - die Abfrage alle 3 s läuft weiter.
    if (verbunden && (a & A_UPD_PRUEFEN)) {
      erstePruefung = false; letztePruefung = millis();
      if (!pruefLaeuft) { pruefLaeuft = true; xTaskCreatePinnedToCore(pruefTask, "pruef", 12288, nullptr, 1, nullptr, 0); }
    }
    else if (a & A_UPD_PRUEFEN) updStatus(4, "kein WLAN");
    if (verbunden && (a & A_UPD_LADEN)) updateLaden();
    preisPlanen(verbunden && !erstePruefung && ersteFrei);
    // Suche erst, wenn das WLAN steht - nach dem Einschalten dauert das ein paar Sekunden
    static uint32_t sucheSeit = 0;
    if (a & A_SUCHE) {
      if (verbunden) { sucheSeit = 0; sucheSpeicher(); }
      else {
        if (!sucheSeit) sucheSeit = millis();
        if (millis() - sucheSeit < 25000) anfrage(A_SUCHE);
        else { sucheSeit = 0; sperren(); lage.sucheLaeuft = false; lage.fundAnz = 0; freigeben(); listeNeu = true; }
      }
    }

    // Abfrage je nach Benutzung alle 3, 5 oder 20 s, nachts auch bei einem Sprung am Smart Meter
    char ip[16]; bool ohneSp; sperren(); snprintf(ip, sizeof ip, "%s", ein.ip); ohneSp = ein.ohneSp(); freigeben();   // ohne Speicher gibt der Smart Meter den Takt vor
    // Läuft auch im Demomodus weiter, sonst fehlt der Verlauf, solange die Demo an ist (Prüfung 26.12.)
    if (verbunden && (ip[0] || ohneSp) && (millis() - letzteAbfrage >= (ruhig ? ABFRAGE_NACHT_S : flott ? ABFRAGE_FLOTT_S : ABFRAGE_TAG_S) * 1000UL || zaehlerSprung(letzteAbfrage))) {
      letzteAbfrage = millis();
      // Alle gewählten Speicher nacheinander. Antwortet einer nicht, gilt sein letzter Wert noch
      // 10 s (ein einzelner Aussetzer), danach läuft die Anzeige ohne ihn weiter: „1 von 2“.
      static Werte sw[SP_MAX], w; static char sip[SP_MAX][16] = {}, shost[SP_MAX][48];
      static uint32_t szeit[SP_MAX] = {}, sversuch[SP_MAX] = {}; static int sfehler[SP_MAX] = {};
      char jetztIp[SP_MAX][16] = {}; int soll; float cap;
      sperren();
      soll = ohneSp ? 0 : 1 + ein.mehrAnz; cap = ein.cap == 1920 ? 0 : ein.cap;   // 1920 = nicht eingetragen, siehe capFest()
      for (int i = 0; i < soll; i++) { snprintf(jetztIp[i], 16, "%s", i ? ein.mehr[i - 1].ip : ein.ip); snprintf(shost[i], sizeof shost[i], "%s", i ? ein.mehr[i - 1].host : ein.host); }
      freigeben();
      bool frisch = false;
      for (int i = 0; i < soll; i++) {
        if (strcmp(sip[i], jetztIp[i])) { snprintf(sip[i], 16, "%s", jetztIp[i]); sw[i].leeren(); szeit[i] = 0; sfehler[i] = 0; }
        // Dauerhaft stumm und andere liefern: nur noch alle 15 s fragen, sonst bremst das Warten die Anzeige
        if (soll > 1 && sfehler[i] >= 5 && millis() - sversuch[i] < 15000) continue;
        sversuch[i] = millis();
        static Werte neuW;
        if (holeBericht(sip[i], neuW, 2500)) {
          if (ersteAntwort || sfehler[i] >= 5) Serial.printf("Speicher %d: Antwort ok nach %lu ms\n", i + 1, (unsigned long)millis());
          // Anker: Den Modellnamen gab es bei der Suche vielleicht noch nicht, dann hier nachtragen
          if (istModbusSp(neuW.produkt) && strcmp(neuW.produkt, "Anker Solarbank")) {
            bool nach = false; sperren();
            char *zi = i ? (i <= ein.mehrAnz ? ein.mehr[i - 1].ip : nullptr) : ein.ip, *zp = i ? (i <= ein.mehrAnz ? ein.mehr[i - 1].produkt : nullptr) : ein.produkt;
            if (zi && !strcmp(zi, sip[i]) && strcmp(zp, neuW.produkt)) { snprintf(zp, sizeof ein.produkt, "%s", neuW.produkt); nach = true; }
            freigeben(); if (nach) einstSichern();
          }
          ersteAntwort = false; sfehler[i] = 0; sw[i] = neuW; szeit[i] = millis(); frisch = true;
        } else if (++sfehler[i] == 5 || sfehler[i] % 20 == 0) {
          Serial.printf("Speicher %d: keine Antwort (%d)\n", i + 1, sfehler[i]);
          // Neue Adresse vom Router? Über den mDNS-Namen nachschlagen.
          if (shost[i][0] && mdnsLaeuft) {
            IPAddress neu = MDNS.queryHost(shost[i], 2000);
            String ns = neu.toString();
            if (neu != IPAddress(0, 0, 0, 0) && strcmp(ns.c_str(), sip[i])) {
              bool ok = false;
              sperren();
              // nur, wenn an diesem Platz noch derselbe Speicher eingetragen ist (Auswahl inzwischen geändert?)
              char *ziel = i == 0 ? ein.ip : i <= ein.mehrAnz ? ein.mehr[i - 1].ip : nullptr;
              if (ziel && !strcmp(ziel, sip[i])) { snprintf(ziel, 16, "%s", ns.c_str()); ok = true; }
              freigeben();
              if (ok) { einstSichern(); Serial.println("Speicher: neue Adresse uebernommen"); }
            }
          }
        }
      }
      // Energiezähler: höchstens ein Speicher je Durchgang und jeder nur alle 10 min. Wer die Konsole nicht hat (404, 401), wird erst nach 6 h wieder gefragt
      {
        static char gip[SP_MAX][16] = {}; static uint32_t gzeit[SP_MAX] = {}, gwarte[SP_MAX] = {}; bool gefragt = false;
        for (int i = 0; i < SP_MAX; i++) {
          if (strcmp(gip[i], i < soll ? sip[i] : "")) { snprintf(gip[i], 16, "%s", i < soll ? sip[i] : ""); gwarte[i] = 0; sperren(); lage.ges[i] = Gesamt(); freigeben(); }
          if (gefragt || i >= soll || sfehler[i] || !sw[i].da || istModbusSp(sw[i].produkt) || (gwarte[i] && millis() - gzeit[i] < gwarte[i])) continue;
          gefragt = true; gzeit[i] = millis(); String b; Gesamt z;
          const int code = holeAntwort(sip[i], "/rpc", 2500, b, GES_FRAGE);
          if (code == 200 && leseGesamt(b.c_str(), z)) { sperren(); lage.ges[i] = z; freigeben(); datenNeu = true; }
          gwarte[i] = code == 404 || code == 401 ? 6UL * 3600 * 1000 : 600000UL;
        }
      }
      if (ohneSp) {
        char zip[16]; sperren(); snprintf(zip, sizeof zip, "%s", ein.zaehler); freigeben();
        float tp; if (holeZaehler(zip, tp, 2500)) { zaehlerW = tp; zaehlerZeit = millis(); frisch = true; ersteAntwort = false; }
      }
      zaehlerNeueAdresse();
      if (frisch) {
        bool da[SP_MAX]; int anz = 0;
        for (int i = 0; i < soll; i++) { da[i] = szeit[i] && millis() - szeit[i] < frist(10000); anz += da[i]; }
        { // letzte Vollladung je Modul; unter der Sperre, weil „Verlauf löschen“ die Liste leert
          uint32_t ht = datumHeute(); bool sichern = false;
          sperren();
          if (vollNeu && ht && soll && anz == soll) { vollNachholen(sw, soll); vollNeu = false; sichern = true; }
          for (int i = 0; i < soll; i++) if (da[i]) sichern |= vollPruefen(sw[i], vollListe, ht);
          freigeben();
          if (sichern) vollSichern();
        }
        if (!soll) { w.leeren(); w.da = true; } else if (soll == 1) w = sw[0]; else fasseZusammen(sw, da, soll, cap, w);
        // Smart Meter direkt danach abfragen, damit beide Werte zusammenpassen
        char zip[16]; sperren(); snprintf(zip, sizeof zip, "%s", ein.zaehler); freigeben();
        if (!soll) zaehlerEigen = false;                              // oben schon gefragt
        else if (zip[0]) { float tp; if (holeZaehler(zip, tp, 1500)) { zaehlerW = tp; zaehlerZeit = millis(); } zaehlerEigen = false; }
        else if (soll == 1 && da[0] && !isnan(sw[0].netzEigen)) { zaehlerW = sw[0].netzEigen; zaehlerZeit = millis(); zaehlerEigen = true; }   // Anker misst selbst
        else zaehlerEigen = false;
        bool zOk = (zip[0] || zaehlerEigen) && zaehlerZeit && millis() - zaehlerZeit < frist(15000);
        // Danach die Shellys mit weiteren Solaranlagen
        char shIp[SH_MAX][16] = {}, shNm[SH_MAX][24] = {}; int shn; sperren(); shn = ein.shAnz; for (int i = 0; i < shn; i++) { snprintf(shIp[i], 16, "%s", ein.sh[i].ip); snprintf(shNm[i], 24, "%s", ein.sh[i].name); } freigeben();
        // Schweigt ein Shelly länger als 5 min, läuft der Verlauf ohne ihn weiter: besser ohne seinen Ertrag als gar nichts (Prüfung 26.12.)
        static uint32_t shGut[SH_MAX] = {}; float extra = 0; bool shOk = true;
        for (int i = 0; i < shn; i++) {
          holeShelly(i, shIp[i], shNm[i]);
          if (shellyZeit[i] && millis() - shellyZeit[i] < frist(shellyRuhig[i] ? 50000 : 20000)) { extra += shellyW[i]; shGut[i] = millis(); }
          else if (millis() - shGut[i] < 5UL * 60 * 1000) shOk = false;
        }
        // Hat der Nutzer während der Abfrage anders gewählt, gehört das Ergebnis zur alten Auswahl
        sperren();
        bool gilt = !soll ? ein.ohneSp() : 1 + ein.mehrAnz == soll && !strcmp(ein.ip, sip[0]);
        for (int i = 1; gilt && i < soll; i++) gilt = !strcmp(ein.mehr[i - 1].ip, sip[i]);
        if (gilt) { for (int i = 0; i < SH_MAX; i++) lage.shW[i] = i < shn && shellyZeit[i] && millis() - shellyZeit[i] < frist(shellyRuhig[i] ? 50000 : 20000) ? shellyW[i] : NAN; lage.w = w; lage.spDa = soll ? anz : 1; if (soll > 1) for (int i = 0; i < soll; i++) { lage.einzel[i] = sw[i]; lage.einzel[i].da = da[i]; } }
        freigeben();
        if (gilt) {
          letzteOk = millis(); datenNeu = true;
          // Fehlt ein Speicher, wird nichts gebucht: eine Lücke ist ehrlicher als eine zu kleine Summe
          if (anz == soll && shOk) verlaufBuchen(w, zOk ? zaehlerW : NAN, extra);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(40));
  }
}

// =====================================================================
// Touch (GT911)
// =====================================================================
static uint8_t touchAdr = 0;
static uint8_t sucheTouch() {
  for (uint8_t i = 0; i < 2; i++) {
    Wire.beginTransmission(GT911_ADDRS[i]);
    if (Wire.endTransmission() == 0) return GT911_ADDRS[i];
  }
  return 0;
}
// -1 nichts Neues, 0 losgelassen, 1 berührt (x/y im Bild)
static int liesTouch(int &x, int &y) {
  if (!touchAdr) {                                    // beim Einschalten stumm geblieben (j.r, 31.12.): alle 2 s noch einmal suchen
    static uint32_t wann = 0;
    if (millis() - wann < 2000) return -1;
    wann = millis(); touchAdr = sucheTouch();
    if (touchAdr) Serial.println("Touch: doch noch gefunden");
    return -1;
  }
  Wire.beginTransmission(touchAdr);
  Wire.write(0x81); Wire.write(0x4E);
  if (Wire.endTransmission() != 0 || Wire.requestFrom((int)touchAdr, 1) != 1) return -1;
  uint8_t st = Wire.read();
  if (!(st & 0x80)) return -1;
  int erg = 0;
  if (st & 0x0F) {
    Wire.beginTransmission(touchAdr);
    Wire.write(0x81); Wire.write(0x50);
    if (Wire.endTransmission() == 0 && Wire.requestFrom((int)touchAdr, 4) == 4) {
      uint8_t xl = Wire.read(), xh = Wire.read(), yl = Wire.read(), yh = Wire.read();
      int px = xl | (xh << 8), py = yl | (yh << 8);
      if (px < 480 && py < 480) {
        panelZuBild(bildLage, px, py, x, y);
        erg = 1;
      }
    }
  }
  Wire.beginTransmission(touchAdr);
  Wire.write(0x81); Wire.write(0x4E); Wire.write(0x00);
  Wire.endTransmission();
  return erg;
}

// =====================================================================
// Licht
// =====================================================================
static uint32_t letzteBeruehrung = 0;
static int lichtJetzt = -1;
static bool nachts() {
  time_t j = time(nullptr); struct tm t; localtime_r(&j, &t);
  if (t.tm_year < 124) return false;
  int m = t.tm_hour * 60 + t.tm_min;
  return m >= 22 * 60 + 30 || m < 6 * 60 + 30;
}
static void lichtStellen() {
  const bool still = nachts() && millis() - letzteBeruehrung > 30000 && ui.hauptseite();
  if (ruhig && !still) { ruhigZuletzt = millis(); if (!ruhigZuletzt) ruhigZuletzt = 1; }   // vor ruhig setzen, sonst fehlt kurz die längere Frist
  ruhig = still; flott = letzteBeruehrung && millis() - letzteBeruehrung < FLOTT_MS;   // steuern auch den Abfragetakt
  int p = still ? ein.nachtHell : 100;
  if (p == lichtJetzt) return;
  lichtJetzt = p;
  // Das Auge empfindet Helligkeit nicht linear: 20 % Tastgrad wirken wie rund
  // 45 %. Mit Quadrat entspricht der eingestellte Wert dem Eindruck
  // (20 % -> 4 % Tastgrad), 100 % bleibt voll.
  float q = p / 100.0f;
  uint32_t d = (uint32_t)lroundf(q * q * 4095);
  ledcWrite(0, p > 0 && d < 2 ? 2 : d);
}

// =====================================================================
// Bild: Leinwand -> Bildspeicher des Panels
// =====================================================================
// Eine neue Seite in Häppchen von 16 Zeilen übertragen, mit kurzer Pause
// dazwischen: Ein Kopieren von 460 KB am Stück nimmt dem Panel den Zugriff auf
// den PSRAM, und das Bild zittert.
// Nur die Häppchen kopieren, die sich gegenüber dem bisher gezeigten Bild
// (alt) geändert haben. Bei einem Bericht sind das wenige Zahlen - vorher
// wurde jedes Mal der ganze Bildspeicher (460 KB) neu beschrieben. Das
// Schreiben ins PSRAM konkurriert mit dem Panel, das von dort liest; zu viel
// davon auf einmal und das Panel bekommt kurz keine Daten (schwarzes Blitzen).
// Bildlage (Eugen 4.12. und 31.12.): Die Leinwand liegt immer für den 3D-Ständer im Speicher,
// gedreht wird beim Kopieren, siehe bildlage.h.
// Zeitmessung (Copilot-Hinweis 13.12.): Höchstwerte, alle 10 s in die Startmeldungen, dann zurückgesetzt.
static volatile uint32_t mZeichnen = 0, mSperre = 0, mStriche = 0, mBloecke = 0, mSeiten = 0, mRechnen = 0, mKopieren = 0;
static void mMax(volatile uint32_t &m, uint32_t v) { if (v > m) m = v; }
// Blöcke (je 8 Bildspalten), in denen bisher Striche, Suchring oder Glitzer lagen. Im Bildspeicher steht dort mehr
// als in der alten Grundfläche - der Vergleich allein würde sie überspringen und alte Striche stehen lassen
// (Copilot 13.12.). Wird vor dem Tausch aus den Teilbildern gesetzt.
static bool blockAnim[60];
// Lage 0 und 2: Eine Bildspalte ist eine Zeile im Bildspeicher, also häppchenweise. Lage 1 und 3: Spalten quer durch den ganzen Speicher.
static int allesZeigen(const uint16_t *alt) {
  const int Z = 8, lg = bildLage; int n = 0;
  for (int r = 0; r < 480; r += Z) {                 // r = Zeile der Leinwand = 479 - Bildspalte x
    const uint16_t *q = basis.buf + r * 480;
    if (alt && !blockAnim[r / Z] && memcmp(q, alt + r * 480, Z * 480 * 2) == 0) continue;
    n++;
    for (int k = 0; k < Z; k++) spalteZeigen(fb, lg, q + k * 480, 479 - (r + k), 0, 480);
    if (lg & 1) continue;
    int ab, anz; lageZeilen(lg, 480 - r - Z, 0, Z, 480, ab, anz);
    Cache_WriteBack_Addr((uint32_t)(fb + ab * 480), anz * 480 * 2);
    delayMicroseconds(400);
  }
  if (lg & 1) Cache_WriteBack_Addr((uint32_t)fb, 480 * 480 * 2);
  return n;
}
static void teilZeigen(Leinwand &q, int x, int y, int w, int h) {
  const int lg = bildLage; int ab, anz;
  for (int xx = x; xx < x + w; xx++) spalteZeigen(fb, lg, q.an(xx, y), xx, y, h);
  lageZeilen(lg, x, y, w, h, ab, anz);
  Cache_WriteBack_Addr((uint32_t)(fb + ab * 480), anz * 480 * 2);
}

// Striche: erst alle Drähte fertig in den Teilspeicher rechnen, dann in einem
// Zug kopieren - so fehlen sie auch beim Neuzeichnen der Seite nie sichtbar.
struct Teil { Leinwand L; int x, y, w, h; };
static const int TEILE_MAX = 32;
static Teil teile[TEILE_MAX]; static int teilAnz = 0;
// Abzug der Drähte zum Zeitpunkt des Seitenwechsels - der Striche-Task liest
// nur diesen, nie ui direkt (ui gehört der Hauptschleife).
static Draht strDraht[8]; static volatile int strAnz = 0; static bool strTabs = false;
static volatile bool strPunkte = false;   // Suchpunkte laufen (Gerätesuche / WLAN-Suche)
static bool glitzerNeu = true;
static volatile bool strWeihn = false; static float strSx = 0, strSy = 0;   // Stern und Lichter funkeln (Weihnachten)
static void blockAnimMerken() {
  memset(blockAnim, 0, sizeof blockAnim);
  for (int i = 0; i < teilAnz; i++) {
    // Blöcke zählen Zeilen der Leinwand (Zeile = 479 - Bildspalte x), in beiden Einbaulagen
    int a = (479 - (teile[i].x + teile[i].w - 1)) / 8, b = (479 - teile[i].x) / 8;
    for (int k = a < 0 ? 0 : a; k <= b && k < 60; k++) blockAnim[k] = true;
  }
}
static void stricheRechnen(uint32_t ms) {
  teilAnz = 0; int belegt = 0;
  for (int i = 0; i < strAnz; i++) {
    Teil &t = teile[teilAnz];
    Oberflaeche::drahtRahmen(strDraht[i], t.x, t.y, t.w, t.h);
    if (belegt + t.w * t.h > TEIL_PX) break;
    t.L.init(teilBuf + belegt, t.x, t.y, t.w, t.h);
    belegt += t.w * t.h;
    for (int xx = t.x; xx < t.x + t.w; xx++) memcpy(t.L.an(xx, t.y), basis.an(xx, t.y), t.h * 2);
    if (strTabs) t.L.beschnitt(t.x, t.y, t.x + t.w, 400);   // nicht über die Reiterleiste
    Oberflaeche::striche(t.L, strDraht[i], ms);
    teilAnz++;
  }
  if (strPunkte && teilAnz < 8 && belegt + Oberflaeche::PKT_W * Oberflaeche::PKT_H <= TEIL_PX) {
    Teil &t = teile[teilAnz++];
    t.x = Oberflaeche::PKT_X; t.y = Oberflaeche::PKT_Y; t.w = Oberflaeche::PKT_W; t.h = Oberflaeche::PKT_H;
    t.L.init(teilBuf + belegt, t.x, t.y, t.w, t.h);
    for (int xx = t.x; xx < t.x + t.w; xx++) memcpy(t.L.an(xx, t.y), basis.an(xx, t.y), t.h * 2);
    t.L.flaeche(t.x, t.y, t.w, t.h, C_BG);
    Oberflaeche::suchPunkte(t.L, ms);
  }
  // Funkeln nur jedes dritte Bild (~10 Bilder/s). Der Stern jedes Mal; von den Glitzerpunkten nur die, die gerade
  // an- oder ausgehen (glitzerWar). Nach dem Neuzeichnen der Seite ist keiner zu sehen (glitzerNeu).
  static uint8_t funkelTakt = 0; static bool glitzerWar[GLITZER_ANZ];
  if (glitzerNeu) { glitzerNeu = false; memset(glitzerWar, 0, sizeof glitzerWar); }
  if (strWeihn && ++funkelTakt >= 3) {
    funkelTakt = 0;
    for (int i = 0; i < Oberflaeche::funkelAnz() && teilAnz < TEILE_MAX; i++) {
      bool an = false;
      if (i > 0) { an = Oberflaeche::glitzerAn(ms, i - 1); if (an == glitzerWar[i - 1]) continue; }
      Teil &t = teile[teilAnz];
      Oberflaeche::funkelRahmen(i, strSx, strSy, t.x, t.y, t.w, t.h);
      if (belegt + t.w * t.h > TEIL_PX) break;
      if (strTabs && t.y + t.h > 400) continue;            // nicht über die Reiterleiste
      if (i > 0) glitzerWar[i - 1] = an;
      t.L.init(teilBuf + belegt, t.x, t.y, t.w, t.h);
      belegt += t.w * t.h;
      for (int xx = t.x; xx < t.x + t.w; xx++) memcpy(t.L.an(xx, t.y), basis.an(xx, t.y), t.h * 2);
      Oberflaeche::funkelTeil(t.L, ms, i, strSx, strSy);
      teilAnz++;
    }
  }
}
static void stricheZeigen() { for (int i = 0; i < teilAnz; i++) teilZeigen(teile[i].L, teile[i].x, teile[i].y, teile[i].w, teile[i].h); }

static Lage zeichenLage;
static void lageHolen() {
  sperren();
  zeichenLage = lage;
  bool vorTag = ui.seite == S_VERLAUF && ui.verlTag > 0;
  if (ui.seite == S_VERLAUF && !vorTag) verlUI = verl;
  uint32_t heuteTag = verl.tag;
  freigeben();
  if (ui.seite == S_VERLAUF) {
    // Tage zählen: Dateien plus heute (heute liegt evtl. noch nicht als Datei vor)
    // Die Dateiliste nur neu lesen, wenn sich etwas geändert hat (21.12.: vorher bei jedem Zeichnen bis zu 31 Dateien)
    static uint32_t t[TAGE_PUF]; static int n = 0;
    if (tageNeu) { tageNeu = false; n = tageListe(t, TAGE_PUF); }
    int k = 0; uint32_t liste[TAGE];
    if (heuteTag) liste[k++] = heuteTag;
    for (int i = 0; i < n && k < TAGE; i++) if (t[i] != heuteTag) liste[k++] = t[i];
    zeichenLage.verlTage = k ? k : 1;
    if (vorTag && ui.verlTag < k) {
      uint32_t w = liste[ui.verlTag];
      if (w != verlAltTag) { if (tagLesen(w, verlAlt)) verlAltTag = w; else { verlAlt.leeren(0); verlAltTag = 0; } }
      verlUI = verlAlt;
    } else if (vorTag) verlUI.leeren(0);
  }
  uint32_t ok = letzteOk;
  zeichenLage.alterS = ok ? (int)((millis() - ok) / 1000) : -1; zeichenLage.altAb = frist(10000) / 1000;
  time_t j = time(nullptr); struct tm t; localtime_r(&j, &t);
  zeichenLage.uhr = t.tm_year >= 124;
  zeichenLage.hh = t.tm_hour; zeichenLage.mm = t.tm_min; zeichenLage.ss = t.tm_sec;
  zeichenLage.monat = zeichenLage.uhr ? t.tm_mon + 1 : 0; zeichenLage.tag = t.tm_mday;
  zeichenLage.datum = datumHeute();
  if (zeichenLage.alterS >= 0) {
    time_t z = j - zeichenLage.alterS; struct tm u; localtime_r(&z, &u);
    zeichenLage.okHH = u.tm_hour; zeichenLage.okMM = u.tm_min; zeichenLage.okSS = u.tm_sec;
  }
  zeichenLage.build = FW_BUILD;
  zeichenLage.demo = demoAn;
  zeichenLage.preisGeht = preisLand(ein.zone); zeichenLage.preisAn = preisAn;
  sperren(); zeichenLage.preis = demoAn ? 8.4f : ein.zone == preisLandNr ? preisUm(j) : NAN; freigeben();
  // Smart Meter: nur ein frischer Wert zählt (höchstens 15 s alt), sonst wie ohne Zähler
  zeichenLage.zaehler = ((ein.zaehler[0] || zaehlerEigen) && zaehlerZeit && millis() - zaehlerZeit < frist(15000)) ? zaehlerW : NAN;
  zeichenLage.sonneF = -1;
  float lat, lon;
  if (zeichenLage.uhr && plzOrt(ein.plz, ein.zone, lat, lon)) {
    // Mit Postleitzahl: Auf- und Untergang gerechnet, dieselbe Formel wie
    // sunTimes() in der App (NOAA, Refraktion 90,833 Grad), in UTC-Sekunden.
    int y = t.tm_year + 1900, mo = t.tm_mon + 1, d = t.tm_mday;
    int n = t.tm_yday + 1;
    float gw = 2 * (float)M_PI / 365 * (n - 1), rad = (float)M_PI / 180;
    float eqt = 229.18f * (0.000075f + 0.001868f * cosf(gw) - 0.032077f * sinf(gw) - 0.014615f * cosf(2 * gw) - 0.040849f * sinf(2 * gw));
    float decl = 0.006918f - 0.399912f * cosf(gw) + 0.070257f * sinf(gw) - 0.006758f * cosf(2 * gw) + 0.000907f * sinf(2 * gw) - 0.002697f * cosf(3 * gw) + 0.00148f * sinf(3 * gw);
    float ha = acosf(cosf(90.833f * rad) / (cosf(lat * rad) * cosf(decl)) - tanf(lat * rad) * tanf(decl)) / rad;
    float mittag = 720 - 4 * lon - eqt;
    // Tage seit 1970 für das heutige Ortsdatum (Howard Hinnant, days_from_civil)
    int yy = mo <= 2 ? y - 1 : y, era = yy / 400, yoe = yy - era * 400;
    int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    double mitte = (double)(era * 146097 + doe - 719468) * 86400;
    double auf = mitte + (mittag - 4 * ha) * 60, unter = mitte + (mittag + 4 * ha) * 60;
    double f = ((double)j - auf) / (unter - auf);
    if (!isnan(f) && f >= 0 && f <= 1) zeichenLage.sonneF = (float)f;
  } else if (zeichenLage.uhr && sonneAuf >= 0 && sonneUnter > sonneAuf) {
    // Ohne Postleitzahl: aus dem Verlauf des Vortags gelernt
    float m = t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f;
    float f = (m - sonneAuf) / (sonneUnter - sonneAuf);
    if (f >= 0 && f <= 1) zeichenLage.sonneF = f;
  }
  zeichenLage.wlanOk = WiFi.status() == WL_CONNECTED;
  zeichenLage.wlanRssi = zeichenLage.wlanOk ? WiFi.RSSI() : 0;
  zeichenLage.verlauf = &verlUI;
  if (demoAn) {
    zeichenLage.alterS = 0; zeichenLage.okHH = t.tm_hour; zeichenLage.okMM = t.tm_min; zeichenLage.okSS = t.tm_sec;
    demoGemeinsam(demoEin, ein);
    demoFuellen(zeichenLage, demoEin, demoSzene, millis(), demoGesucht);
    if (ui.seite == S_VERLAUF) { zeichenLage.verlTage = TAGE; demoVerlauf(verlUI, zeichenLage.datum, ui.verlTag, ui.verlTag ? SLOTS : zeichenLage.uhr ? (t.tm_hour * 60 + t.tm_min) / 5 : SLOTS); }
  }
}
static void seiteZeichnen() {
  lageHolen();
  arbeit.volleFlaeche();
  uint32_t t0 = micros();
  ui.zeichne(arbeit, zeichenLage);            // dauert - die Striche laufen derweil weiter
  uint32_t t1 = micros();
  xSemaphoreTake(bildSperre, portMAX_DELAY);
  blockAnimMerken();                                // wo bisher Animation lag, wird neu kopiert
  Leinwand z = basis; basis = arbeit; arbeit = z;   // arbeit = bisher gezeigtes Bild
  glitzerNeu = true;                                  // neue Seite: kein Glitzer mehr zu sehen
  // Nur Leitungen mit Fluss an den Striche-Task (ruhende zeichnet die Seite schon als Grundlinie), und offline
  // gar keine: alte Werte bleiben stehen, aber ohne laufende Striche (Copilot 13.12.)
  int n = 0;
  if (ui.seite == S_FLUSS && zeichenLage.alterS <= zeichenLage.altAb)
    for (int i = 0; i < ui.drahtAnz && n < 8; i++) if (ui.draht[i].an) strDraht[n++] = ui.draht[i];
  strAnz = n; strTabs = ui.tabs; strPunkte = ui.suchAnim;
  strWeihn = ui.seite == S_FLUSS && ui.weihnacht == 1 && Oberflaeche::weihnachtszeit(zeichenLage) && zeichenLage.w.da; strSx = ui.sternX; strSy = ui.sternY;
  stricheRechnen(millis());
  int bl = allesZeigen(ersterAufbau ? nullptr : arbeit.buf);
  ersterAufbau = false;
  stricheZeigen();
  xSemaphoreGive(bildSperre);
  mMax(mZeichnen, t1 - t0); mMax(mSperre, micros() - t1); mMax(mBloecke, bl); mSeiten++;
}

// Weihnachtstanne im Hintergrund malen; die Seite zeichnet sie erst, wenn sie fertig ist
static volatile bool tanneDa = false;
static void tanneTask(void *) {
  uint32_t t0 = millis(); ui.tanneVorbereiten();
  Serial.printf("Tanne vorbereitet in %lu ms\n", (unsigned long)(millis() - t0));
  tanneMalt = false; tanneDa = true;
  vTaskDelete(nullptr);
}
static void stricheTask(void *) {
  for (;;) {
    // Takt 33 ms, aber nach der Arbeit mindestens genauso lange Pause wie die Arbeit gedauert hat (wenigstens
    // 10 ms): so bleibt der Hauptschleife (Touch, Neuzeichnen) immer mindestens die Hälfte der Rechenzeit.
    // (13.12.: mit funkelnder Tanne reagierte der Monitor nicht mehr.)
    uint32_t t0 = millis();
    if (strAnz || strPunkte || strWeihn) {
      xSemaphoreTake(bildSperre, portMAX_DELAY);
      uint32_t r0 = micros();
      stricheRechnen(millis());
      uint32_t r1 = micros();
      stricheZeigen();
      mMax(mRechnen, r1 - r0); mMax(mKopieren, micros() - r1);   // wo steckt die Zeit? (14.12.)
      xSemaphoreGive(bildSperre);
    }
    // Takt 33 ms ohne Sprung (Copilot 13.12.: bei dt 22 -> 23 sprang das Bild von 33 auf 46 ms);
    // Pause nie kürzer als die Arbeit -> Hauptschleife hat immer mindestens die Hälfte
    int32_t dt = (int32_t)(millis() - t0), pause = 33 - dt;
    if (pause < dt) pause = dt;
    if (pause < 10) pause = 10;
    mMax(mStriche, (uint32_t)dt);
    vTaskDelay(pdMS_TO_TICKS(pause));
  }
}

// =====================================================================
// setup / loop
// =====================================================================
void setup() {
  Serial.setRxBufferSize(1024);   // Platz für die Einstellungszeile der App (vor begin!)
  Serial.begin(115200);
  delay(200);
  { char fw[20]; fwName(fw, sizeof fw, FW_BUILD); Serial.printf("\nPV-Monitor Firmware %s\n", fw); }
  startPruefen();
  sperre = xSemaphoreCreateMutex(); dateiSperre = xSemaphoreCreateMutex();

  ledcSetup(0, 5000, 12); ledcAttachPin(PIN_LICHT, 0); ledcWrite(0, 0);   // 12 Bit: feine Stufen auch ganz unten
  // 12 statt 16 MHz Pixeltakt (rund 42 statt 56 Bilder je Sekunde), wie in der
  // ESPHome-Beschreibung dieses Boards. Das Panel liest sein Bild ununterbrochen
  // aus dem PSRAM; schreibt die Firmware gleichzeitig eine ganze Seite dorthin,
  // kommt es nicht mehr hinterher und das Bild zittert - genau das zeigte Build 12
  // bei jedem Antippen. Weniger Lesebedarf lässt mehr Luft.
  gfx->begin(12000000);
  // Farbumkehr AN (0x21). Mit der Startfolge des Herstellers stimmen die
  // Farbbits, das Bild war in Build 12/13 aber genau umgekehrt: weißer Grund,
  // blaues Solar, roter Akku - jede Farbe ihr Gegenstück. Dieses Panel braucht
  // die Umkehr, das Herstellerdemo offenbar mit anderer Einstellung nicht.
  gfx->invertDisplay(true);
  fb = gfx->getFramebuffer();
  basisBuf = (uint16_t *)ps_malloc(480 * 480 * 2);
  arbeitBuf = (uint16_t *)ps_malloc(480 * 480 * 2);
  teilBuf = (uint16_t *)heap_caps_malloc(TEIL_PX * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!basisBuf || !arbeitBuf || !teilBuf || !fb) { Serial.println("Speicher fuer Bild fehlt"); }
  basis.init(basisBuf, 0, 0, 480, 480);
  arbeit.init(arbeitBuf, 0, 0, 480, 480);
  bildSperre = xSemaphoreCreateMutex();

  // Intro: ein paar Sekunden der PV-Monitor mit Name und Firmware, waehrend
  // im Hintergrund Touch, Dateien und Einstellungen geladen werden.
  uint32_t introAb = millis();
  { Preferences p; p.begin("pvm", true); bildLage = lageGueltig(p.getInt("lage", 0)); preisAn = p.isKey("preis") && p.getBool("preis", false); p.end(); }   // Bildlage schon fürs Intro
  if (basisBuf && fb) { intro(basis, FW_BUILD); allesZeigen(nullptr); ledcWrite(0, 4095); }

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  touchAdr = sucheTouch();
  Serial.println(touchAdr ? "Touch: gefunden" : "Touch: nicht gefunden");
  if (!touchAdr) {                                    // meldet sich ein anderer Touch-Chip? Hilft, fremde Boards zu erkennen
    static const uint8_t ANDERE[] = {0x15, 0x24, 0x38, 0x48, 0x55, 0x5A};
    for (uint8_t a : ANDERE) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) Serial.printf("I2C: antwortet an 0x%02X\n", a); }
  }

  einstLaden();
  wlanStarten();
  konfigEmpfangen(4000);   // App schickt nach dem Flashen ihre Einstellungen mit
  bildLage = ein.lage;
  fsOk = LittleFS.begin(true, "/lfs", 10, "spiffs");   // beim allerersten Start wird formatiert
  Serial.printf("Dateibereich: %s\n", fsOk ? "ok" : "FEHLER");
  aufraeumen();
  verlaufLaden();
  vollLaden();
  { Preferences p; p.begin("sonne", true); sonneAuf = p.getInt("auf", -1); sonneUnter = p.getInt("unter", -1); p.end(); }
  ui.e = &ein;
  if (!ein.ssid[0]) {
    // Ohne PLZ (nichts aus der App mitgegeben) zuerst Sprache und Land; die
    // WLAN-Liste wird derweil schon gesucht
    ui.einrichtung = true; ui.gehe(ein.plz[0] ? S_NETZE : S_START);
    lage.scanLaeuft = true; anfrage(A_SCAN);
  } else if (!ip0()) {
    ui.einrichtung = true; ui.wahlDa = false; ui.gehe(S_SPEICHER);
    lage.sucheLaeuft = true; anfrage(A_SUCHE);
  } else ui.gehe(S_FLUSS);

  while (millis() - introAb < 3000) delay(20);   // Intro mindestens 3 s
  seiteZeichnen();
  ledcWrite(0, 4095); lichtJetzt = 100;
  xTaskCreatePinnedToCore(netzTask, "netz", 12288, nullptr, 1, nullptr, 0);
  // Striche: eigener Task auf Kern 1, Vorrang vor der Hauptschleife (Priorität 1),
  // damit er sie auch mitten im Zeichnen einer Seite unterbricht.
  xTaskCreatePinnedToCore(stricheTask, "striche", 6144, nullptr, 2, nullptr, 1);
}

static bool unten = false, schlucken = false, gedrueckt = false;
static uint32_t tabsBis = 0;      // bis wann die Reiterleiste stehen bleibt
static int tx0, ty0, txl, tyl; static uint32_t t0 = 0, tZuletzt = 0;
static uint32_t preisSeit = 0;                       // Sprechblase zum Börsenpreis
static uint32_t letzteSekunde = 0, letzterTouch = 0, letztesLaufen = 0;
static int letzteSek = -1;

void loop() {
  uint32_t jetzt = millis();

  // ---- Touch ----
  // Auf Fluss, Zustand und Verlauf blendet die erste Berührung nur die
  // Reiterleiste ein; sie verschwindet 3 s nach der letzten Berührung wieder.
  // Gewischt wird nicht mehr (Entscheidung 25.11.).
  if (jetzt - letzterTouch >= 15) {
    letzterTouch = jetzt;
    int x, y, st = liesTouch(x, y);
    if (st == 1) {
      tZuletzt = jetzt;
      if (!unten) {
        unten = true; tx0 = txl = x; ty0 = tyl = y; t0 = jetzt;
        schlucken = lichtJetzt < 100;          // nachts weckt die erste Berührung nur das Licht
        letzteBeruehrung = jetzt; lichtStellen();
        // Rückmeldung: Knopf unter dem Finger sofort aufhellen
        // Auf Hauptseiten ohne Reiter wirkt ein Tipp auf einen Knopf sofort
        // (Regler, Felder, Logo); nur ein Tipp ins Leere blendet die Reiter ein.
        // Vorher schluckte der erste Tipp alles - und danach lag die Reiterleiste
        // genau über dem Helligkeitsregler, der so nie erreichbar war.
        if (!schlucken) {
          int i = ui.treffer(x, y);
          if (i >= 0) {
            const Knopf &k = ui.kn[i];
            int kx = max(0, (int)k.x), ky = max(0, (int)k.y);
            int kw = min(480, k.x + k.w) - kx, kh = min(480, k.y + k.h) - ky;
            if (kw > 0 && kh > 0) {
              xSemaphoreTake(bildSperre, portMAX_DELAY);
              basis.volleFlaeche();
              basis.hauch(kx, ky, kw, kh, 8, C_TEXT, 70);
              teilZeigen(basis, kx, ky, kw, kh);
              xSemaphoreGive(bildSperre);
              gedrueckt = true;
            }
          }
        }
      } else { txl = x; tyl = y; }
      if (ui.tabs) tabsBis = jetzt + 3000;
    }
    if (unten && (st == 0 || jetzt - tZuletzt > 150)) {
      unten = false;
      int dx = txl - tx0, dy = tyl - ty0;
      if (!schlucken && abs(dx) < 30 && abs(dy) < 30) {
        bool direkt = !(ui.hauptseite() && !ui.tabs) || ui.treffer(tx0, ty0) >= 0;
        if (!direkt && ui.tippNr >= 0) { ui.tippNr = -1; ui.neu = true; }   // Erklärung offen: nur schließen
        else if (!direkt) { ui.tabs = true; ui.neu = true; tabsBis = jetzt + 3000; }
        else {
          // Aufhellung mindestens 120 ms stehen lassen, sonst sieht man sie nicht
          if (gedrueckt && millis() - t0 < 120) delay(120 - (millis() - t0));
          bool warenDa = ui.tabs;
          sperren(); ui.tippe(tx0, ty0, zeichenLage); if (demoAn) demoNachTipp(ui, demoEin, ein, demoGesucht); freigeben();   // Tippen ändert Einstellungen, die der Netz-Kern liest
          if (warenDa && ui.hauptseite()) tabsBis = jetzt + 3000;
        }
      }
      if (gedrueckt) { gedrueckt = false; ui.neu = true; }   // Aufhellung wieder weg
    }
  }
  if (ui.tabs && (!ui.hauptseite() || (int32_t)(jetzt - tabsBis) > 0)) { ui.tabs = false; ui.neu = true; }

  // ---- Wünsche der Oberfläche ----
  uint32_t w = ui.wuensche; ui.wuensche = 0;
  if (w) {
    sprache = ein.sprache;
    if (w & W_VERBINDEN) wlanProbe = true;
    if (w & W_SICHERN) einstSichern();
    if (w & W_SCAN) { sperren(); lage.scanLaeuft = true; freigeben(); anfrage(A_SCAN); }
    if (w & W_VERBINDEN) anfrage(A_VERBINDEN);
    if (w & W_SUCHE) { sperren(); lage.sucheLaeuft = true; lage.fundAnz = lage.zfundAnz = lage.shfundAnz = 0; freigeben(); anfrage(A_SUCHE); }
    if (w & W_ZAEHLER) zaehlerZeit = 0;                              // Wert des vorigen Zählers gilt nicht mehr
    if (w & W_GERAET) { sperren(); lage.w.leeren(); freigeben(); letzteOk = 0; }
    if (w & W_ZONE) anfrage(A_ZEIT);
    if (w & W_HELL) lichtJetzt = -1;
    if (w & W_PREIS) {
      preisAn = !preisAn; preisGleich = preisAn; preisSeit = millis();
      Preferences pr; pr.begin("pvm", false); pr.putBool("preis", preisAn); pr.end();
    }
    if (w & W_LAGE) { bildLage = ein.lage; ersterAufbau = true; }   // nächstes Bild ganz neu
    if (w & W_UPD_PRUEFEN) anfrage(A_UPD_PRUEFEN);
    if (w & W_UPD_LADEN) anfrage(A_UPD_LADEN);
    if (w & W_RESET_VERLAUF) {
      // Woche löschen, heute neu beginnen; gelernte Sonnenzeiten gehören zum alten Ort
      Serial.println("Zurücksetzen: Verlauf");
      // alles unter beiden Sperren: der Netz-Task kann sonst dazwischen eine Tagesdatei zurückschreiben
      xSemaphoreTake(dateiSperre, portMAX_DELAY); sperren();
      uint32_t t[TAGE_PUF]; int n = tageListe(t, TAGE_PUF); char p[24];
      for (int i = 0; i < n; i++) { tagPfad(p, sizeof p, t[i]); LittleFS.remove(p); }
      uint32_t tag = verl.tag; verl.leeren(tag);
      buchung.neu();
      vollListe = VollListe(); vollNeu = false; vollSichern();
      tageNeu = true;
      freigeben(); xSemaphoreGive(dateiSperre);
      verlAltTag = 0;
      { Preferences pr; pr.begin("sonne", false); pr.clear(); pr.end(); }
      sonneAuf = sonneUnter = -1;
      ui.neu = true;
    }
    if (w & W_RESET_ALLES) {
      // Wie ab Werk: Dateibereich formatieren, alle eigenen NVS-Bereiche und das
      // vom WLAN-Treiber gemerkte Netz löschen, neu starten
      Serial.println("Zurücksetzen: alles");
      xSemaphoreTake(dateiSperre, portMAX_DELAY);   // bis zum Neustart schreibt niemand mehr Tagesdateien
      if (fsOk) LittleFS.format();
      const char *ns[] = {"pvm", "sonne", "verlauf", "voll"};
      for (const char *n : ns) { Preferences pr; pr.begin(n, false); pr.clear(); pr.end(); }
      WiFi.disconnect(true, true);
      delay(300);
      ESP.restart();
    }
    if (w & W_LOGO) {
      // dreimal innerhalb von 2 s: Demomodus umschalten
      static uint32_t erstes = 0; static int zahl = 0;
      if (millis() - erstes > 2000) { erstes = millis(); zahl = 0; }
      if (demoAn) { demoSzene = (demoSzene + 1) % DEMO_SZENEN; ui.neu = true; }
      if (++zahl >= 3) {
        zahl = 0; erstes = 0;
        if (!demoAn) { demoAnlage(demoEin, ein); demoSzene = 0; demoGesucht = false; }
        demoAn = !demoAn;
        ui.e = demoAn ? &demoEin : &ein; ui.zustNr = 0;
        Serial.printf("Demo: %s\n", demoAn ? "an" : "aus");
        ui.gehe(S_FLUSS);
      }
    }
  }
  // ---- Ergebnisse des Netz-Tasks ----
  if (verbindErgebnis) {
    int e = verbindErgebnis; verbindErgebnis = 0;
    if (e == 2) {
      // Speicher schon bekannt (z. B. beim Flashen aus der App mitgegeben): gleich zum Fluss
      if (!ip0()) {
        ui.einrichtung = true;
        sperren(); lage.sucheLaeuft = true; lage.fundAnz = lage.zfundAnz = 0; freigeben();
        anfrage(A_SUCHE); ui.wahlDa = false; ui.gehe(S_SPEICHER);
      } else { ui.einrichtung = false; ui.gehe(S_FLUSS); }
    } else ui.zeigeMeldung(T(T_VERB_FEHLER), true);
  }
  if (listeNeu) { listeNeu = false; if (ui.seite == S_NETZE || ui.seite == S_SHELLY || ui.seite == S_MODULE || ui.seite == S_SPEICHER || ui.seite == S_UPDATE || ui.seite == S_EINST) ui.neu = true; }

  // Neuerungen nur noch über den Knopf „Was ist neu?“, nicht mehr von selbst (Eugen 9.12.)
  // Im Demomodus gibt ein eigener Takt vor, wann neu gezeichnet wird; die Werte kommen aus demo.h
  static uint32_t demoTakt = 0;
  if (demoAn && (datenNeu = jetzt - demoTakt >= ZENDURE_ABSTAND_S * 1000UL)) demoTakt = jetzt;
  if (datenNeu) { datenNeu = false; if (ui.hauptseite() || ui.seite == S_MODULE || ui.seite == S_ANLAGE || ui.seite == S_SHELLY) ui.neu = true; }

  // ---- Einmalig: Dank mit QR-Code zu Ko-fi, 5 Minuten nach dem Start ----
  // Nur auf dem Fluss und wenn niemand gerade tippt; einmal weggetippt, kommt er nie wieder.
  static int8_t kofiOffen = -1;                       // -1 = noch nicht gelesen
  if (kofiOffen < 0) { Preferences pr; pr.begin("pvm", true); kofiOffen = pr.getBool("kofi", false) ? 0 : 1; pr.end(); }
  if (kofiOffen == 1 && jetzt > 5UL * 60 * 1000 && ui.seite == S_FLUSS && !ui.tabs) {
    kofiOffen = 0;
    Preferences pr; pr.begin("pvm", false); pr.putBool("kofi", true); pr.end();
    ui.gehe(S_DANKE);
  }

  if (ui.preisInfo && millis() - preisSeit > 5000) { ui.preisInfo = false; ui.neu = true; }
  static int tippAlt = -1; static uint32_t tippSeit = 0;               // Erklärung zu einem Wort: nach 3 s zu
  if (ui.tippNr != tippAlt) { tippAlt = ui.tippNr; tippSeit = millis(); }
  else if (ui.tippNr >= 0 && millis() - tippSeit > Oberflaeche::TIPP_MS) { ui.tippNr = tippAlt = -1; ui.neu = true; }

  // ---- Zeichnen ----
  time_t tj = time(nullptr); struct tm tt; localtime_r(&tj, &tt);
  static bool tanneVersucht = false;
  if (!tanneVersucht && tt.tm_year >= 124 && (tt.tm_mon == 11 || (tt.tm_mon == 0 && tt.tm_mday == 1))) {   // wie weihnachtszeit()
    tanneVersucht = true;
    tannePuffer = (uint16_t *)heap_caps_malloc(TANNE_W * TANNE_H * 2, MALLOC_CAP_SPIRAM);   // 300 KB, nur zur Weihnachtszeit
    tanneMalt = tannePuffer != nullptr;
    if (tanneMalt && xTaskCreatePinnedToCore(tanneTask, "tanne", 6144, nullptr, 1, nullptr, 1) != pdPASS) tanneMalt = false;
  }
  if (tanneDa) { tanneDa = false; if (ui.seite == S_FLUSS && ui.weihnacht == 1) ui.neu = true; }
  if (ui.neu) {
    seiteZeichnen();
    letzteSek = tt.tm_sec;
  } else if (tt.tm_sec != letzteSek) {
    letzteSek = tt.tm_sec;
    // "Stand" ändert sich nur mit neuen Daten (dann wird ohnehin gezeichnet).
    // Jede Sekunde wird nur geprüft, ob die Anzeige auf "Offline" springen muss;
    // der Verlauf bekommt einmal je Minute neue Punkte.
    static bool warOffline = false;
    uint32_t ok = letzteOk;
    bool offline = !demoAn && ok && millis() - ok > frist(10000);
    // Smart Meter: Wechsel frisch -> veraltet (15 s) sofort zeigen, auch wenn der Speicher gerade nichts schickt
    static bool warZaehler = false;
    bool zaehlerFrisch = (ein.zaehler[0] || zaehlerEigen) && zaehlerZeit && millis() - zaehlerZeit < frist(15000);
    if (offline != warOffline || zaehlerFrisch != warZaehler || (ui.hauptseite() && tt.tm_sec == 0)) {
      warOffline = offline; warZaehler = zaehlerFrisch; seiteZeichnen();
    }
    if (tt.tm_sec % 10 == 0 && (mSeiten || mStriche)) {
      Serial.printf("Zeit: zeichnen %lu ms, Sperre %lu ms, Bloecke %lu, Seiten %lu, Striche %lu ms (rechnen %lu, kopieren %lu) (Hoechstwerte 10 s)\n",
        (unsigned long)(mZeichnen / 1000), (unsigned long)(mSperre / 1000), (unsigned long)mBloecke,
        (unsigned long)mSeiten, (unsigned long)mStriche, (unsigned long)(mRechnen / 1000), (unsigned long)(mKopieren / 1000));
      mZeichnen = mSperre = mStriche = mBloecke = mSeiten = mRechnen = mKopieren = 0;
    }
    lichtStellen();
  }
  // Striche zeichnet stricheTask
  if (jetzt - letztesLaufen > 60000) {
    if (!letztesLaufen) startBestaetigen();       // eine Minute ohne Absturz: neue Fassung gilt
    letztesLaufen = jetzt; Serial.println("laeuft");
  }
  delay(2);
}
