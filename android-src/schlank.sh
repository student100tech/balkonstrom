#!/bin/bash
# Ersetzt die 26 Startbilder (6,6 MB) durch die Hintergrundfarbe der App (Eugen 29.12.). Ab Android 12 zeigt sie niemand mehr,
# ältere Handys bekommen die Farbe. Aufruf im Hauptordner nach „cap sync“, in beiden Bauabläufen gleich.
set -e
R=android/app/src/main/res
find $R -name 'splash.png' -delete
mkdir -p $R/drawable
cat > $R/drawable/splash.xml <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<color xmlns:android="http://schemas.android.com/apk/res/android" android:color="#0B0D12" />
XML
