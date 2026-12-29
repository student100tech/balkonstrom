// Feste Werte: Strichmuster, Umrechnung der Rohwerte, Farben (früher aus shared/modell.json)
#pragma once

// Strichmuster der Energieflüsse
static constexpr int FLUSS_PERIODE = 24;
static constexpr int FLUSS_STRICHLAENGE = 4;
static constexpr int FLUSS_DAUERMS = 1100;
static constexpr int FLUSS_MINWATT = 2;

// Umrechnung der Rohwerte
static constexpr int UM_TEMPOFFSETZEHNTELKELVIN = 2731;
static constexpr int UM_TEMPTEILER = 10;
static constexpr int UM_SPANNUNGTEILER = 100;
static constexpr int UM_STROMTEILER = 10;
static constexpr int UM_VORZEICHEN16BITGRENZE = 32767;
static constexpr int UM_VORZEICHEN16BITABZUG = 65536;

// Schwellen
static constexpr int SCHWELLE_FAULTLEVELSTOERUNGAB = 3;

// Farben (0xRRGGBB)
static constexpr unsigned FARBE_DUNKEL_SOLAR = 0xE8B44C;
static constexpr unsigned FARBE_DUNKEL_BAT = 0x5ED3A5;
static constexpr unsigned FARBE_DUNKEL_GRID = 0x8FA3BF;
static constexpr unsigned FARBE_DUNKEL_HOME = 0xF2F4F8;

static constexpr const char* ZENDURE_PFAD = "/properties/report";
static constexpr int ZENDURE_ABSTAND_S = 3;
