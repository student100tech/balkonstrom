#pragma once
// Alle Texte des Monitors: Deutsch, Russisch, Englisch, Französisch, Spanisch (Index = sprache). Wo die App denselben Begriff
// hat, steht hier derselbe Wortlaut wie in www/index.html.

enum Txt {
  T_SOLAR, T_NETZ, T_NETZ_AKKU, T_INS_HAUS, T_AKKU, T_AKKU_RUHT, T_AKKU_LAEDT, T_AKKU_ENTLAEDT, T_NOCH_HM,
  T_NOCH_M, T_VOLL_HM, T_VOLL_M, T_GESPEICHERT_FMT, T_OFFGRID, T_AUS, T_AN, T_BEREIT, T_KWH, T_ZUSTAND,
  T_GESPEICHERT, T_PACKSPANNUNG, T_AKKUSTROM, T_ENTLADEN_BIS, T_ZELLEN, T_IN_REIHE, T_HOECHSTE, T_NIEDRIGSTE,
  T_SPREIZUNG, T_TEMPERATUR, T_WECHSELRICHTER, T_LUEFTER, T_STUFE, T_HEIZUNG, T_MODUS, T_MODUS_NETZ,
  T_MODUS_HAUS, T_AUSGANGSLIMIT, T_WLAN, T_VERLUST, T_HEUTE, T_AUS_NETZ, T_VERLAUF_WARTET, T_EINSTELLUNGEN,
  T_SPEICHER, T_MODULLEISTUNG, T_KAPAZITAET, T_SPRACHE, T_HELL_NACHT, T_HELL_FMT, T_ZEITZONE, T_WLAN_WAEHLEN,
  T_SCHRITT, T_NETZE_GEFUNDEN, T_SUCHE_NETZE, T_WEITERE, T_NAME_EINTIPPEN, T_NUR24, T_NEU_SUCHEN, T_OFFEN,
  T_PASSWORT, T_NETZNAME, T_ZEICHEN_ZEIGEN, T_ZEICHEN_N, T_VERBINDEN, T_WEITER, T_LEERTASTE, T_UEBERNEHMEN,
  T_VERBINDE, T_VERB_FEHLER, T_ZURUECK, T_NOCHMAL, T_SPEICHER_SUCHEN, T_SUCHE_GERAETE, T_N_GEFUNDEN,
  T_KEIN_GERAET, T_IP_EINTIPPEN, T_IP_ADRESSE, T_KEINE_DATEN, T_WARTE, T_MP_PV, T_FIRMWARE, T_INSTALLIERT,
  T_VERFUEGBAR, T_AKTUELL, T_PRUEFE, T_JETZT_PRUEFEN, T_INSTALLIEREN, T_UPD_HINWEIS, T_LADE, T_NEUSTART,
  T_UPD_PILLE, T_UPD_FEHLER, T_NICHT_GEPRUEFT, T_SUCHZAHLEN, T_OFFLINE, T_STAND, T_WARTE_KURZ, T_TAB_FLUSS,
  T_TAB_VERLAUF, T_DEV_ERR, T_DEV_COLD, T_DEV_HEAT, T_DEV_DERATE, T_AKKU_KALIB, T_PLZ, T_PLZ_KURZ, T_AKKU_WH,
  T_GRENZEN, T_LADEN_BIS, T_MAX_LADEN, T_MAX_ABGABE, T_HAUS, T_AKKU_KURZ, T_PV_ERTRAG, T_EIGENVERBRAUCH,
  T_EINSPEISUNG, T_GEPRUEFT, T_NETZBEZUG, T_GESTERN, T_WT_MO, T_WT_DI, T_WT_MI, T_WT_DO, T_WT_FR, T_WT_SA,
  T_WT_SO, T_ZAEHLER, T_KEIN_SPEICHER, T_KEIN_WLAN, T_ZAEHLER_NAME, T_ZAEHLER_SUCHEN, T_SPAETER, T_PLZ_4,
  T_PLZ_5, T_ZURUECKSETZEN, T_RS_VERLAUF, T_RS_VERLAUF_TXT, T_RS_ALLES, T_RS_ALLES_TXT, T_RS_SICHER, T_KEINE,
  T_KEINE_STUFE1, T_JA, T_DANKE_T, T_DANKE_1, T_DANKE_2, T_SCHLIESSEN, T_DREHEN, T_START_T, T_START_INFO,
  T_ANLAGE_T, T_ANLAGE_INFO, T_FERTIG, T_GLEICH_WEITER, T_NEU_SEIT, T_UND_WEITERE, T_WAS_NEU, T_ZAEHLER_WAHL, T_ZAEHLER_FEHLT,
  T_SPEICHER_FEHLT, T_N_SPEICHER, T_N_VON_M, T_WAHL_ALLE, T_GESAMT, T_N_MODULE, T_MODUL_N, T_LADESTAND, T_LEISTUNG, T_KEINE_STOERUNG, T_LADEBEREICH, T_LAEDT_W, T_ENTLAEDT_W, T_RUHT, T_ZULETZT_VOLL, T_VOR_TAGEN, T_KAPAZITAET_AKKU, T_AKKU_VOLL, T_HINWEIS,
  T_KEIN_PV, T_SOLAR_WEG, T_SH_T, T_SH_N, T_SH_FRAGE, T_SH_ANT, T_SPEIST, T_SH_OHNE, T_SH_ZEILE, T_SH_GEWAEHLT,
  T_ANZ
};

