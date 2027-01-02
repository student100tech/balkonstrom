# Datenschutzerklärung – PV-Monitor

*English version: [PRIVACY.md](PRIVACY.md)*

Stand: 2. Januar 2027

Diese Erklärung gilt für die Android-App **PV-Monitor** (Google Play, Paket
`de.elektroautonews.pvmonitor`, sowie die Fassung aus den GitHub-Freigaben)
und für die Firmware des PV-Monitor-Tischgeräts.

## 1. Verantwortlicher

E-Auto Maßstab – PV-Monitor
E-Mail: [eauto.massstab@gmail.com](mailto:eauto.massstab@gmail.com)

## 2. Grundsatz

PV-Monitor ist ein kostenloses Hobbyprojekt. Die App **erhebt keine
personenbezogenen Daten** und übermittelt nichts an uns. Es gibt kein
Benutzerkonto, keine Anmeldung bei uns, keine Werbung, keine Analyse- oder
Tracking-Dienste und keine Absturzberichte an Dritte.

## 3. Verbindung zu Ihrem Speicher im eigenen WLAN

Die App liest die Messwerte Ihres Stromspeichers (z. B. Zendure SolarFlow)
und gegebenenfalls Ihres Smart Meters direkt im eigenen WLAN über dessen
lokale Schnittstelle (HTTP). Zum Finden der Geräte sucht die App im lokalen
Netz (mDNS und Abfrage der Adressen im eigenen Netz). Diese Werte bleiben
auf Ihrem Handy und werden nirgendwohin gesendet. Die App liest nur, sie
verändert keine Einstellungen am Speicher.

Auf Wunsch liest die App Ihren Speicher über Ihr eigenes **Home Assistant**.
Sie melden sich dafür auf dessen Anmeldeseite an; Ihr Passwort sieht die App
nicht. Der Zugang wird nur auf Ihrem Handy gespeichert und nicht in die Cloud
gesichert. Die App liest nur Werte. Einzige Ausnahme: Ist Ihr
PV-Monitor-Display dort eingebunden, trägt sie dessen Datenquellen ein. Wählen
Sie wieder einen direkt gelesenen Speicher, löscht die App den Zugang.

## 4. Auf dem Gerät gespeicherte Einstellungen

Die App speichert ausschließlich lokal auf Ihrem Handy: die Adresse des
Speichers und des Smart Meters im WLAN, gewählte weitere Solarquellen (Name
und Adresse), selbst vergebene Gerätenamen, Modulleistung, Akkukapazität,
Sprache, Land und Postleitzahl, dazu den Verlauf der Messwerte der letzten
31 Tage, die zuletzt geladenen Börsenpreise und die Liste der Bauteil-Links. Die Postleitzahl dient nur dazu, Sonnenauf-
und -untergang zu berechnen; sie wird nicht ins Internet übertragen. Auf
Wunsch geht sie beim Flashen per USB-Kabel mit auf das Tischdisplay (siehe
Abschnitt 6). Beim
Deinstallieren der App werden diese Daten gelöscht.

## 5. Verbindungen ins Internet

Die App ruft nur öffentliche Informationen von **GitHub** ab
(`api.github.com`, `github.com`, `raw.githubusercontent.com`): beim Start die
aktuelle Liste der Bauteil-Links, die Liste der verfügbaren Firmware für das
Tischgerät und, beim Aufspielen, die Firmware-Datei selbst. Die Fassung aus
den GitHub-Freigaben prüft dort außerdem, ob eine neue App-Version vorliegt.
Dabei verarbeitet GitHub, Inc. technisch bedingt Ihre IP-Adresse; es werden
keine weiteren Daten mitgeschickt. Datenschutzhinweise von GitHub:
<https://docs.github.com/de/site-policy/privacy-policies/github-general-privacy-statement>

Die Fassung aus **Google Play** (ab Version 3.13) fragt beim Start und auf
Knopfdruck den Play Store auf Ihrem Gerät, ob eine neue App-Version vorliegt.
Dabei verarbeitet Google laut eigener Angabe Gerätemetadaten, die App-Version
und die installierten Module, um das Update und seine Größe zu bestimmen. Wir
erhalten davon nichts. Datenschutzerklärung von Google:
<https://policies.google.com/privacy>

