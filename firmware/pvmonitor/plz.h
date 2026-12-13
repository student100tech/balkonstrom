#pragma once
// Postleitzahl -> Standort: dieselbe Tabelle wie in der App (plzOrt), je
// Leitregion die ersten zwei Ziffern. Für Sonnenauf- und -untergang reicht das
// auf wenige Minuten genau. Erzeugt aus www/index.html.
struct PlzOrt { uint8_t region; float lat, lon; };
static const PlzOrt PLZ_ORTE[] = {
  {1, 51.05f, 13.74f}, {2, 51.15f, 14.43f}, {3, 51.76f, 14.33f}, {4, 51.34f, 12.37f},
  {6, 51.48f, 11.97f}, {7, 50.88f, 12.08f}, {8, 50.72f, 12.49f}, {9, 50.83f, 12.92f},
  {10, 52.52f, 13.40f}, {12, 52.46f, 13.40f}, {13, 52.56f, 13.35f}, {14, 52.40f, 13.06f},
  {15, 52.34f, 14.55f}, {16, 52.83f, 13.82f}, {17, 53.56f, 13.26f}, {18, 54.09f, 12.14f},
  {19, 53.63f, 11.41f}, {20, 53.55f, 9.99f}, {21, 53.25f, 10.41f}, {22, 53.60f, 10.00f},
  {23, 53.87f, 10.69f}, {24, 54.32f, 10.14f}, {25, 53.93f, 9.52f}, {26, 53.14f, 8.21f},
  {27, 53.54f, 8.58f}, {28, 53.08f, 8.81f}, {29, 52.63f, 10.08f}, {30, 52.37f, 9.73f},
  {31, 52.15f, 9.95f}, {32, 52.29f, 8.92f}, {33, 51.95f, 8.63f}, {34, 51.31f, 9.49f},
  {35, 50.59f, 8.68f}, {36, 50.55f, 9.68f}, {37, 51.53f, 9.93f}, {38, 52.27f, 10.52f},
  {39, 52.13f, 11.63f}, {40, 51.23f, 6.77f}, {41, 51.19f, 6.44f}, {42, 51.26f, 7.15f},
  {44, 51.51f, 7.47f}, {45, 51.46f, 7.01f}, {46, 51.50f, 6.85f}, {47, 51.43f, 6.76f},
  {48, 51.96f, 7.63f}, {49, 52.28f, 8.05f}, {50, 50.94f, 6.96f}, {51, 51.00f, 7.10f},
  {52, 50.78f, 6.08f}, {53, 50.73f, 7.10f}, {54, 49.75f, 6.64f}, {55, 50.00f, 8.27f},
  {56, 50.36f, 7.59f}, {57, 50.88f, 8.02f}, {58, 51.36f, 7.47f}, {59, 51.68f, 7.82f},
  {60, 50.11f, 8.68f}, {61, 50.23f, 8.62f}, {63, 50.08f, 8.95f}, {64, 49.87f, 8.65f},
  {65, 50.08f, 8.24f}, {66, 49.24f, 6.99f}, {67, 49.44f, 7.77f}, {68, 49.49f, 8.47f},
  {69, 49.40f, 8.69f}, {70, 48.78f, 9.18f}, {71, 48.80f, 9.00f}, {72, 48.52f, 9.06f},
  {73, 48.70f, 9.65f}, {74, 49.14f, 9.22f}, {75, 48.89f, 8.70f}, {76, 49.01f, 8.40f},
  {77, 48.47f, 7.95f}, {78, 48.06f, 8.46f}, {79, 47.99f, 7.84f}, {80, 48.14f, 11.57f},
  {81, 48.12f, 11.60f}, {82, 48.00f, 11.35f}, {83, 47.85f, 12.12f}, {84, 48.54f, 12.15f},
  {85, 48.40f, 11.74f}, {86, 48.37f, 10.90f}, {87, 47.73f, 10.31f}, {88, 47.78f, 9.61f},
  {89, 48.40f, 9.99f}, {90, 49.45f, 11.08f}, {91, 49.44f, 10.90f}, {92, 49.44f, 11.86f},
  {93, 49.02f, 12.10f}, {94, 48.57f, 13.44f}, {95, 49.95f, 11.58f}, {96, 49.89f, 10.89f},
  {97, 49.79f, 9.95f}, {98, 50.61f, 10.69f}, {99, 50.98f, 11.03f}
};
// Österreich und Schweiz: vierstellige PLZ, die erste Ziffer ist die Region.
// Je Region die Hauptstadt – für die Sonnenzeiten genau genug.
struct PlzRegion { float lat, lon; };
static const PlzRegion PLZ_AT[10] = {
  {0, 0}, {48.21f, 16.37f} /*1 Wien*/, {48.00f, 16.23f} /*2 NÖ Süd*/, {48.20f, 15.62f} /*3 St. Pölten*/,
  {48.31f, 14.29f} /*4 Linz*/, {47.80f, 13.04f} /*5 Salzburg*/, {47.27f, 11.39f} /*6 Innsbruck*/,
  {47.85f, 16.52f} /*7 Eisenstadt*/, {47.07f, 15.44f} /*8 Graz*/, {46.62f, 14.31f} /*9 Klagenfurt*/};
