#!/bin/bash
# Hält die App klein (Eugen 29.12.: „Alles, was nicht benötigt wird, fliegt raus“). Aufruf im Hauptordner nach „cap sync“,
# in beiden Bauabläufen gleich.
set -e
R=android/app/src/main/res
# 26 Startbilder (6,6 MB) zeigt ab Android 12 niemand mehr; ältere Handys bekommen die Hintergrundfarbe der App
find $R -name 'splash.png' -delete
mkdir -p $R/drawable $R/raw
cat > $R/drawable/splash.xml <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<color xmlns:android="http://schemas.android.com/apk/res/android" android:color="#0B0D12" />
XML
# Mitgelieferter Fremdcode und Bilder, die nichts benutzt, fallen beim Bau weg (R8)
cp android-src/proguard-rules.pro android/app/proguard-rules.pro
cat > $R/raw/keep.xml <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<resources xmlns:tools="http://schemas.android.com/tools" tools:keep="@xml/*" />
XML
cat >> android/app/build.gradle <<'GRADLE'

android {
    buildTypes {
        release {
            minifyEnabled true
            shrinkResources true
            proguardFiles getDefaultProguardFile('proguard-android-optimize.txt'), 'proguard-rules.pro'
        }
    }
}
GRADLE