Auf Wunsch zeigt die App den **Börsenstrompreis** (ab Version 3.26). Nur wenn
Sie ihn mit einem Tipp auf den Netzkreis einschalten, ruft die App die Preise
für heute und ab dem Nachmittag die für morgen bei Energy-Charts ab
(`api.energy-charts.info`, Fraunhofer ISE) und speichert sie auf Ihrem Gerät;
ein weiterer Tipp schaltet ihn wieder aus. Antwortet Energy-Charts nicht, fragt
die App (ab Version 3.28) stattdessen SMARD (`www.smard.de`, Bundesnetzagentur).
Übertragen werden nur das Datum und die Preiszone Ihres Landes, dazu technisch
bedingt Ihre IP-Adresse, aber keine Werte Ihrer Anlage. Datenschutzhinweise:
<https://energy-charts.info/data-protection.html> und
<https://www.smard.de/home/datenschutz>. Für den PV-Monitor (das Display) gilt ab
Firmware 2026-12-31 dasselbe: Er ruft die Preise nur nach dem Einschalten und
direkt bei diesen beiden Stellen ab.

## 6. USB-Zugriff

Zum Aufspielen der Firmware greift die App auf ein per USB angeschlossenes
Board zu – nur nach Ihrer Zustimmung im Android-Dialog und nur für diesen
Vorgang. Ist „Einstellungen aus dieser App mitflashen“ angehakt, schreibt die
App dabei die in Abschnitt 4 genannten Einstellungen (ohne WLAN-Zugang und Verlauf) über
das USB-Kabel auf das Board. Sie gehen nicht ins Internet.

## 7. Teilen von Berichten

Diagnose- und Rohberichte verlassen das Handy nur, wenn Sie selbst auf
„Teilen“, „Kopieren“ oder „Per E-Mail an den Entwickler“ tippen. Der Knopf für
die E-Mail öffnet nur Ihr Mailprogramm mit dem fertigen Text; abgeschickt wird
er erst durch Sie. Schreiben Sie uns, erhalten wir den Bericht, Ihre
E-Mail-Adresse und alles, was Sie dazuschreiben, und nutzen es nur, um Ihnen zu
antworten und die App zu verbessern. Auf Wunsch löschen wir es. Geräte-Nummern
und Adressen sind in den Berichten gekürzt.

## 8. Externe Links

Die App enthält Links, die sich in Ihrem Browser oder der jeweiligen App
öffnen; dort gelten die Datenschutzbestimmungen des jeweiligen Anbieters:

- Bauteile bei AliExpress (Display-Board, Halterung) – mit * als
  Affiliate-Link gekennzeichnet. Bei einem Kauf erhalten wir unter Umständen
  eine Provision; für Sie ändert sich am Preis nichts.
- USB-Adapter bei Amazon – ebenfalls mit * gekennzeichnet: Als Amazon-Partner
  verdienen wir an qualifizierten Verkäufen.
- 3D-Druckvorlage bei MakerWorld, Video bei YouTube, Unterstützung über Ko-fi
  und die Bewertung bei Google Play – ohne Provision.
- E-Mail an uns über Ihr Mailprogramm.

Die App selbst übermittelt beim Öffnen dieser Links keine Daten.

## 9. PV-Monitor-Tischgerät (Firmware)

Das Tischgerät speichert WLAN-Zugang, Einstellungen und den Verlauf der
letzten 31 Tage nur in seinem eigenen Speicher. Es verbindet sich mit
Ihrem Speicher im WLAN, mit einem Zeitserver zum Stellen der Uhr und mit
GitHub, um Firmware-Updates zu finden und zu laden. Auf Wunsch erhält
das Display die ausgewählten Werte von Ihrem Home Assistant. Mit „Alles
zurücksetzen“ werden alle gespeicherten Daten gelöscht.

## 10. Ihre Rechte

Solange Sie uns nicht schreiben, erhalten und speichern wir keine
personenbezogenen Daten von Ihnen; dann gibt es bei uns in der Regel nichts zu
beauskunften oder zu löschen. Sie haben dennoch die Rechte nach der DSGVO (Auskunft, Berichtigung, Löschung,
Einschränkung, Widerspruch, Datenübertragbarkeit) und das Recht, sich bei
einer Datenschutz-Aufsichtsbehörde zu beschweren. Fragen gern per E-Mail an
die oben genannte Adresse.

## 11. Änderungen

Ändert sich die App so, dass dies die Verarbeitung von Daten betrifft, wird
diese Erklärung angepasst. Es gilt die jeweils aktuelle Fassung unter dieser
Adresse.