static const PlzRegion PLZ_CH[10] = {
  {0, 0}, {46.40f, 6.50f} /*1 Genf, Lausanne*/, {46.99f, 6.93f} /*2 Neuenburg*/, {46.95f, 7.45f} /*3 Bern*/,
  {47.56f, 7.59f} /*4 Basel*/, {47.39f, 8.04f} /*5 Aarau*/, {47.05f, 8.31f} /*6 Luzern*/,
  {46.85f, 9.53f} /*7 Chur*/, {47.37f, 8.54f} /*8 Zürich*/, {47.42f, 9.37f} /*9 St. Gallen*/};
// Niederlande: Postcode 1234 AB, die erste Ziffer ist die Region (die Buchstaben
// werden nicht gebraucht). Je Region eine größere Stadt – für die Sonnenzeiten genug.
static const PlzRegion PLZ_NL[10] = {
  {0, 0}, {52.37f, 4.90f} /*1 Amsterdam*/, {52.08f, 4.30f} /*2 Den Haag*/, {51.95f, 4.75f} /*3 Rotterdam, Utrecht*/,
  {51.55f, 4.30f} /*4 Zeeland, Breda*/, {51.44f, 5.47f} /*5 Eindhoven*/, {51.00f, 5.85f} /*6 Limburg*/,
  {52.25f, 6.50f} /*7 Overijssel*/, {52.85f, 5.90f} /*8 Zwolle, Friesland*/, {53.22f, 6.57f} /*9 Groningen*/};
