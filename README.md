# PV-Monitor

![Der PV-Monitor als Tischdisplay: Solar, Netz, Haus und Akku live](docs/bilder/titel.jpg)

[**App kostenlos bei Google Play**](https://play.google.com/store/apps/details?id=de.elektroautonews.pvmonitor) (Android)

**Ein Tischdisplay für deinen Balkonspeicher – zum Selberbauen.** Der PV-Monitor
zeigt rund um die Uhr, wohin dein Strom fließt: von den Solarmodulen in den Akku,
ins Haus und ins Netz. Er liest den Speicher **direkt im WLAN** – kein Konto,
keine Cloud, und es wird nur gelesen, nichts verändert.

![Vier Seiten des Displays: Energiefluss, Zustand der Akkus, Verlauf und Solarquellen](docs/bilder/seiten.jpg)

Kein Display? Die App zeigt dasselbe auf Handy und Tablet, im Vollbild mit zwei Seiten
nebeneinander, und der Bildschirm bleibt an.

![Vollbild auf dem Tablet: links der Energiefluss, rechts der Zustand der Akkus](docs/bilder/tablet.jpg)

Die **Android-App** ist auch die Begleit-App zum Bau:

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

![Die App: Geräte finden, alles sehen, Display bauen](docs/bilder/app.jpg)

Sprachen: Deutsch, Englisch, Französisch, Spanisch und Russisch. Alle Bilder zeigen Beispielwerte.

## Bauteile

- 4-Zoll-Touchdisplay Guition ESP32-S3-4848S040 (480 × 480)
- Ständer aus dem 3D-Drucker (Remix von zervez auf MakerWorld) oder fertige
  Halterung
- 90°-Winkeladapter USB-C, USB-C-Kabel, 5-V-Netzteil

Die aktuellen Links stehen in der App (Reiter Bauanleitung). Sie kommen aus
`shared/links.json` und lassen sich ohne neue App-Version ändern.

## Unterstützte Geräte

Bestätigt: Zendure **SolarFlow 800**, **800 Plus**, **800 Pro**, **800 Pro 2**,
**1600 AC+**, **2400 AC**, **2400 AC+**, **2400 Pro**, **4000 Mix Pro**, **Smart Meter 3CT**, **3CT-S** und **D0**, everHome **EcoTracker**, **IOmeter**, **Shelly Pro 3EM** und **Shelly 3EM** (1. Generation).
Weitere Zendure-Modelle mit lokaler Schnittstelle sollten laufen
(SolarFlow 3000/4000 Mix AC+),
ebenso Shelly 3EM-63 Gen3, Pro 3EM (3CT63, 400) und Pro EM, HomeWizard P1, Anker Smart Meter Gen 2 und P1 Meter (Modbus TCP, ungetestet), Tasmota-Lesekopf (SML)
und Fronius-Wechselrichter mit Smart Meter. Neu: **Anker Solarbank Max AC** (in der App bestätigt), **4 E5000 Pro**, **Max**, **XE**, **XE AC** und das **Power Dock** (ungetestet; darüber auch Solarbank E1600, 2 und 3) sowie **Solakon ONE**, **ONE Pro**, **FoxESS MQ2200** und **Avocado 22 Pro**, **Marstek Venus A**, **Venus D** und **Venus E 3.0** (ungetestet; Marstek nur per LAN-Kabel und nur für einen Leser zugleich, nicht neben Home Assistant) über Modbus TCP, bei Anker in der Anker-App unter Einstellungen für externe Steuerung einzuschalten. Ebenfalls ungetestet: **EcoFlow STREAM 3000**, **5000** und **AC 5000** (Modbus TCP, in der EcoFlow-App freizugeben; ältere STREAM nur zusammen mit einem STREAM 5000), **Indevolt** SolidFlex und PowerFlex (HTTP, Port 8080, in der Indevolt-App freizugeben), **SunEnergyXT 500** und **500 Pro** (HTTP) sowie Speicher mit AECC-Technik (TCP, Port 8080, nur ein Leser zugleich): Sunpura S2400, Lunergy Hub 2400 AC, AEG Solarcube, AFERIY PS240, AccuMate Plug-In Battery, JET GreenARK Pro, Oscal Power Storage 2000, Fossibot FBP 1200, Humsienk NOVA und Voltdeer SR5000. Was vorher einzuschalten ist, zeigt die App unter Info → Unterstützte Geräte. Ohne lokale Schnittstelle und damit
nicht direkt lesbar sind Zendure Hyper 2000, Hub 1200/2000, AIO 2400 und Ace 1500, Growatt NEXA 2000 und NOAH 2000, Hoymiles MS-A2, Jackery SolarVault 3 Pro und Pro Max, Marstek Saturn B2500-D, Jupiter C Plus, Venus C und Venus E Gen 2.0 sowie Anker SOLIX Solarbank E1600, 2 und 3 (die auch über ein Power Dock gehen). Sie gehen in der App über **Home Assistant**, wenn sie dort eingebunden sind (bestätigt mit zwei Hub 2000, sonst ungetestet).

Eine weitere Solaranlage zählt mit, wenn sie hinter einem messenden Shelly hängt (1PM, Plug S, PM Mini,
auch Plus/Gen3): bei der Einrichtung auswählen, der Ertrag kommt zum Solarkreis dazu. Bestätigt mit Shelly Plug S Gen3, Outdoor Plug S Gen3, Plus Plug S, 1PM Mini Gen3 und dem dreiphasigen 3EM-63 Gen3,
auch mit vier Stück, mit zwei PM Mini Gen3 und mit dem **Anker Smart Plug Gen 2** (Modbus TCP). Ohne Shelly ebenfalls bestätigt:
**OpenDTU**, auch mehrere (Summe aller Hoymiles-Wechselrichter aus `/api/livedata/status`; „nur Lesen ohne Anmeldung“ muss in OpenDTU erlaubt sein, wie ab Werk),
**AhoyDTU** bis Version 0.8.x (alle erreichbaren Wechselrichter aus `/api/index`) und ein **Fronius-Wechselrichter** ohne Smart Meter und ohne Akku
(`P_PV` aus `/solar_api/v1/GetPowerFlowRealtimeData.fcgi`). Noch ungetestet: Shelly Pro 3EM als Solarquelle.
**SMA-Wechselrichter** ohne Akku gehen ebenfalls (AC-Leistung über Modbus TCP, muss am Wechselrichter eingeschaltet
sein), bestätigt mit dem Sunny Boy 3600TL-21, ebenso **Huawei SUN2000** ohne Huawei-Akku über den SDongle, bestätigt in der App mit dem SUN2000-8KTL-M1 (AC-Leistung über Modbus TCP,
muss eingeschaltet sein; der Dongle verträgt nur eine Verbindung zugleich, also am besten nichts anderes daran mitlesen lassen).
Ebenso **FoxESS H3 Smart** ohne Akku am Wechselrichter (AC-Leistung über Modbus TCP), in der App bestätigt. Noch ungetestet: **FoxESS H3-Pro** ohne Akku.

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
android-src/          Capacitor-Plugins: Gerätesuche, Flashen, Update; schlank.sh hält die App klein
firmware/pvmonitor/   Firmware des PV-Monitors (Arduino, ESP32-S3)
  seiten.h            alle Seiten – dieselbe Datei läuft auch in der App-Vorschau
  texte.h             Texte in fünf Sprachen
firmware/AENDERUNGEN.txt  Neuerungen je Firmware-Build (am Monitor unter „Was ist neu?“)
shared/links.json     Bauteil-Links der App
tools/                Erzeuger für Schriften und Symbole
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
