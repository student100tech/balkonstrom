#pragma once
// Alle Texte des Monitors: Deutsch, Russisch, Englisch (Index = sprache). Wo die App denselben Begriff
// hat, steht hier derselbe Wortlaut wie in www/index.html.

enum Txt {
  T_ENERGIEFLUSS, T_SOLAR, T_NETZ, T_NETZ_AKKU, T_INS_HAUS, T_AKKU,
  T_AKKU_RUHT, T_AKKU_LAEDT, T_AKKU_ENTLAEDT,
  T_NOCH_HM, T_NOCH_M, T_VOLL_HM, T_VOLL_M, T_GESPEICHERT_FMT,
  T_OFFGRID, T_AUS, T_AN, T_BEREIT, T_KWH,
  T_ZUSTAND, T_GESPEICHERT, T_PACKSPANNUNG, T_AKKUSTROM, T_ENTLADEN_BIS,
  T_ZELLEN, T_IN_REIHE, T_HOECHSTE, T_NIEDRIGSTE, T_SPREIZUNG,
  T_TEMPERATUR, T_WECHSELRICHTER, T_LUEFTER, T_STUFE, T_HEIZUNG,
  T_MODUS, T_MODUS_NETZ, T_MODUS_HAUS, T_AUSGANGSLIMIT, T_WLAN, T_VERLUST,
  T_HEUTE, T_LEG_LAEDT, T_SOLAR_HEUTE, T_AUS_NETZ, T_VERLAUF_WARTET,
  T_EINSTELLUNGEN, T_SPEICHER, T_GEFUNDEN_UNTER, T_AENDERN, T_MODULLEISTUNG, T_KAPAZITAET,
  T_SPRACHE, T_HELL_NACHT, T_HELL_FMT, T_ZEITZONE,
  T_WLAN_WAEHLEN, T_SCHRITT, T_NETZE_GEFUNDEN, T_SUCHE_NETZE, T_WEITERE, T_NAME_EINTIPPEN,
  T_NUR24, T_NEU_SUCHEN, T_OFFEN,
  T_PASSWORT, T_NETZNAME, T_ZEICHEN_ZEIGEN, T_ZEICHEN_N, T_VERBINDEN, T_WEITER, T_LEERTASTE,
  T_UEBERNEHMEN, T_VERBINDE, T_VERB_FEHLER, T_ZURUECK, T_NOCHMAL,
  T_SPEICHER_SUCHEN, T_SUCHE_GERAETE, T_N_GEFUNDEN, T_KEIN_GERAET, T_IP_EINTIPPEN, T_IP_ADRESSE,
  T_KEINE_DATEN, T_WARTE, T_MP_PV, T_ANTIPPEN,
  T_FIRMWARE, T_INSTALLIERT, T_VERFUEGBAR, T_AKTUELL, T_PRUEFE, T_JETZT_PRUEFEN, T_INSTALLIEREN,
  T_UPD_HINWEIS, T_LADE, T_NEUSTART, T_UPD_PILLE, T_UPD_FEHLER, T_NICHT_GEPRUEFT, T_SUCHZAHLEN, T_OFFLINE,
  T_STAND, T_WARTE_KURZ, T_TAB_FLUSS, T_TAB_VERLAUF, T_DEV_ERR, T_DEV_COLD, T_DEV_HEAT, T_DEV_DERATE, T_AKKU_KALIB,
  T_PLZ, T_PLZ_KURZ, T_AKKU_WH, T_GRENZEN, T_LADEN_BIS, T_MAX_LADEN, T_MAX_ABGABE,
  T_HAUS, T_AKKU_KURZ, T_PV_ERTRAG, T_EIGENVERBRAUCH, T_EINSPEISUNG,
  T_GEPRUEFT, T_NETZBEZUG, T_GESTERN, T_WT_MO, T_WT_DI, T_WT_MI, T_WT_DO, T_WT_FR, T_WT_SA, T_WT_SO,
  T_ZAEHLER, T_SUCHEN_KN, T_KEIN_SPEICHER, T_KEIN_WLAN, T_KEIN_ZAEHLER, T_ZAEHLER_NAME, T_ZAEHLER_SUCHEN, T_ZAEHLER_GEFUNDEN, T_KEIN_ZAEHLER_GEF, T_SPAETER, T_PLZ_4, T_PLZ_5, T_ZURUECKSETZEN, T_RS_VERLAUF, T_RS_VERLAUF_TXT, T_RS_ALLES, T_RS_ALLES_TXT, T_RS_SICHER,
  T_KEINE, T_KEINE_STUFE1, T_JA,
  T_DANKE_T, T_DANKE_1, T_DANKE_2, T_SCHLIESSEN,
  T_DREHEN,
  T_START_T, T_START_INFO, T_ANLAGE_T, T_ANLAGE_INFO, T_FERTIG, T_GLEICH_WEITER, T_NEU_SEIT, T_UND_WEITERE, T_WAS_NEU, T_ZAEHLER_FEHLT, T_SPEICHER_FEHLT,
  T_ANZ
};