static const char *const TEXTE[5][T_ANZ] = {
  { // Deutsch
    "Solar", "Netz", "Netz → Akku", "Ins Haus", "Akku", "Akku ruht", "Akku lädt", "Akku entlädt", "noch %d h %d min",
    "noch %d min", "voll in %d h %d min", "voll in %d min", "%s kWh gespeichert", "Off-Grid", "aus", "an", "bereit",
    "kWh", "Zustand", "Gespeichert", "Spannung", "Strom", "Entladen bis", "Zellen", "%d in Reihe", "Höchste",
    "Niedrigste", "Spreizung", "Temperatur", "Wechselrichter", "Lüfter", "Stufe %d", "Heizung", "Modus",
    "Laden aus Netz", "Abgabe ins Haus", "Ausgangslimit", "WLAN", "Verlust im Gerät", "Heute", "Netzbezug",
    "Der Verlauf beginnt, sobald Daten und Uhrzeit da sind.", "Einstellungen", "Speicher",
    "Modulleistung je Eingang", "Akku-Kapazität [Wh]", "Sprache", "Helligkeit nachts", "%d %% ab 22:30", "Land",
    "WLAN wählen", "Schritt %d von 5", "%d Netze gefunden", "Suche Netze …", "Weitere anzeigen", "Name eintippen",
    "Nur 2,4 GHz — der Monitor kann kein 5 GHz", "Neu suchen", "offen", "Passwort", "Netzname", "Zeichen zeigen",
    "%d Zeichen", "Verbinden", "Weiter", "Deutsch", "Übernehmen", "Verbinde mit %s …",
    "Verbindung fehlgeschlagen. Bitte das Passwort prüfen.", "Zurück", "Nochmal", "Geräte suchen", "Suche im WLAN …",
    "%d gefunden", "Kein Speicher gefunden. Ist er im selben WLAN?", "IP eintippen", "IP-Adresse", "keine Daten",
    "Warte auf Daten …", "PV%d [Wp]", "Firmware", "Installiert", "Verfügbar", "Keine neuere Firmware",
    "Prüfe GitHub …", "Jetzt prüfen", "Installieren",
    "WLAN, Speicher und Verlauf bleiben erhalten. Der Monitor startet danach neu.", "Lade %s … %d %%",
    "Fertig – Neustart …", "Update %s", "Update fehlgeschlagen", "noch nicht geprüft",
    "mDNS: %d · Port 80: %d · Antwort: %d", "Offline", "Stand", "warte …", "Fluss", "Verlauf", "Störung",
    "Akku kalt", "Akku heizt", "gedrosselt", "Akku kalibriert", "Postleitzahl", "PLZ", "Akku [Wh]", "Grenzen",
    "Laden bis", "Max. Laden", "Max. Abgabe", "Haus", "Akku", "PV-Ertrag", "Eigenverbrauch", "Einspeisung",
    "Geprüft %02d:%02d:%02d", "Netzbezug", "Gestern", "Mo", "Di", "Mi", "Do", "Fr", "Sa", "So", "Zähler",
    "Noch kein Speicher", "Noch kein WLAN", "Smart Meter", "Zähler suchen", "Später", "4-stellig", "5-stellig",
    "Zurücksetzen", "Verlauf löschen", "Die gespeicherte Woche wird gelöscht. WLAN und Einstellungen bleiben.",
    "Alles zurücksetzen",
    "WLAN, Speicher, Einstellungen und Verlauf werden gelöscht, danach Neustart wie beim ersten Einschalten.",
    "Nochmal tippen zum Bestätigen", "keine", "keine (Stufe 1)", "ja", "Gefällt dir der PV-Monitor?",
    "Mit der Handykamera scannen –", "freiwillig unterstützen über Ko-fi.", "Schließen",
    "Bild um 90° drehen (Ständer / Halterung)", "Sprache und Land",
    "Das Land bestimmt die PLZ – daraus folgen Sonnenauf- und -untergang.", "Meine Anlage",
    "Leistung der Module je Eingang und Akku-Größe – für eine genaue Anzeige.", "Fertig",
    "Gefunden – es geht gleich weiter …", "Neu seit %s", "… und %d weitere", "Was ist neu? (%d Updates)",
    "Mehrere Smart Meter: den am Netzanschluss antippen", "Smart Meter nicht gefunden", "Speicher nicht gefunden",
    "%d Speicher", "%d von %d", "Alles antippen, was zu deiner Anlage gehört", "Gesamt", "%d Akkus", "Akku %d von %d", "Ladestand", "Leistung", "keine Störung", "Ladebereich", "lädt %s", "entlädt %s", "ruht", "Zuletzt voll", "vor %d Tagen", "Kapazität", "Akku voll", "Hinweis",
    "Kein Solareingang", "Wird nicht angezeigt",
    "Solar über Shelly?", "%d Shellys mit Messung", "Hängt an einem davon eine Solaranlage?", "Dann antippen. Sonst einfach weiter.", "speist ein", "Weiter ohne Shelly", "Solar über Shelly", "%d gewählt",
  },
  { // Русский
    "Солнце", "Сеть", "Сеть → АКБ", "В дом", "Аккумулятор", "АКБ в покое", "АКБ заряжается", "АКБ разряжается",
    "ещё %d ч %d мин", "ещё %d мин", "полный через %d ч %d мин", "полный через %d мин", "накоплено %s кВт·ч",
    "Розетка", "выкл.", "вкл.", "готова", "кВт·ч", "Состояние", "Накоплено", "Напряжение", "Ток",
    "Разряжать до", "Ячейки", "%d посл.", "Максимальная", "Минимальная", "Разброс", "Температура", "Инвертор",
    "Вентилятор", "ступень %d", "Подогрев", "Режим", "Зарядка от сети", "Выдача в дом", "Лимит выдачи", "Wi-Fi",
    "Потери в устройстве", "Сегодня", "Из сети", "Журнал начнётся, когда будут данные и время.", "Настройки",
    "Накопитель", "Мощность модулей на вход", "Ёмкость АКБ [Вт·ч]", "Язык", "Яркость ночью", "%d %% с 22:30",
    "Страна", "Выбор Wi-Fi", "Шаг %d из 5", "Найдено сетей: %d", "Поиск сетей …", "Показать ещё", "Ввести имя",
    "Только 2,4 ГГц — монитор не работает с 5 ГГц", "Искать снова", "открытая", "Пароль", "Имя сети",
    "Показать символы", "Символов: %d", "Подключить", "Далее", "Пробел", "Применить", "Подключение к %s …",
    "Не удалось подключиться. Проверьте пароль.", "Назад", "Ещё раз", "Поиск устройств", "Поиск в сети …",
    "Найдено: %d", "Накопитель не найден. Он в той же сети?", "Ввести IP", "IP-адрес", "нет данных",
    "Ожидание данных …", "PV%d [Вт]", "Прошивка", "Установлена", "Доступна", "Новее нет", "Проверка GitHub …",
    "Проверить", "Установить", "Wi-Fi, накопитель и журнал сохранятся. Затем монитор перезапустится.",
    "Загрузка %s … %d %%", "Готово — перезапуск …", "Обновление %s", "Ошибка обновления", "ещё не проверено",
    "mDNS: %d · порт 80: %d · ответ: %d", "Не в сети", "Обновлено", "ожидание …", "Поток", "Журнал", "Неисправность",
    "АКБ холодный", "Подогрев АКБ", "Мощность снижена", "АКБ калибруется", "Почтовый индекс", "Индекс", "АКБ [Вт·ч]",
    "Пределы", "Заряжать до", "Макс. заряд", "Макс. выдача", "Дом", "АКБ", "Выработка", "Потребление", "В сеть",
    "Проверено %02d:%02d:%02d", "Из сети", "Вчера", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс", "Счётчик",
    "Накопитель не выбран", "WLAN не выбран", "Smart Meter", "Найти счётчик", "Позже", "4 цифры", "5 цифр", "Сброс",
    "Удалить историю", "Сохранённая неделя будет удалена. WLAN и настройки останутся.", "Сбросить всё",
    "WLAN, накопитель, настройки и история будут удалены, затем перезапуск как при первом включении.",
    "Нажмите ещё раз для подтверждения", "нет", "нет (ур. 1)", "да", "Нравится PV-Monitor?",
    "Отсканируйте камерой телефона –", "добровольная поддержка через Ko-fi.", "Закрыть",
    "Повернуть на 90° (подставка / держатель)", "Язык и страна",
    "Страна задаёт индекс – по нему считаются восход и закат.", "Моя установка",
    "Мощность панелей на каждый вход и ёмкость АКБ – для точной индикации.", "Готово",
    "Найдено – сейчас продолжим …", "Новое после %s", "… и ещё %d", "Что нового? (обновлений: %d)",
    "Несколько счётчиков: нажмите тот, что на вводе", "Умный счётчик не найден", "Накопитель не найден",
    "%d накопителя", "%d из %d", "Отметьте всё, что относится к вашей системе", "Всего", "АКБ: %d", "АКБ %d из %d", "Заряд", "Мощность", "неисправностей нет", "Диапазон", "заряд %s", "разряд %s", "в покое", "Полный заряд", "%d дн. назад", "Ёмкость", "АКБ заряжен", "Инфо",
    "Нет входа для панелей", "Не показывается",
    "Солнце через Shelly?", "Shelly с измерением: %d", "К одному из них подключены панели?", "Нажмите на него. Если нет – просто дальше.", "отдаёт энергию", "Дальше без Shelly", "Солнце через Shelly", "выбрано: %d",
  },
  { // English
    "Solar", "Grid", "Grid → battery", "To home", "Battery", "Battery idle", "Battery charging",
    "Battery discharging", "%d h %d min left", "%d min left", "full in %d h %d min", "full in %d min",
    "%s kWh stored", "Off-grid", "off", "on", "ready", "kWh", "Status", "Stored", "Voltage", "Current",
    "Discharge to", "Cells", "%d in series", "Highest", "Lowest", "Spread", "Temperature", "Inverter", "Fan",
    "Level %d", "Heating", "Mode", "Charging from grid", "Output to home", "Output limit", "Wi-Fi", "Loss in device",
    "Today", "From grid", "History starts as soon as data and time are available.", "Settings", "Battery",
    "Module power per input", "Battery capacity [Wh]", "Language", "Brightness at night", "%d %% from 22:30",
    "Country", "Choose Wi-Fi", "Step %d of 5", "%d networks found", "Searching networks …", "Show more", "Type name",
    "2.4 GHz only — the monitor cannot use 5 GHz", "Search again", "open", "Password", "Network name",
    "Show characters", "%d characters", "Connect", "Next", "English", "Apply", "Connecting to %s …",
    "Connection failed. Please check the password.", "Back", "Try again", "Find devices", "Searching Wi-Fi …",
    "%d found", "No battery found. Is it on the same Wi-Fi?", "Enter IP", "IP address", "no data",
    "Waiting for data …", "PV%d [Wp]", "Firmware", "Installed", "Available", "No newer firmware",
    "Checking GitHub …", "Check now", "Install",
    "Wi-Fi, battery and history are kept. The monitor restarts afterwards.", "Loading %s … %d %%",
    "Done – restarting …", "Update %s", "Update failed", "not checked yet", "mDNS: %d · port 80: %d · reply: %d",
    "Offline", "Updated", "waiting …", "Flow", "History", "Fault", "Battery cold", "Battery heating", "throttled",
    "Battery calibrating", "Postcode", "Postcode", "Battery [Wh]", "Limits", "Charge to", "Max. charge",
    "Max. output", "Home", "Battery", "PV yield", "Self-use", "Feed-in", "Checked %02d:%02d:%02d", "Grid import",
    "Yesterday", "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su", "Meter", "No battery yet", "No Wi-Fi yet", "Smart meter",
    "Find meter", "Later", "4 digits", "5 digits", "Reset", "Clear history",
    "The stored week is deleted. Wi-Fi and settings are kept.", "Reset everything",
    "Wi-Fi, battery, settings and history are deleted, then restart as on first power-up.", "Tap again to confirm",
    "none", "none (level 1)", "yes", "Enjoying your PV-Monitor?", "Scan with your phone camera –",
    "support it voluntarily via Ko-fi.", "Close", "Rotate 90° (stand / holder)", "Language and country",
    "The country sets the postcode – used for sunrise and sunset.", "My system",
    "Panel power per input and battery size – for an accurate display.", "Done", "Found – continuing in a moment …",
    "New since %s", "… and %d more", "What's new? (%d updates)", "Several smart meters: tap the one at the grid connection", "Smart meter not found", "Storage not found",
    "%d batteries", "%d of %d", "Tap everything that belongs to your system", "Total", "%d packs", "Pack %d of %d", "Charge level", "Power", "no fault", "Charge range", "charging %s", "discharging %s", "idle", "Last full", "%d days ago", "Capacity", "Battery full", "Note",
    "No solar input", "Not shown",
    "Solar via Shelly?", "%d Shellys with metering", "Is a solar system connected to one of them?", "Tap it. If not, just continue.", "feeding in", "Continue without Shelly", "Solar via Shelly", "%d selected",
  },
  { // Français
    "Solaire", "Réseau", "Réseau → batterie", "Vers la maison", "Batterie", "Batterie au repos",
    "Batterie en charge", "Batterie en décharge", "encore %d h %d min", "encore %d min", "pleine dans %d h %d min",
    "pleine dans %d min", "%s kWh stockés", "Hors réseau", "arrêt", "marche", "prête", "kWh", "État", "Stocké",
    "Tension", "Courant", "Décharge jusqu'à", "Cellules", "%d en série", "Maximale", "Minimale",
    "Écart", "Température", "Onduleur", "Ventilateur", "Niveau %d", "Chauffage", "Mode", "Charge depuis le réseau",
    "Vers la maison", "Limite de sortie", "Wi-Fi", "Pertes internes", "Aujourd'hui", "Du réseau",
    "L'historique démarre dès que les données et l'heure sont disponibles.", "Réglages", "Batterie",
    "Puissance des modules par entrée", "Capacité batterie [Wh]", "Langue", "Luminosité la nuit",
    "%d %% dès 22 h 30", "Pays", "Choisir le Wi-Fi", "Étape %d sur 5", "%d réseaux trouvés", "Recherche de réseaux…",
    "Afficher plus", "Saisir le nom", "2,4 GHz uniquement : pas de 5 GHz", "Chercher à nouveau", "ouvert",
    "Mot de passe", "Nom du réseau", "Afficher les caractères", "%d caractères", "Se connecter", "Suivant",
    "Français", "Appliquer", "Connexion à %s …", "Échec de connexion. Vérifiez le mot de passe.", "Retour",
    "Réessayer", "Chercher les appareils", "Recherche Wi-Fi …", "%d trouvés",
    "Aucune batterie détectée. Même réseau Wi-Fi ?", "Saisir l'IP", "Adresse IP", "pas de données",
    "En attente des données …", "PV%d [Wc]", "Firmware", "Installé", "Disponible", "Aucun firmware plus récent",
    "Vérification sur GitHub…", "Vérifier", "Installer",
    "Wi-Fi, batterie et historique conservés. Puis redémarrage.", "Téléchargement %s… %d %%",
    "Terminé – redémarrage …", "Mise à jour %s", "Échec de la mise à jour", "pas encore vérifié",
    "mDNS : %d · port 80 : %d · réponse : %d", "Hors ligne", "Mis à jour", "En attente…", "Flux", "Historique",
    "Défaut", "Batterie froide", "Chauffage batterie", "bridé", "Batterie en étalonnage", "Code postal",
    "Code postal", "Batterie [Wh]", "Limites", "Charge jusqu'à", "Charge max.", "Sortie max.", "Maison", "Batterie",
    "Production PV", "Autoconso.", "Injection", "Vérifié %02d:%02d:%02d", "Soutirage réseau", "Hier", "Lu", "Ma",
    "Me", "Je", "Ve", "Sa", "Di", "Compteur", "Pas encore de batterie", "Pas encore de Wi-Fi",
    "Compteur intelligent", "Chercher un compteur", "Plus tard", "4 chiffres", "5 chiffres", "Réinitialiser",
    "Effacer l'historique", "La semaine enregistrée est effacée. Wi-Fi et réglages sont conservés.",
    "Tout réinitialiser", "Wi-Fi, batterie, réglages et historique effacés. Redémarrage initial.",
    "Touchez à nouveau pour confirmer", "aucune", "aucune (niveau 1)", "oui", "Le PV-Monitor vous plaît ?",
    "Scannez avec l'appareil photo –", "soutenez-le si vous le souhaitez via Ko-fi.", "Fermer",
    "Pivoter de 90° (support / fixation)", "Langue et pays",
    "Le pays détermine le format du code postal et les heures du soleil.", "Mon installation",
    "Puissance PV par entrée et capacité batterie : affichage précis.", "Terminé",
    "Trouvé – on continue dans un instant …", "Nouveau depuis %s", "… et %d de plus",
    "Quoi de neuf ? (%d mises à jour)", "Plusieurs compteurs : touchez celui du raccordement", "Compteur non trouvé", "Batterie non trouvée",
    "%d batteries", "%d sur %d", "Touchez tout ce qui fait partie de l’installation", "Total", "%d packs", "Pack %d sur %d", "Charge", "Puissance", "aucun défaut", "Plage de charge", "charge %s", "décharge %s", "au repos", "Pleine charge", "il y a %d j", "Capacité", "Batterie pleine", "Info",
    "Pas d'entrée solaire", "Non affiché",
    "Solaire via Shelly ?", "%d Shelly avec mesure", "Une installation solaire est-elle raccordée ?", "Touchez le bon Shelly. Sinon, continuez.", "injecte", "Continuer sans Shelly", "Solaire via Shelly", "%d choisi(s)",
  },
  { // Español (13.12.)
    "Solar", "Red", "Red → batería", "A la casa", "Batería", "Batería en reposo", "Batería cargando",
    "Batería descargando", "quedan %d h %d min", "quedan %d min", "llena en %d h %d min", "llena en %d min",
    "%s kWh almacenados", "Off-grid", "apagado", "encendido", "lista", "kWh", "Estado", "Almacenado",
    "Tensión", "Corriente", "Descargar hasta", "Celdas", "%d en serie", "Máxima", "Mínima", "Diferencia",
    "Temperatura", "Inversor", "Ventilador", "Nivel %d", "Calefacción", "Modo", "Carga desde la red", "A la casa",
    "Límite de salida", "Wi-Fi", "Pérdidas internas", "Hoy", "De la red",
    "El historial empieza en cuanto haya datos y hora.", "Ajustes", "Batería", "Potencia de paneles por entrada",
    "Capacidad batería [Wh]", "Idioma", "Brillo nocturno", "%d %% desde las 22:30", "País", "Elegir Wi-Fi",
    "Paso %d de 5", "%d redes encontradas", "Buscando redes …", "Mostrar más", "Escribir nombre",
    "Solo 2,4 GHz: el monitor no usa 5 GHz", "Buscar de nuevo", "abierta", "Contraseña", "Nombre de la red",
    "Mostrar caracteres", "%d caracteres", "Conectar", "Siguiente", "Español", "Aplicar", "Conectando con %s …",
    "No se pudo conectar. Revisa la contraseña.", "Atrás", "Reintentar", "Buscar dispositivos",
    "Buscando en el Wi-Fi …", "%d encontrados", "No se encontró batería. ¿Está en el mismo Wi-Fi?", "Introducir IP",
    "Dirección IP", "sin datos", "Esperando datos …", "PV%d [Wp]", "Firmware", "Instalado", "Disponible",
    "No hay firmware más reciente", "Comprobando GitHub …", "Comprobar", "Instalar",
    "Se conservan Wi-Fi, batería e historial. Después se reinicia.", "Descargando %s … %d %%",
    "Listo – reiniciando …", "Actualizar %s", "Error al actualizar", "aún sin comprobar",
    "mDNS: %d · puerto 80: %d · respuesta: %d", "Sin conexión", "Actualizado", "esperando …", "Flujo", "Historial",
    "Fallo", "Batería fría", "Batería calentando", "limitado", "Batería calibrando", "Código postal", "C. postal",
    "Batería [Wh]", "Límites", "Cargar hasta", "Carga máx.", "Salida máx.", "Casa", "Batería", "Producción",
    "Autoconsumo", "Inyección", "Comprobado %02d:%02d:%02d", "De la red", "Ayer", "Lu", "Ma", "Mi", "Ju", "Vi", "Sá",
    "Do", "Contador", "Aún sin batería", "Aún sin Wi-Fi", "Smart Meter", "Buscar contador", "Más tarde", "4 cifras",
    "5 cifras", "Restablecer", "Borrar historial", "Se borra la semana guardada. Wi-Fi y ajustes se conservan.",
    "Restablecer todo", "Se borran Wi-Fi, batería, ajustes e historial; después arranca como la primera vez.",
    "Toca otra vez para confirmar", "ninguno", "ninguno (nivel 1)", "sí", "¿Te gusta el PV-Monitor?",
    "Escanea con la cámara del móvil –", "apóyalo si quieres a través de Ko-fi.", "Cerrar",
    "Girar 90° (soporte / base)", "Idioma y país",
    "El país define el código postal, usado para la salida y puesta del sol.", "Mi instalación",
    "Potencia por entrada y capacidad de la batería, para una vista exacta.", "Listo",
    "Encontrado – seguimos en un momento …", "Novedades desde %s", "… y %d más", "¿Qué hay de nuevo? (%d act.)",
    "Varios Smart Meter: toca el de la conexión a la red", "Smart Meter no encontrado", "Batería no encontrada",
    "%d baterías", "%d de %d", "Toca todo lo que pertenece a tu instalación", "Total", "%d packs", "Pack %d de %d", "Carga", "Potencia", "sin fallos", "Rango de carga", "carga %s", "descarga %s", "en reposo", "Carga completa", "hace %d días", "Capacidad", "Batería llena", "Aviso",
    "Sin entrada solar", "No se muestra",
    "¿Solar con Shelly?", "%d Shelly con medición", "¿Hay placas solares en alguno de ellos?", "Tócalo. Si no, continúa.", "vierte", "Continuar sin Shelly", "Solar con Shelly", "%d elegido(s)",
  }
};

