# Prüfungen am PC
`bash tools/pruefung/einrichten.sh`, danach (alles aus dem Hauptordner des Klons):
- **Zeichencode, 16.000 Zufallsseiten:** `g++ -std=gnu++11 -w -g -O1 -fsanitize=address,undefined -Ifirmware/pvmonitor /tmp/yo/zall.cpp -o /tmp/yo/zall && /tmp/yo/zall | tail -1`
- **EcoFlow, AECC, Indevolt, SunEnergyXT:** `fremd_srv.py art Port [stoer]` stellt die vier Speicher nach, `fremd_disp.py` baut `/tmp/fd/disp` (Aufruf: art Port502 Port8080 Port80 Anzahl) aus dem Code des Displays, `FremdProbe.java` mit dem der App. `ha/a13.py` prüft Einrichtung, Bericht und Hinweisfenster, `ha/vgl2.py` die Rechnung App gegen Display.
- **Gerätecode, nur Syntax:** `g++ -std=gnu++11 -fpermissive -w -I/tmp/stub2 -Ifirmware/pvmonitor -c /tmp/kon/ino.cpp -o /tmp/ino.o`. Wirklich übersetzt wird erst beim Bau, ebenso Java.
- **App-Skript:** größtes `<script>` aus `www/index.html` nach `/tmp/lint/app.js`, dort eslint laufen lassen: 0 Fehler.
- **Vorher** `bash wasm/bauen.sh`, sonst fehlt `www/monitor.wasm` (nicht eingecheckt).
- **Home Assistant:** `srv.py` stellt es nach, `B.java` macht `HaVerbindung.java` für den Browser erreichbar. `bash /tmp/ha/lauf.sh a2.py` (Ablauf, Widerruf, Ausfall, Umzug), `a4.py` (Auswahl, Sprachen), `a5.py` (Zendures Anbindung ohne Energie-Dashboard), `a7.py` (Geräteliste), `a8.py` (Fox H3 Smart als Solarquelle), `a9.py` (Anker Smart Meter), `a10.py` (vier Speicher, einer ohne Akku), `a11.py` (Kapazität nach dem Abwählen eines Hubs), `a12.py` (Einstellungen fürs Display je nach Firmware). `t1.py` prüft nur die Verbindung, `t3.py` das Display gegen Googles Protobuf-Bibliothek, `vgl.py` die Rechnung App gegen Display, `fuzz` Zufallsdaten.
- **Fox nachgestellt:** `fox_srv.py Port Modell Akkuzustand Ladestand Watt [stumm|belegt]`, `stumm` = schweigt auf unbekannte Register wie das echte Gerät.
- **Bilder vom Display:** `hilfe.py` schreibt `hilfe.cpp` (Home-Assistant-Seiten), `nn01.cpp` das Neuerungsfenster.