static const char *const TEXTE[3][T_ANZ] = {
  { // Deutsch
    "Energiefluss", "Solar", "Netz", "Netz \xE2\x86\x92 Akku", "Ins Haus", "Akku",
    "Akku ruht", "Akku lädt", "Akku entlädt",
    "noch %d h %d min", "noch %d min", "voll in %d h %d min", "voll in %d min", "%s kWh gespeichert",
    "Off-Grid", "aus", "an", "bereit", "kWh",
    "Zustand", "Gespeichert", "Packspannung", "Akkustrom", "Entladen bis",
    "Zellen", "%d in Reihe", "Höchste", "Niedrigste", "Spreizung",
    "Temperatur", "Wechselrichter", "Lüfter", "Stufe %d", "Heizung",
    "Modus", "Laden aus Netz", "Abgabe ins Haus", "Ausgangslimit", "WLAN", "Verlust im Gerät",
    "Heute", "Akku lädt", "Solar heute", "Aus dem Netz",
    "Der Verlauf beginnt, sobald Daten und Uhrzeit da sind.",
    "Einstellungen", "Speicher", "gefunden unter", "ändern", "Modulleistung je Eingang",
    "Akku-Kapazität [Wh]",
    "Sprache", "Helligkeit nachts", "%d %% ab 22:30", "Land",
    "WLAN wählen", "Schritt %d von 5", "%d Netze gefunden", "Suche Netze …", "Weitere anzeigen",
    "Name eintippen",
    "Nur 2,4 GHz — der Monitor kann kein 5 GHz", "Neu suchen", "offen",
    "Passwort", "Netzname", "Zeichen zeigen", "%d Zeichen", "Verbinden", "Weiter", "Deutsch",
    "Übernehmen", "Verbinde mit %s …", "Verbindung fehlgeschlagen. Bitte das Passwort prüfen.",
    "Zurück", "Nochmal",
    "Geräte suchen", "Suche im WLAN …", "%d gefunden",
    "Kein Speicher gefunden. Ist er im selben WLAN?", "IP eintippen", "IP-Adresse",
    "keine Daten", "Warte auf Daten …", "PV%d [Wp]", "antippen zum Wählen",
    "Firmware", "Installiert", "Verfügbar", "Kein neueres Build", "Prüfe GitHub …", "Jetzt prüfen",
    "Installieren",
    "WLAN, Speicher und Verlauf bleiben erhalten. Der Monitor startet danach neu.",
    "Lade Build %d … %d %%", "Fertig – Neustart …", "Update Build %d", "Update fehlgeschlagen",
    "noch nicht geprüft", "mDNS: %d · Port 80: %d · Antwort: %d", "Offline",
    "Stand", "warte …", "Fluss", "Verlauf", "Störung", "Akku kalt", "Akku heizt", "gedrosselt", "Akku kalibriert",
    "Postleitzahl", "PLZ", "Akku [Wh]", "Grenzen", "Laden bis", "Max. Laden", "Max. Abgabe",
    "Haus", "Akku", "PV-Ertrag", "Eigenverbrauch", "Einspeisung",
    "Geprüft %02d:%02d:%02d", "Netzbezug", "Gestern", "Mo", "Di", "Mi", "Do", "Fr", "Sa", "So",
    "Zähler", "suchen", "Noch kein Speicher", "Noch kein WLAN", "keiner gefunden", "Smart Meter", "Zähler suchen", "Smart Meter gefunden", "Kein Smart Meter gefunden", "Später", "4-stellig", "5-stellig", "Zurücksetzen", "Verlauf löschen", "Die gespeicherte Woche wird gelöscht. WLAN und Einstellungen bleiben.",
    "Alles zurücksetzen", "WLAN, Speicher, Einstellungen und Verlauf werden gelöscht, danach Neustart wie beim ersten Einschalten.",
    "Nochmal tippen zum Bestätigen",
    "keine", "keine (Stufe 1)", "ja",
    "Gefällt dir der PV-Monitor?", "Mit der Handykamera scannen –", "freiwillig unterstützen über Ko-fi.", "Schließen",
    "Bild um 90° drehen (Ständer / Halterung)",
    "Sprache und Land", "Das Land bestimmt die PLZ – daraus folgen Sonnenauf- und -untergang.",
    "Meine Anlage", "Leistung der Module je Eingang und Akku-Größe – für eine genaue Anzeige.", "Fertig", "Gefunden – es geht gleich weiter …", "Neu seit Build %d", "… und %d weitere", "Was ist neu? (%d Builds)", "Smart Meter nicht gefunden", "Speicher nicht gefunden"
  },
  { // Русский
    "Поток энергии", "Солнце", "Сеть", "Сеть \xE2\x86\x92 АКБ", "В дом", "Аккумулятор",
    "АКБ в покое", "АКБ заряжается", "АКБ разряжается",
    "ещё %d ч %d мин", "ещё %d мин", "полный через %d ч %d мин", "полный через %d мин",
    "накоплено %s кВт·ч",
    "Розетка", "выкл.", "вкл.", "готова", "кВт·ч",
    "Состояние", "Накоплено", "Напряжение", "Ток батареи", "Разряжать до",
    "Ячейки", "%d посл.", "Максимальная", "Минимальная", "Разброс",
    "Температура", "Инвертор", "Вентилятор", "ступень %d", "Подогрев",
    "Режим", "Зарядка от сети", "Выдача в дом", "Лимит выдачи", "Wi-Fi", "Потери в устройстве",
    "Сегодня", "Заряд АКБ", "Солнце сегодня", "Из сети",
    "Журнал начнётся, когда будут данные и время.",
    "Настройки", "Накопитель", "адрес", "изменить", "Мощность модулей на вход",
    "Ёмкость АКБ [Вт·ч]",
    "Язык", "Яркость ночью", "%d %% с 22:30", "Страна",
    "Выбор Wi-Fi", "Шаг %d из 5", "Найдено сетей: %d", "Поиск сетей …", "Показать ещё",
    "Ввести имя",
    "Только 2,4 ГГц — монитор не работает с 5 ГГц", "Искать снова", "открытая",
    "Пароль", "Имя сети", "Показать символы", "Символов: %d", "Подключить", "Далее", "Пробел",
    "Применить", "Подключение к %s …", "Не удалось подключиться. Проверьте пароль.",
    "Назад", "Ещё раз",
    "Поиск устройств", "Поиск в сети …", "Найдено: %d",
    "Накопитель не найден. Он в той же сети?", "Ввести IP", "IP-адрес",
    "нет данных", "Ожидание данных …", "PV%d [Вт]", "нажмите, чтобы выбрать",
    "Прошивка", "Установлена", "Доступна", "Новее нет", "Проверка GitHub …", "Проверить",
    "Установить",
    "Wi-Fi, накопитель и журнал сохранятся. Затем монитор перезапустится.",
    "Загрузка сборки %d … %d %%", "Готово — перезапуск …", "Обновление %d", "Ошибка обновления",
    "ещё не проверено", "mDNS: %d · порт 80: %d · ответ: %d", "Не в сети",
    "Обновлено", "ожидание …", "Поток", "Журнал", "Неисправность", "АКБ холодный", "Подогрев АКБ", "Мощность снижена", "АКБ калибруется",
    "Почтовый индекс", "Индекс", "АКБ [Вт·ч]", "Пределы", "Заряжать до", "Макс. заряд", "Макс. выдача",
    "Дом", "АКБ", "Выработка", "Потребление", "В сеть",
    "Проверено %02d:%02d:%02d", "Из сети", "Вчера", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс",
    "Счётчик", "поиск", "Накопитель не выбран", "WLAN не выбран", "не найден", "Smart Meter", "Найти счётчик", "Smart Meter найден", "Smart Meter не найден", "Позже", "4 цифры", "5 цифр", "Сброс", "Удалить историю", "Сохранённая неделя будет удалена. WLAN и настройки останутся.",
    "Сбросить всё", "WLAN, накопитель, настройки и история будут удалены, затем перезапуск как при первом включении.",
    "Нажмите ещё раз для подтверждения",
    "нет", "нет (ур. 1)", "да",
    "Нравится PV-Monitor?", "Отсканируйте камерой телефона –", "добровольная поддержка через Ko-fi.", "Закрыть",
    "Повернуть на 90° (подставка / держатель)",
    "Язык и страна", "Страна задаёт индекс – по нему считаются восход и закат.",
    "Моя установка", "Мощность панелей на каждый вход и ёмкость АКБ – для точной индикации.", "Готово", "Найдено – сейчас продолжим …", "Новое после сборки %d", "… и ещё %d", "Что нового? (сборок: %d)", "Умный счётчик не найден", "Накопитель не найден"
  },
  { // English
    "Energy flow", "Solar", "Grid", "Grid \xE2\x86\x92 battery", "To home", "Battery",
    "Battery idle", "Battery charging", "Battery discharging",
    "%d h %d min left", "%d min left", "full in %d h %d min", "full in %d min", "%s kWh stored",
    "Off-grid", "off", "on", "ready", "kWh",
    "Status", "Stored", "Pack voltage", "Battery current", "Discharge to",
    "Cells", "%d in series", "Highest", "Lowest", "Spread",
    "Temperature", "Inverter", "Fan", "Level %d", "Heating",
    "Mode", "Charging from grid", "Output to home", "Output limit", "Wi-Fi", "Loss in device",
    "Today", "Battery charging", "Solar today", "From grid",
    "History starts as soon as data and time are available.",
    "Settings", "Battery", "found at", "change", "Module power per input",
    "Battery capacity [Wh]",
    "Language", "Brightness at night", "%d %% from 22:30", "Country",
    "Choose Wi-Fi", "Step %d of 5", "%d networks found", "Searching networks …", "Show more",
    "Type name",
    "2.4 GHz only — the monitor cannot use 5 GHz", "Search again", "open",
    "Password", "Network name", "Show characters", "%d characters", "Connect", "Next", "English",
    "Apply", "Connecting to %s …", "Connection failed. Please check the password.",
    "Back", "Try again",
    "Find devices", "Searching Wi-Fi …", "%d found",
    "No battery found. Is it on the same Wi-Fi?", "Enter IP", "IP address",
    "no data", "Waiting for data …", "PV%d [Wp]", "tap to choose",
    "Firmware", "Installed", "Available", "No newer build", "Checking GitHub …", "Check now",
    "Install",
    "Wi-Fi, battery and history are kept. The monitor restarts afterwards.",
    "Loading build %d … %d %%", "Done – restarting …", "Update build %d", "Update failed",
    "not checked yet", "mDNS: %d · port 80: %d · reply: %d", "Offline",
    "Updated", "waiting …", "Flow", "History", "Fault", "Battery cold", "Battery heating", "throttled", "Battery calibrating",
    "Postcode", "Postcode", "Battery [Wh]", "Limits", "Charge to", "Max. charge", "Max. output",
    "Home", "Battery", "PV yield", "Self-consumption", "Feed-in",
    "Checked %02d:%02d:%02d", "Grid import", "Yesterday", "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su",
    "Meter", "search", "No battery yet", "No Wi-Fi yet", "none found", "Smart meter", "Find meter", "Smart meter found", "No smart meter found", "Later", "4 digits", "5 digits", "Reset", "Clear history", "The stored week is deleted. Wi-Fi and settings are kept.",
    "Reset everything", "Wi-Fi, battery, settings and history are deleted, then restart as on first power-up.",
    "Tap again to confirm",
    "none", "none (level 1)", "yes",
    "Enjoying your PV-Monitor?", "Scan with your phone camera –", "support it voluntarily via Ko-fi.", "Close",
    "Rotate 90° (stand / holder)",
    "Language and country", "The country sets the postcode – used for sunrise and sunset.",
    "My system", "Panel power per input and battery size – for an accurate display.", "Done", "Found – continuing in a moment …", "New since build %d", "… and %d more", "What's new? (%d builds)", "Smart meter not found", "Storage not found"
  }
};

