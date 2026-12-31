# Installation

Du brauchst eine Switch, die schon mit einem RCM Loader ins hekate-Menü startet. Der RCM Loader bleibt, wie er ist. Die SD-Karte wird nicht formatiert.

## Vorher

1. Kopiere den Ordner `bootloader` von deiner SD-Karte auf den PC. Das ist deine Sicherung für den Rückweg.
2. Wenn du noch keine NAND-Sicherung hast, mach vorher eine mit deinem jetzigen hekate.

## Installieren

1. Entpacke `DMC-Hekate-0.1.0.zip`.
2. Kopiere den Ordner `bootloader` auf die oberste Ebene der SD-Karte. Vorhandene Dateien ersetzen, Ordner zusammenführen. Am Mac nicht "Ersetzen" für den ganzen Ordner wählen, sonst löscht der Finder den alten Inhalt.
3. Karte sicher auswerfen, einsetzen und die Switch wie gewohnt mit Jig und RCM Loader starten.

Kurz erscheint der Start von hekate, dann das Logo von DMC Hekate.

Ersetzt oder neu angelegt werden nur `bootloader/update.bin`, `bootloader/dmc/` sowie die originalen hekate-Dateien in `bootloader/sys/` und `bootloader/res/`. Bootkonfiguration (`hekate_ipl.ini`, `bootloader/ini/`), Payloads, Atmosphère, emuMMC, Spiele und Android-Partitionen sind nicht im Paket und bleiben unverändert.

## Wenn etwas nicht klappt

| Was du siehst | Was hilft |
|---|---|
| Es startet weiter das alte hekate-Menü | Der RCM Loader enthält kein hekate ab Version 4.9 oder `update.bin` wurde nicht ersetzt. Starte im hekate-Menü unter Payloads einmal `update.bin`, nachdem du sie nach `bootloader/payloads/` kopiert hast. Dann läuft DMC Hekate, nur der automatische Start fehlt noch. |
| Es startet das originale Menü unter DMC Hekate | `bootloader/dmc/nyx.bin` fehlt oder ist beschädigt. Noch einmal kopieren. |
| Die Oberfläche stürzt ab | Beim Start Lauter gedrückt halten: Es lädt die originale Oberfläche. |
| Schwarzer Bildschirm | Power 12 Sekunden halten, Karte in den PC, `bootloader/update.bin` löschen. |

## Deinstallieren

Lösche den Ordner `bootloader` auf der SD-Karte und kopiere deine Sicherung zurück. Booteinträge, die du seit der Sicherung geändert hast, gehen dabei verloren.

Ohne Sicherung: Benenne `bootloader/dmc/hekate_original.bin` in `update.bin` um und verschiebe sie nach `bootloader/`. Danach läuft das unveränderte hekate 6.5.6, und `bootloader/dmc/` kann weg. Eigene Daten von DMC Hekate liegen in `dmc/`. Achtung: In `dmc/mods/` liegen Mods, die gerade nicht aktiv sind.

## Erster Test auf der Konsole

Bitte in dieser Reihenfolge und nach jedem Punkt notieren, ob er klappt:

1. Start bis zur DMC-Startseite, Touch und Joy-Con
2. Launch Center: emuMMC, sysMMC und DMC TV OS starten
3. Recovery Center: "Startdateien prüfen" und "microSD testen"
4. Recovery Center: "Originales hekate starten"
5. Backup Center: "Konfiguration sichern"
6. Mod Manager: ein Profil wechseln, dann das Spiel starten
7. Dateimanager: USB-Verbindung zum PC