// Frankreich: fünfstellig, die ersten zwei Ziffern sind das Département (20 = Korsika).
// Je Département die Präfektur – für die Sonnenzeiten genau genug.
static const PlzOrt PLZ_FR[] = {
  {1, 46.21f, 5.23f}, {2, 49.56f, 3.62f}, {3, 46.57f, 3.33f}, {4, 44.09f, 6.24f},
  {5, 44.56f, 6.08f}, {6, 43.70f, 7.27f}, {7, 44.74f, 4.60f}, {8, 49.77f, 4.72f},
  {9, 42.97f, 1.61f}, {10, 48.30f, 4.08f}, {11, 43.21f, 2.35f}, {12, 44.35f, 2.57f},
  {13, 43.30f, 5.37f}, {14, 49.18f, -0.37f}, {15, 44.93f, 2.44f}, {16, 45.65f, 0.16f},
  {17, 46.16f, -1.15f}, {18, 47.08f, 2.40f}, {19, 45.27f, 1.77f}, {20, 41.93f, 8.74f},
  {21, 47.32f, 5.04f}, {22, 48.51f, -2.77f}, {23, 46.17f, 1.87f}, {24, 45.18f, 0.72f},
  {25, 47.24f, 6.02f}, {26, 44.93f, 4.89f}, {27, 49.02f, 1.15f}, {28, 48.45f, 1.49f},
  {29, 48.00f, -4.10f}, {30, 43.84f, 4.36f}, {31, 43.60f, 1.44f}, {32, 43.65f, 0.59f},
  {33, 44.84f, -0.58f}, {34, 43.61f, 3.88f}, {35, 48.11f, -1.68f}, {36, 46.81f, 1.69f},
  {37, 47.39f, 0.69f}, {38, 45.19f, 5.72f}, {39, 46.67f, 5.55f}, {40, 43.89f, -0.50f},
  {41, 47.59f, 1.33f}, {42, 45.44f, 4.39f}, {43, 45.04f, 3.88f}, {44, 47.22f, -1.55f},
  {45, 47.90f, 1.90f}, {46, 44.45f, 1.44f}, {47, 44.20f, 0.62f}, {48, 44.52f, 3.50f},
  {49, 47.47f, -0.55f}, {50, 49.12f, -1.09f}, {51, 48.96f, 4.36f}, {52, 48.11f, 5.14f},
  {53, 48.07f, -0.77f}, {54, 48.69f, 6.18f}, {55, 48.77f, 5.16f}, {56, 47.66f, -2.76f},
  {57, 49.12f, 6.18f}, {58, 46.99f, 3.16f}, {59, 50.63f, 3.06f}, {60, 49.43f, 2.08f},
  {61, 48.43f, 0.09f}, {62, 50.29f, 2.78f}, {63, 45.78f, 3.09f}, {64, 43.30f, -0.37f},
  {65, 43.23f, 0.08f}, {66, 42.70f, 2.90f}, {67, 48.57f, 7.75f}, {68, 48.08f, 7.36f},
  {69, 45.76f, 4.84f}, {70, 47.62f, 6.15f}, {71, 46.31f, 4.83f}, {72, 48.00f, 0.20f},
  {73, 45.57f, 5.92f}, {74, 45.90f, 6.13f}, {75, 48.86f, 2.35f}, {76, 49.44f, 1.10f},
  {77, 48.54f, 2.66f}, {78, 48.80f, 2.13f}, {79, 46.32f, -0.46f}, {80, 49.89f, 2.30f},
  {81, 43.93f, 2.15f}, {82, 44.02f, 1.35f}, {83, 43.12f, 5.93f}, {84, 43.95f, 4.81f},
  {85, 46.67f, -1.43f}, {86, 46.58f, 0.34f}, {87, 45.83f, 1.26f}, {88, 48.17f, 6.45f},
  {89, 47.80f, 3.57f}, {90, 47.64f, 6.86f}, {91, 48.63f, 2.44f}, {92, 48.89f, 2.21f},
  {93, 48.91f, 2.44f}, {94, 48.79f, 2.46f}, {95, 49.04f, 2.08f}
};
// Belgien: vierstellig, erste Ziffer = Region (35xx–39xx Limburg, 66xx–69xx Provinz Luxemburg).
static const PlzRegion PLZ_BE[10] = {
  {0, 0}, {50.85f, 4.35f} /*1 Brüssel*/, {51.22f, 4.40f} /*2 Antwerpen*/, {50.88f, 4.70f} /*3 Leuven*/, {50.63f, 5.57f} /*4 Lüttich*/, {50.47f, 4.87f} /*5 Namur*/, {50.41f, 4.44f} /*6 Charleroi*/, {50.45f, 3.95f} /*7 Mons*/, {51.21f, 3.22f} /*8 Brügge*/, {51.05f, 3.72f} /*9 Gent*/};
