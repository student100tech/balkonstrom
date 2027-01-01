#!/bin/bash
# Prüfumgebung in einer frischen Arbeitsumgebung herstellen. Erwartet den Klon unter /home/claude/balkonstrom.
# Danach siehe LIESMICH.md. Die Skripte benutzen feste Pfade unter /tmp.
set -e
H=$(cd "$(dirname "$0")" && pwd)
mkdir -p /tmp/yo /tmp/ha/de /tmp/ha/out /tmp/stub2 /tmp/kon /tmp/lint
cp "$H"/zall.cpp "$H"/nn01.cpp /tmp/yo/; cp "$H"/geruest.py /tmp/yo/dz.py; cp -r "$H"/stub/. /tmp/stub2/; cp "$H"/ino.cpp /tmp/kon/; cp "$H"/eslint.config.js /tmp/lint/
cp -r "$H"/ha/. /tmp/ha/; mv /tmp/ha/B.java /tmp/ha/de/
cp "$H"/../../android-src/HaVerbindung.java /tmp/ha/de/
I="$H"/../../firmware/pvmonitor
cd /tmp/ha; javac -encoding UTF-8 -d out org/json/*.java de/*.java
g++ -std=gnu++11 -w -O1 -g -fsanitize=address,undefined -I"$I" fuzz.cpp -o fuzz
g++ -std=gnu++11 -w -O1 -g -fsanitize=address,undefined -I"$I" disp.cpp -o disp
echo "fertig"
