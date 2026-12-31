# Funktionen und Teststand

Drei Arten von Prüfung:

- **PC-Test**: Der echte Quellcode der Oberfläche läuft auf dem PC gegen ein SD-Karten-Abbild. Nur die Hardware-Treiber sind ersetzt.
- **ARM-Test**: Die kompilierten Dateien laufen in einem Prozessor-Emulator, vom RCM-Payload bis zur Startseite. Auch hier sind die Hardware-Treiber ersetzt.
- **Konsole**: auf einer echten Switch. **Das ist bisher für keine Funktion passiert.**

## Im Bootloader

| Funktion | Umgesetzt | PC-Test | ARM-Test | Auf der Konsole noch zu prüfen |
|---|---|---|---|---|
| Start über unverändertes hekate 6.5.6 als Payload | ja | - | ja | ja, auch mit der Version auf deinem Loader |
| Rückfall auf originale Oberfläche (fehlend, beschädigt, Lauter gehalten) | ja | - | ja | ja |
| Startseite, Animation, Deutsch und Englisch | ja | ja | ja | Tempo der Animation |
| Touch | ja | ja | ja | ja |
| Joy-Con-Steuerkreuz, A und B | ja | ja | - | ja |
| Launch Center, Favoriten, zuletzt gestartet, Autostart, Countdown | ja | ja, bis zur Übergabe | teilweise | Start jedes Systems |
| Fehlende Booteinträge anlegen | ja | ja | - | ja |
| Eigene Boot-Logos und Icons je Eintrag | wie hekate (`logopath`, `icon`) | Icons | - | ja |
| Mod Manager: Profile, alle aus, wieder an, löschen | ja | ja | ja (Wechsel, alle aus) | mit echtem Spiel |
| Konflikte zwischen Mods | je Spiel ist nur ein Profil aktiv | ja | - | - |
| Update Center: Versionen, geprüftes Offline-Update, Rollback | ja | ja, auch mit beschädigtem Update | - | ja |
| DMC TV OS: erkennen, starten, Partitionen anzeigen (nur lesen) | ja | ja | - | ja |
| Konfiguration sichern, prüfen, wiederherstellen | ja | ja | - | ja |
| NAND und emuMMC sichern, wiederherstellen, verwalten | Originalcode von hekate | Fenster öffnet | - | ja |
| Recovery: Start ohne Mods, Dateiprüfung, SD-Test, Fehlerberichte | ja | ja | teilweise | ja |
| Diagnosebericht speichern | ja | ja | - | ja |
| Originales hekate aus DMC Hekate starten | ja | bis zur Übergabe | - | ja |
| Dateimanager: ansehen, kopieren, neuer Ordner, Systemordner geschützt | ja | ja | teilweise | ja |
| USB-Massenspeicher | Originalcode von hekate | - | - | ja |
| Payload Manager | ja | bis zur Übergabe | - | ja |
| Hardware Monitor | ja | mit Beispielwerten | ja | echte Messwerte |
| Screenshot (Capture-Taste oder drei Finger) | Originalcode von hekate | - | - | ja |

## Nicht im Bootloader möglich

| Funktion | Grund | Lösung |
|---|---|---|
| Mod Store mit Downloads, Online-Updates | hekate hat keinen WLAN-Treiber, kein TCP/IP und kein TLS. Den WLAN-Chip steuert erst Horizon OS. | DMC Hub unter Atmosphère, **noch nicht gebaut** |
| Installierte Spielversion erkennen | Dafür müsste der Bootloader die verschlüsselte Spieldatenbank auswerten. Horizon OS liefert die Version über einen Systemdienst. | DMC Hub |
| Spielstände sichern | Das Speicherformat gehört zu Horizon OS. | DMC Hub |

## Geplant

Theme-Auswahl, eigene Startanimationen, Hintergrundbild je System, Sicherung von DMC TV OS, RetroDMC-Updates, DMC Companion für Windows und macOS.

## Erster Test auf der Konsole

Bitte in dieser Reihenfolge und nach jedem Punkt notieren, ob er klappt:

1. Start bis zur DMC-Startseite, Touch und Joy-Con
2. Launch Center: emuMMC, sysMMC und DMC TV OS starten
3. Recovery Center: "Startdateien prüfen" und "microSD testen"
4. Recovery Center: "Originales hekate starten"
5. Backup Center: "Konfiguration sichern"
6. Mod Manager: ein Profil wechseln, dann das Spiel starten
7. Dateimanager: USB-Verbindung zum PC
