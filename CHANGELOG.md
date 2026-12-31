# Änderungen

Versionen folgen [SemVer](https://semver.org/lang/de/). Die Nummer steht in `Versions.inc` als `DMCVERSION`.

## 0.1.0

Erster Prototyp auf Basis von hekate 6.5.6 und Nyx 1.9.5.

- Eigene Oberfläche auf Deutsch und Englisch, mit Touch, Stick-Zeiger und Steuerkreuz
- Startseite, Launch Center, Mod Manager mit Profilen, Update Center mit Rollback, DMC TV OS, Backup Center, Recovery Center, Dateimanager, Payload Manager, Hardware Monitor, Einstellungen
- Alle Originalfunktionen über "hekate Tools"
- Startet über `bootloader/update.bin`, der RCM Loader bleibt unverändert
- Fehlt die DMC-Oberfläche oder ist sie beschädigt, startet die originale
- `hekate_ipl.ini` wird erst in eine temporäre Datei geschrieben und dann ausgetauscht
