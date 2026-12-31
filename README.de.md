<div align="center">

<img src="docs/images/logo.png" alt="DMC Hekate" width="480">

# DMC Hekate

**Bootloader mit eigener Oberfläche für Nintendo Switch**

[Download](https://github.com/DMC-Systems/DMC-Hekate/releases/tag/v0.1.0) · [Installation](#installation) · [Funktionen](#oberfläche) · [Screenshots](docs/GALLERY.md) · [Änderungen](CHANGELOG.md) · [English](README.md)

| Version | Plattform | Basis |
| :---: | :---: | :---: |
| 0.1.0 (Prototyp) | Nintendo Switch V1 (HAC-001) | hekate 6.5.6 / Nyx 1.9.5 |

</div>

DMC Hekate startet Atmosphère, emuMMC, das originale System, Android und Linux über eine neue Oberfläche auf Deutsch und Englisch. Mods, Backups, Updates und Reparatur haben dort eigene Bereiche. Die Basis ist [hekate](https://github.com/CTCaer/hekate) von CTCaer, naehrwert und st4rk. Der RCM Loader bleibt unverändert.

![Startseite von DMC Hekate](docs/screenshots/de/01-home.png)

> **Version 0.1.0 ist ein Prototyp.** Sie ist kompiliert und am PC getestet, aber noch nicht auf einer echten Switch. Teste sie zuerst mit einer leeren SD-Karte.

[Alle Screenshots ansehen](docs/GALLERY.md)

## Installation

Die SD-Karte wird nicht formatiert, und der RCM Loader bleibt, wie er ist.

### Was du brauchst

- eine Switch der ersten Generation, die über RCM startet, und einen Jig
- einen RCM Loader, auf dem hekate ab ungefähr Version 4.9 gespeichert ist
- eine SD-Karte mit FAT32 oder exFAT
- [DMC-Hekate-0.1.0.zip](https://github.com/DMC-Systems/DMC-Hekate/releases/download/v0.1.0/DMC-Hekate-0.1.0.zip)

### Vorher sichern

1. Kopiere den Ordner `bootloader` von der SD-Karte auf den PC, falls es ihn schon gibt. Damit kommst du jederzeit zurück.
2. Wenn du noch keine NAND-Sicherung hast, mach vorher eine mit deinem jetzigen hekate.

### Auf die SD-Karte kopieren

1. Entpacke `DMC-Hekate-0.1.0.zip`.
2. Kopiere den Ordner `bootloader` auf die oberste Ebene der SD-Karte.
   - **Windows:** Ordner zusammenführen und vorhandene Dateien ersetzen.
   - **Mac:** Nicht den ganzen Ordner ersetzen, sonst sind deine Booteinträge weg. Halte beim Ziehen die Wahltaste gedrückt und wähle "Zusammenführen", oder kopiere die Inhalte der Unterordner einzeln.
3. Prüfe, ob die Datei `bootloader/update.bin` auf der Karte liegt.
4. Wirf die Karte sicher aus.

Ersetzt oder neu angelegt werden nur `bootloader/update.bin`, `bootloader/dmc/` und die originalen hekate-Dateien in `bootloader/sys/` und `bootloader/res/`. Booteinträge, Payloads, Atmosphère, emuMMC, Spiele, Android und eigene Dateien sind nicht im Paket und bleiben, wie sie sind.

### Der erste Start

1. Schalte die Switch ganz aus und stecke die Karte hinein.
2. Setze den Jig ein, stecke den RCM Loader an und starte RCM wie gewohnt: Lauter halten und Power drücken.
3. Kurz erscheint hekate, dann das Logo von DMC Hekate und danach die Startseite.
4. Unter **Einstellungen** wählst du Sprache, Helligkeit und Autostart.
5. Im **Launch Center** stehen deine Systeme. Fehlt Atmosphère, tippe auf **Systeme erkennen**. Ist auf der Karte kein System, bleibt die Liste leer.
6. Sichere im **Backup Center** einmal deine Konfiguration.

| Taste beim Start | Wirkung |
|---|---|
| Lauter halten, sobald hekate erscheint | startet die originale Oberfläche |
| Leiser halten | bricht den Autostart ab |

### Wenn etwas nicht klappt

| Was du siehst | Was hilft |
|---|---|
| Es kommt weiter das alte hekate-Menü | Prüfe, ob `bootloader/update.bin` ersetzt wurde. Ist auf dem RCM Loader ein hekate vor ungefähr 4.9, startet es DMC Hekate nicht von selbst. Kopiere `update.bin` dann nach `bootloader/payloads/` und starte sie im hekate-Menü unter **Payloads**. |
| Es kommt das originale Menü, obwohl du Lauter nicht hältst | `bootloader/dmc/nyx.bin` fehlt oder ist beschädigt. Kopiere den Ordner `bootloader` noch einmal. |
| Die Oberfläche stürzt ab | Halte beim Start Lauter gedrückt, dann lädt die originale Oberfläche. |
| Der Bildschirm bleibt schwarz | Halte Power 12 Sekunden gedrückt. Lösche am PC `bootloader/update.bin`, dann startet wieder das hekate vom RCM Loader. |

### Aktualisieren

Kopiere das neue Paket wie bei der Installation auf die Karte. Oder kopiere den Inhalt des Pakets `...-update.zip` auf die Karte und starte das Update im **Update Center**. Es prüft die Dateien und hebt die alte Version für den Rückweg auf.

### Deinstallieren

- **Mit Sicherung:** Lösche den Ordner `bootloader` auf der SD-Karte und kopiere deine Sicherung zurück. Booteinträge, die du seitdem geändert hast, gehen dabei verloren.
- **Ohne Sicherung:** Lösche `bootloader/update.bin`. Verschiebe dann `bootloader/dmc/hekate_original.bin` nach `bootloader/` und benenne sie in `update.bin` um. Danach läuft das unveränderte hekate 6.5.6, und `bootloader/dmc/` kann weg.

Eigene Daten von DMC Hekate liegen im Ordner `dmc/`. **Achtung:** In `dmc/mods/` liegen auch Mods, die gerade ausgeschaltet sind.

## Oberfläche

| Launch Center | Mod Manager |
| :---: | :---: |
| [![Launch Center](docs/screenshots/de/02-launch-center.png)](docs/screenshots/de/02-launch-center.png) | [![Mod Manager](docs/screenshots/de/03-mod-manager.png)](docs/screenshots/de/03-mod-manager.png) |

| Backup Center | Recovery Center |
| :---: | :---: |
| [![Backup Center](docs/screenshots/de/04-backup-center.png)](docs/screenshots/de/04-backup-center.png) | [![Recovery Center](docs/screenshots/de/05-recovery-center.png)](docs/screenshots/de/05-recovery-center.png) |

- Startseite mit Schnellstart, Akku, Temperatur, freiem Speicher und Uhrzeit
- Bedienung mit Touch, Steuerkreuz oder Stick
- Launch Center mit Favoriten, zuletzt gestarteten Systemen, Autostart und Countdown
- Mod-Profile je Spiel, alle Mods mit einem Tippen aus- und wieder einschalten
- Konfiguration sichern, per SHA-256 prüfen und wiederherstellen
- Geprüfte Offline-Updates mit Rückweg zur vorherigen Version
- Start ohne Mods, Prüfung der Startdateien, SD-Test und Diagnosebericht
- Dateimanager, Payload Manager und Hardware Monitor
- Alle Originalfunktionen über **hekate Tools**

## So funktioniert es

```
RCM Loader mit hekate  →  bootloader/update.bin  →  DMC-Oberfläche  →  Atmosphère, Android, Linux ...
     (unverändert)            (DMC Hekate)
```

1. Der RCM Loader startet wie immer das hekate, das auf ihm gespeichert ist.
2. hekate sucht auf der SD-Karte nach `bootloader/update.bin`. Ist diese Datei neuer als es selbst, startet es sie. Das kann hekate von Haus aus, ungefähr seit Version 4.9.
3. Diese Datei ist DMC Hekate. Es lädt die Oberfläche aus `bootloader/dmc/`.
4. Deine Auswahl startet der bewährte Code von hekate. An den Startroutinen für die Systeme ist nichts geändert.

Den RCM Loader musst du also nicht neu bespielen. Fehlt die DMC-Oberfläche oder ist ihre Datei beschädigt, startet die originale Oberfläche. Das geht auch von Hand: beim Start **Lauter** gedrückt halten. Mehr dazu in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Vergleich mit dem originalen hekate

| | hekate 6.5.6 | DMC Hekate 0.1.0 |
|---|---|---|
| Sprache | Englisch | Deutsch und Englisch, Originalfenster bleiben englisch |
| Bedienung | Touch, Stick als Zeiger | zusätzlich Steuerkreuz, A und B |
| Startseite | Menü mit Untermenüs | Schnellstart und alle Bereiche auf einen Blick |
| Systeme | Booteinträge aus `hekate_ipl.ini` | zusätzlich Favoriten, zuletzt gestartet, fehlende Einträge anlegen |
| Mods | nicht enthalten | Profile je Spiel, alle Mods aus- und wieder einschalten |
| Dateien | microSD per USB am PC | zusätzlich Dateimanager auf der Konsole |
| Konfiguration sichern | nicht enthalten | sichern, per SHA-256 prüfen, wiederherstellen |
| Bootloader-Update | neue `update.bin` von Hand kopieren | bereitgelegtes Update wird vor dem Einspielen geprüft, mit Rollback |
| Fehlersuche | Hardware-Infos und SD-Benchmark | zusätzlich Prüfung der Startdateien, Start ohne Mods, Diagnosebericht |
| NAND- und emuMMC-Werkzeuge | ja | dieselben, unveränderter Code |
| Auf echten Konsolen erprobt | **ja, seit Jahren** | **noch nicht** |

Wenn du heute vor allem Zuverlässigkeit brauchst, nimm das originale hekate. DMC Hekate liefert es im Paket mit, und du kannst es im Recovery Center starten.

**Nicht im Bootloader möglich:** Mods oder Updates herunterladen, die installierte Spielversion erkennen und Spielstände sichern. hekate hat kein WLAN und liest diese Daten nicht. Dafür ist die App **DMC Hub** unter Atmosphère geplant. Es gibt sie noch nicht.

## Entwicklungsstand

- **Kompiliert:** erste Stufe und Oberfläche, mit devkitARM.
- **Am PC getestet:** die Oberfläche mit einem SD-Karten-Abbild und die Startkette mit den kompilierten Dateien in einem Prozessor-Emulator. Die Hardware-Treiber waren dabei ersetzt.
- **Auf einer Switch getestet:** noch nichts.

Die Bilder zeigen den echten Code der Oberfläche in dieser Testumgebung. Messwerte und Dateien darauf sind Beispiele. Jede Funktion einzeln steht im [Teststand](docs/STATUS.md). Fehler bitte hier auf GitHub melden, nicht beim hekate-Projekt.

## Weitere Screenshots

| Update Center | Dateimanager |
| :---: | :---: |
| [![Update Center](docs/screenshots/de/06-update-center.png)](docs/screenshots/de/06-update-center.png) | [![Dateimanager](docs/screenshots/de/07-file-manager.png)](docs/screenshots/de/07-file-manager.png) |

| Hardware Monitor | DMC TV OS |
| :---: | :---: |
| [![Hardware Monitor](docs/screenshots/de/08-hardware-monitor.png)](docs/screenshots/de/08-hardware-monitor.png) | [![DMC TV OS](docs/screenshots/de/09-dmc-tv-os.png)](docs/screenshots/de/09-dmc-tv-os.png) |

[Alle Screenshots in voller Größe](docs/GALLERY.md)

## Dokumentation

| Bereich | Anleitung |
| --- | --- |
| Teststand | [Funktionen und Tests](docs/STATUS.md) |
| Technik | [Aufbau und Startvorgang](docs/ARCHITECTURE.md) |
| Mods | [Mod-Manifest](docs/MANIFEST.md) |
| Entwicklung | [Kompilieren und testen](docs/BUILD.md) |
| Original | [README von hekate](docs/README_HEKATE.md) |

## Selbst kompilieren

Siehe [Kompilieren und testen](docs/BUILD.md).

## Haftungsausschluss

DMC Hekate ist ein unabhängiges Hobbyprojekt und gehört weder zu Nintendo noch zum hekate-Projekt. Alle Marken gehören ihren Inhabern. Es enthält keine Spiele, keine Schlüssel und keine DLC-Inhalte. DMC Hekate steht wie hekate unter der [GPLv2](LICENSE), siehe auch [Komponenten von Dritten](THIRD_PARTY.md). Nutzung auf eigene Gefahr.
