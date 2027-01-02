# Privacy Policy – PV-Monitor

*Deutsche Fassung: [DATENSCHUTZ.md](DATENSCHUTZ.md)*

Last updated: 2 January 2027

This policy applies to the Android app **PV-Monitor** (Google Play, package
`de.elektroautonews.pvmonitor`, and the version from the GitHub releases)
and to the firmware of the PV-Monitor desk display.

## 1. Controller

E-Auto Maßstab – PV-Monitor
Email: [eauto.massstab@gmail.com](mailto:eauto.massstab@gmail.com)

## 2. Principle

PV-Monitor is a free hobby project. The app **does not collect personal
data** and sends nothing to us. There is no user account, no sign-in with us, no
advertising, no analytics or tracking services and no crash reports to third
parties.

## 3. Connection to your storage on your own Wi-Fi

The app reads the measurements of your battery storage (e.g. Zendure
SolarFlow) and, if present, your smart meter directly on your own Wi-Fi via
their local interface (HTTP). To find the devices, the app searches the local
network (mDNS and querying the addresses in your own network). These values
stay on your phone and are not sent anywhere. The app only reads; it does not
change any settings on the storage.

If you choose, the app reads your storage via your own **Home Assistant**. You
sign in on its own sign-in page; the app does not see your password. The access
is stored only on your phone and is not backed up to the cloud. The app only
reads values. The one exception: if your PV-Monitor display is set up there,
the app enters the display's data sources. If you switch back to a storage that
is read directly, the app deletes the access.

## 4. Settings stored on the device

The app stores only locally on your phone: the address of the storage and
the smart meter on your Wi-Fi, further solar sources you selected (name and
address), device names you assigned, panel power, battery capacity, language,
country and postcode, plus the history of the readings of the last 31 days, the
most recently loaded exchange prices and the list of parts links. The postcode is only used to calculate sunrise and
sunset; it is not sent to the internet. If you choose, it goes to the desk
display via the USB cable when flashing (see section 6). Uninstalling the app deletes
these data.

## 5. Internet connections

The app only retrieves public information from **GitHub**
(`api.github.com`, `github.com`, `raw.githubusercontent.com`): at start the
current list of parts links, the list of available firmware for the desk
display and, when flashing, the firmware file itself. The version from the
GitHub releases also checks there whether a new app version is available.
GitHub, Inc. technically processes your IP address for this; no other data
are sent. GitHub's privacy statement:
<https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement>

The **Google Play** version (3.13 and later) asks the Play Store on your device
at start and on request whether a new app version is available. According to
Google, it processes device metadata, the app version and the installed modules
to determine the update and its size. We receive none of this. Google's privacy
policy: <https://policies.google.com/privacy>

If you wish, the app shows the **electricity exchange price** (version 3.26 and
later). Only if you switch it on by tapping the grid circle does the app fetch
today's prices and, from the afternoon on, tomorrow's from Energy-Charts
(`api.energy-charts.info`, Fraunhofer ISE) and store them on your device;
another tap switches it off again. If Energy-Charts does not answer, the app
(version 3.28 and later) asks SMARD instead (`www.smard.de`, Bundesnetzagentur,
the German Federal Network Agency). It sends only the date and the price zone of your country and, for
technical reasons, your IP address, but no values from your system. Privacy
information: <https://energy-charts.info/data-protection.html> and
<https://www.smard.de/home/datenschutz>. The same applies to the PV-Monitor (the
display) from firmware 2026-12-31: it fetches the prices only after you switch
them on, directly from these two services.

## 6. USB access

To flash the firmware, the app accesses a board connected via USB – only
after you agree in the Android dialog and only for this process. If “Flash
with the settings from this app” is ticked, the app writes the settings
listed in section 4 (without Wi-Fi credentials and history) to the board over the USB
cable. They do not go to the internet.

## 7. Sharing reports

Diagnostic and raw reports only leave the phone if you tap “Share”, “Copy” or
“Email to the developer” yourself. The email button only opens your mail app
with the finished text; it is you who sends it. If you write to us, we receive
the report, your email address and whatever you add, and use it only to answer
you and to improve the app. We delete it on request. Device numbers and
addresses are shortened in the reports.

## 8. External links

The app contains links that open in your browser or the respective app; the
privacy policy of the respective provider applies there:

- Parts on AliExpress (display board, holder) – marked with * as affiliate
  links. If you buy something, we may receive a commission; the price for
  you does not change.
- USB adapter on Amazon – also marked with *: as an Amazon Associate we earn
  from qualifying purchases.
- 3D print model on MakerWorld, video on YouTube, support via Ko-fi and the
  rating on Google Play – without commission.
- Email to us via your mail app.

The app itself does not transmit any data when these links are opened.

## 9. PV-Monitor desk display (firmware)

The desk display stores its Wi-Fi credentials, settings and the history of
the last 31 days only in its own memory. It connects to your storage on
your Wi-Fi, to a time server to set the clock and to GitHub to find and
download firmware updates. If you choose, the display receives the
selected values from your Home Assistant. “Reset everything” deletes all stored data.

## 10. Your rights

As long as you do not write to us, we do not receive or store any personal data
from you, so there is usually nothing for us to disclose or delete. You
nevertheless have the rights under the GDPR (access, rectification, erasure, restriction, objection, data
portability) and the right to lodge a complaint with a data protection
supervisory authority. Questions are welcome by email to the address above.

## 11. Changes

If the app changes in a way that affects the processing of data, this policy
will be updated. The current version at this address applies.