// Spanien: fünfstellig, die ersten zwei Ziffern sind die Provinz (01–52, 35/38 Kanaren, 51/52 Ceuta/Melilla).
// Je Provinz die Hauptstadt (13.12.).
static const PlzOrt PLZ_ES[] = {
  {1, 42.85f, -2.67f}, {2, 38.99f, -1.86f}, {3, 38.35f, -0.48f}, {4, 36.84f, -2.46f}, {5, 40.66f, -4.70f},
  {6, 38.88f, -6.97f}, {7, 39.57f, 2.65f}, {8, 41.39f, 2.17f}, {9, 42.34f, -3.70f}, {10, 39.47f, -6.37f},
  {11, 36.53f, -6.29f}, {12, 39.99f, -0.05f}, {13, 38.99f, -3.93f}, {14, 37.89f, -4.78f},
  {15, 43.36f, -8.41f}, {16, 40.07f, -2.13f}, {17, 41.98f, 2.82f}, {18, 37.18f, -3.60f},
  {19, 40.63f, -3.17f}, {20, 43.32f, -1.98f}, {21, 37.26f, -6.95f}, {22, 42.14f, -0.41f},
  {23, 37.78f, -3.79f}, {24, 42.60f, -5.57f}, {25, 41.62f, 0.62f}, {26, 42.47f, -2.45f},
  {27, 43.01f, -7.56f}, {28, 40.42f, -3.70f}, {29, 36.72f, -4.42f}, {30, 37.99f, -1.13f},
  {31, 42.81f, -1.64f}, {32, 42.34f, -7.86f}, {33, 43.36f, -5.85f}, {34, 42.01f, -4.53f},
  {35, 28.12f, -15.43f}, {36, 42.43f, -8.64f}, {37, 40.97f, -5.66f}, {38, 28.46f, -16.25f},
  {39, 43.46f, -3.80f}, {40, 40.95f, -4.12f}, {41, 37.39f, -5.98f}, {42, 41.76f, -2.46f},
  {43, 41.12f, 1.25f}, {44, 40.34f, -1.11f}, {45, 39.86f, -4.02f}, {46, 39.47f, -0.38f},
  {47, 41.65f, -4.72f}, {48, 43.26f, -2.93f}, {49, 41.50f, -5.75f}, {50, 41.65f, -0.89f},
  {51, 35.89f, -5.32f}, {52, 35.29f, -2.94f}
};
// land: 0 Deutschland, 1 Österreich, 2 Schweiz, 3 Niederlande, 4 Frankreich, 5 Belgien, 6 Spanien (Index der Länderliste)
static bool plzOrt(const char *plz, int land, float &lat, float &lon) {
  if (!plz || plz[0] < '0' || plz[0] > '9') return false;
  if (land == 1 || land == 2 || land == 3 || land == 5) {
    int d = plz[0] - '0'; if (!d) return false;
    const PlzRegion &o = (land == 1 ? PLZ_AT : land == 2 ? PLZ_CH : land == 3 ? PLZ_NL : PLZ_BE)[d];
    lat = o.lat; lon = o.lon;
    if (land == 2 && d == 6 && plz[1] >= '5' && plz[1] <= '9') { lat = 46.19f; lon = 9.02f; }   // 65xx–69xx Tessin
    if (land == 3 && d == 6 && plz[1] >= '5' && plz[1] <= '9') { lat = 51.90f; lon = 5.90f; }   // 65xx–69xx Arnhem, Nijmegen
    if (land == 5 && d == 3 && plz[1] >= '5' && plz[1] <= '9') { lat = 50.93f; lon = 5.34f; }   // 35xx–39xx Hasselt (Limburg)
    if (land == 5 && d == 6 && plz[1] >= '6' && plz[1] <= '9') { lat = 49.90f; lon = 5.50f; }   // 66xx–69xx Provinz Luxemburg
    return true;
  }
  if (plz[1] < '0' || plz[1] > '9') return false;
  int r = (plz[0] - '0') * 10 + (plz[1] - '0');
  if (land == 4) { for (const PlzOrt &o : PLZ_FR) if (o.region == r) { lat = o.lat; lon = o.lon; return true; } return false; }
  if (land == 6) { for (const PlzOrt &o : PLZ_ES) if (o.region == r) { lat = o.lat; lon = o.lon; return true; } return false; }
  for (const PlzOrt &o : PLZ_ORTE) if (o.region == r) { lat = o.lat; lon = o.lon; return true; }
  return false;
}
