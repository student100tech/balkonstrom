# PV-Monitor

**Ein Tischdisplay für deinen Balkonspeicher – zum Selberbauen.** Der PV-Monitor
zeigt rund um die Uhr, wohin dein Strom fließt: von den Solarmodulen in den Akku,
ins Haus und ins Netz. Er liest den Speicher **direkt im WLAN** – kein Konto,
keine Cloud, und es wird nur gelesen, nichts verändert.

Die **Android-App** ist die Begleit-App zum Bau:

- **Bauanleitung** – Bauteile mit Links, Zusammenbau mit Video
- **Flashen** – Board per USB-C ans Handy, Firmware aufspielen, ohne PC und
  ohne Treiber; auf Wunsch mit den Einstellungen aus der App
- **Mehrere Speicher** – bis zu vier Geräte werden zusammengerechnet, unter „Zustand“
  einzeln mit allen Akkumodulen
- **Vorschau** – derselbe Code wie auf dem Display, mit dem eigenen Speicher
  oder im Demomodus; so siehst du vor dem Bau, was du bekommst
  (dreimal aufs Logo tippen: Beispielanlage mit zwei Speichern, Smart Meter und Shelly;
  im Demomodus wechselt ein Tipp aufs Logo die Situation)
- **Einrichtung** – Sprache, Land und PLZ, Gerätesuche im WLAN, Modulleistung
  und Akkukapazität

Danach läuft der PV-Monitor allein und holt sich Updates selbst über WLAN.

Play Store: im geschlossenen Test. Sprachen: Deutsch, Englisch, Französisch,
Russisch.

## Bauteile

- 4-Zoll-Touchdisplay Guition ESP32-S3-4848S040 (480 × 480)
- Ständer aus dem 3D-Drucker (Remix von zervez auf MakerWorld) oder fertige
  Halterung
- 90°-Winkeladapter USB-C, USB-C-Kabel, 5-V-Netzteil

Die aktuellen Links stehen in der App (Reiter Bauanleitung). Sie kommen aus
`shared/links.json` und lassen sich ohne neue App-Version ändern.

## Unterstützte Geräte

Bestätigt: Zendure **SolarFlow 800**, **800 Plus**, **800 Pro**, **800 Pro 2**,
**1600 AC+**, **2400 AC**, **2400 AC+**, **2400 Pro**, **4000 Mix Pro**, **Smart Meter 3CT**, **3CT-S** und **D0**, everHome **EcoTracker**, **IOmeter** und **Shelly Pro 3EM**.
Weitere Zendure-Modelle mit lokaler Schnittstelle sollten laufen
(SolarFlow 3000/4000 Mix AC+),
ebenso Shelly 3EM, 3EM-63 Gen3, Pro 3EM (3CT63, 400) und Pro EM, HomeWizard P1, Tasmota-Lesekopf (SML)
und Fronius-Wechselrichter mit Smart Meter. Neu: **Anker Solarbank Max AC** (in der App bestätigt), **4 Pro** und **Max** (ungetestet) über Modbus TCP, in der Anker-App unter Einstellungen für externe Steuerung einzuschalten. Ohne lokale Schnittstelle und damit
nicht möglich: Hyper 2000, Hub 1200/2000, AIO 2400, Ace 1500.

Eine weitere Solaranlage zählt mit, wenn sie hinter einem messenden Shelly hängt (1PM, Plug S, PM Mini,
auch Plus/Gen3): bei der Einrichtung auswählen, der Ertrag kommt zum Solarkreis dazu. Bestätigt mit Shelly Plug S Gen3, 1PM Mini Gen3 und dem dreiphasigen 3EM-63 Gen3,
auch mit vier Stück, und mit dem **Anker Smart Plug Gen 2** (Modbus TCP, in der App bestätigt). Noch ungetestet: Shelly Pro 3EM als Solarquelle und **OpenDTU**
(Summe aller Hoymiles-Wechselrichter aus `/api/livedata/status`; „nur Lesen ohne Anmeldung“ muss in OpenDTU erlaubt sein, wie ab Werk), die **AhoyDTU** bis Version 0.8.x (alle erreichbaren Wechselrichter aus `/api/index`),
ebenso ein **Fronius-Wechselrichter** ohne Smart Meter und ohne Akku (`P_PV` aus `/solar_api/v1/GetPowerFlowRealtimeData.fcgi`).

## Woher die Daten kommen

`GET http://<IP>/properties/report` am Speicher (Zendure zenSDK), alle paar
Sekunden; das Zendure Smart Meter antwortet auf demselben Pfad unter eigener
IP, ein Shelly auf `/rpc/EM.GetStatus?id=0` (1. Generation: `/status`), der
EcoTracker auf `/v1/json`.
Gefunden werden beide per mDNS und durch Abklopfen des eigenen /24-Netzes.

## Aufbau des Repos

```
www/index.html        die App (eine Datei)
www/monitor.wasm      die Firmware-Oberfläche als WebAssembly (wird im Build erzeugt)
android-src/          Capacitor-Plugins: Gerätesuche, Flashen, Update
firmware/pvmonitor/   Firmware des PV-Monitors (Arduino, ESP32-S3)
  seiten.h            alle Seiten – dieselbe Datei läuft auch in der App-Vorschau
  texte.h             Texte in vier Sprachen
firmware/AENDERUNGEN.txt  Neuerungen je Firmware-Build (am Monitor unter „Was ist neu?“)
shared/modell.json    Farben, Umrechnungen, Schwellen – eine Quelle für App und Firmware
shared/links.json     Bauteil-Links der App
tools/                Erzeuger für Schriften, Symbole, Modell; tools/vorschau.cpp rendert alle Seiten
wasm/bauen.sh         übersetzt seiten.h nach www/monitor.wasm
```

## Bauen

GitHub Actions: Push auf `main` baut die Test-App „PV-Monitor Test“ (`build-N`,
Paket `de.elektroautonews.pvmonitor.test`, signiert mit dem Upload-Schlüssel) und bei Änderungen
unter `firmware/` die Firmware (`fw-N`); ein Push auf den Branch `play` baut
die Play-Store-Fassung (`play-v3.N`).

## Lizenzen

Schriften Manrope und Roboto (SIL OFL 1.1), Symbole von Lucide (ISC) und
Phosphor (MIT) – Einzelheiten in `LIZENZEN.txt`. PV-Monitor ist ein
unabhängiges Projekt ohne Verbindung zu Zendure oder einem anderen Hersteller.