static int sprache = 0;   // 0 Deutsch, 1 Русский, 2 English
static inline const char *T(int k) { return TEXTE[sprache][k]; }

// Russische Mehrzahl: 1 вход, 2-4 входа, 5+ входов (wie z_inputs_n in der App)
static const char *ruZahl(int n, const char *eins, const char *wenige, const char *viele) {
  int z = n % 100, e = n % 10;
  if (z >= 11 && z <= 14) return viele;
  return e == 1 ? eins : (e >= 2 && e <= 4) ? wenige : viele;
}

struct Zone { const char *de, *ru, *en, *tz; };
// Land statt Zeitzone (Eugen, 2.12.): DE, AT und CH haben dieselbe Zeit
// (MEZ mit Sommerzeit); das Land bestimmt, wie die PLZ gelesen wird.
// Index 0 war früher „Deutschland“ – alte Einstellungen bleiben gültig,
// unbekannte Werte werden beim Laden zu Deutschland. Weitere Länder hier anhängen
// (gleiche Zeitzone), geblättert wird auf der Einstellungsseite mit ‹ ›.
static const Zone ZONEN[] = {
  {"Deutschland", "Германия", "Germany", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Österreich", "Австрия", "Austria", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Schweiz", "Швейцария", "Switzerland", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Niederlande", "Нидерланды", "Netherlands", "CET-1CEST,M3.5.0,M10.5.0/3"},   // 4 Ziffern der Postcode, Buchstaben entfallen
};
static const int ZONEN_ANZ = sizeof(ZONEN) / sizeof(ZONEN[0]);
