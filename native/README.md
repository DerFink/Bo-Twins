# Bo Twins – Android-App

Kapselt die Ballon-App (`../index.html`) und die Feld-App (`../feld/`) in eine echte Android-App (Capacitor).
Neu gegenüber der Web-Version:

- Bluetooth über das native Plugin (Auswahl mit Gerätenamen, stabilere Verbindung), die Feld-App bleibt unverändert.
- Vordergrunddienst mit Benachrichtigung: Bluetooth und Aufnahme laufen im Hintergrund weiter.
- Zurück-Taste beendet die App nie, sie geht in den Hintergrund. Beenden: Startseite → „App beenden“.

Bauen: GitHub Actions (`.github/workflows/android.yml`) erzeugt bei jeder Änderung `BoTwins.apk`
(Release „android-neueste“, Download-Link bleibt immer gleich). Die APK ist mit `botwins.jks` signiert
(Hobby-Schlüssel, Passwort steht im Skript), damit Updates über die vorhandene Installation gehen.
Für den Play Store wäre ein eigener, geheimer Schlüssel nötig.