static int sprache = 0;   // 0 Deutsch, 1 Русский, 2 English, 3 Français, 4 Español
static inline const char *T(int k) { return TEXTE[sprache][k]; }

// Russische Mehrzahl: 1 вход, 2-4 входа, 5+ входов (wie z_inputs_n in der App)
static const char *ruZahl(int n, const char *eins, const char *wenige, const char *viele) {
  int z = n % 100, e = n % 10;
  if (z >= 11 && z <= 14) return viele;
  return e == 1 ? eins : (e >= 2 && e <= 4) ? wenige : viele;
}

struct Zone { const char *de, *ru, *en, *tz, *fr, *es; };
// Land statt Zeitzone (Eugen, 2.12.): DE, AT und CH haben dieselbe Zeit
// (MEZ mit Sommerzeit); das Land bestimmt, wie die PLZ gelesen wird.
// Index 0 war früher „Deutschland“ – alte Einstellungen bleiben gültig,
// unbekannte Werte werden beim Laden zu Deutschland. Weitere Länder hier anhängen
// (gleiche Zeitzone), geblättert wird auf der Einstellungsseite mit ‹ ›.
static const Zone ZONEN[] = {
  {"Deutschland", "Германия", "Germany", "CET-1CEST,M3.5.0,M10.5.0/3", "Allemagne", "Alemania"},
  {"Österreich", "Австрия", "Austria", "CET-1CEST,M3.5.0,M10.5.0/3", "Autriche", "Austria"},
  {"Schweiz", "Швейцария", "Switzerland", "CET-1CEST,M3.5.0,M10.5.0/3", "Suisse", "Suiza"},
  {"Niederlande", "Нидерланды", "Netherlands", "CET-1CEST,M3.5.0,M10.5.0/3", "Pays-Bas", "Países Bajos"},   // 4 Ziffern der Postcode, Buchstaben entfallen
  {"Frankreich", "Франция", "France", "CET-1CEST,M3.5.0,M10.5.0/3", "France", "Francia"},     // 5 Ziffern, Département
  {"Belgien", "Бельгия", "Belgium", "CET-1CEST,M3.5.0,M10.5.0/3", "Belgique", "Bélgica"},       // 4 Ziffern
  {"Spanien", "Испания", "Spain", "CET-1CEST,M3.5.0,M10.5.0/3", "Espagne", "España"},     // 5 Ziffern, Provinz (13.12.)
};
static const int ZONEN_ANZ = sizeof(ZONEN) / sizeof(ZONEN[0]);
// Stellen der PLZ je Land: Deutschland, Frankreich und Spanien fünf, die übrigen vier.
static inline int plzStellen(int land) { return (land == 0 || land == 4 || land == 6) ? 5 : 4; }
// Name des Landes in der eingestellten Sprache
static inline const char *landName(const Zone &z) { return sprache == 1 ? z.ru : sprache == 2 ? z.en : sprache == 3 ? z.fr : sprache == 4 ? z.es : z.de; }
// Zeitzone: alle Länder MEZ – nur die Kanaren (Spanien, PLZ 35… und 38…) liegen eine Stunde zurück.
static inline const char *zeitzone(int land, const char *plz) {
  if (land == 6 && plz && plz[0] == '3' && (plz[1] == '5' || plz[1] == '8')) return "WET0WEST,M3.5.0/1,M10.5.0";
  return ZONEN[land].tz;
}
