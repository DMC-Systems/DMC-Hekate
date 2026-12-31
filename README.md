<p align="center"><img src="docs/images/logo.png" alt="DMC Hekate" width="640"></p>

<p align="center">Bootloader für die Nintendo Switch mit eigener Oberfläche, von DMC Systems.<br>
<a href="#installation">Installation</a> · <a href="#so-funktioniert-es">So funktioniert es</a> · <a href="#vergleich-mit-dem-originalen-hekate">Vergleich</a> · <a href="README.en.md">English</a></p>

DMC Hekate startet Atmosphère, emuMMC, das originale System, Android und Linux über eine neue Oberfläche auf Deutsch und Englisch. Mods, Backups, Updates und Reparatur haben dort eigene Bereiche. Die Basis ist [hekate 6.5.6 mit Nyx 1.9.5](https://github.com/CTCaer/hekate) von CTCaer, naehrwert und st4rk.

> **Version 0.1.0 ist ein Prototyp.** Sie ist kompiliert und am PC getestet, aber noch nicht auf einer echten Switch. Teste sie zuerst mit einer leeren SD-Karte. Was genau geprüft ist, steht in [docs/STATUS.md](docs/STATUS.md).

![Startseite](docs/images/startseite.png)

| | |
|---|---|
| ![Launch Center](docs/images/launch-center.png)<br>**Launch Center:** Systeme starten, Favoriten, Autostart | ![Mod Manager](docs/images/mod-manager.png)<br>**Mod Manager:** Profile je Spiel umschalten |
| ![Backup Center](docs/images/backup-center.png)<br>**Backup Center:** NAND, emuMMC und Konfiguration | ![Recovery Center](docs/images/recovery-center.png)<br>**Recovery Center:** prüfen, reparieren, zurücksetzen |
| ![Update Center](docs/images/update-center.png)<br>**Update Center:** Versionen und Rollback | ![Dateimanager](docs/images/dateimanager.png)<br>**Dateimanager:** ansehen, kopieren, verschieben, löschen |
| ![Hardware Monitor](docs/images/hardware-monitor.png)<br>**Hardware Monitor:** Akku, Temperatur, Lüfter, microSD | ![DMC TV OS](docs/images/dmc-tv-os.png)<br>**DMC TV OS:** Android starten, Partitionen ansehen |

*Die Bilder zeigen den echten Code der Oberfläche in der Testumgebung am PC. Messwerte und Dateien sind Beispiele.*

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

## Installation

Die SD-Karte wird nicht formatiert, und der RCM Loader bleibt, wie er ist.

### Was du brauchst

- eine Switch der ersten Generation, die über RCM startet, und einen Jig
- einen RCM Loader, auf dem hekate ab ungefähr Version 4.9 gespeichert ist
- eine SD-Karte mit FAT32 oder exFAT
- `DMC-Hekate-0.1.0.zip` von der Seite [Releases](../../releases)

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

## Für Entwickler

- [Kompilieren und testen](docs/BUILD.md)
- [Aufbau und Startvorgang](docs/ARCHITECTURE.md)
- [Mod-Manifest für den geplanten DMC Mod Store](docs/MANIFEST.md)
- [Funktionen und Teststand](docs/STATUS.md)
- [Änderungen](CHANGELOG.md)

## Lizenz und Dank

DMC Hekate steht wie hekate unter der [GPLv2](LICENSE). Ohne die Arbeit von CTCaer, naehrwert, st4rk und allen anderen hinter [hekate](https://github.com/CTCaer/hekate) gäbe es dieses Projekt nicht. Die [README von hekate](docs/README_HEKATE.md) liegt bei, alle weiteren Lizenzen stehen in [docs/THIRD_PARTY.md](docs/THIRD_PARTY.md).

Fehler in DMC Hekate bitte hier melden, nicht beim hekate-Projekt. DMC Hekate gehört nicht zu Nintendo oder zum hekate-Projekt und enthält keine Spiele, keine Schlüssel und keine DLC-Inhalte.
