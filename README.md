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

Du brauchst eine Switch der ersten Generation, die über RCM startet, und einen RCM Loader mit hekate. Die SD-Karte muss FAT32 oder exFAT haben und wird nicht formatiert.

1. Kopiere den Ordner `bootloader` von deiner SD-Karte als Sicherung auf den PC, falls es ihn schon gibt.
2. Lade `DMC-Hekate-0.1.0.zip` unter [Releases](../../releases) herunter und entpacke es.
3. Kopiere den Ordner `bootloader` auf die oberste Ebene der SD-Karte. Ordner zusammenführen, vorhandene Dateien ersetzen.
   **Am Mac:** nicht den ganzen Ordner ersetzen, sonst sind deine Booteinträge weg.
4. Wirf die Karte sicher aus, stecke sie in die Switch und starte wie gewohnt mit Jig und RCM Loader.

Booteinträge, Spiele, emuMMC, Android und eigene Dateien sind nicht im Paket und bleiben, wie sie sind. Hilfe bei Problemen und die Deinstallation stehen in [docs/INSTALL.md](docs/INSTALL.md).

## Für Entwickler

- [Kompilieren und testen](docs/BUILD.md)
- [Aufbau und Startvorgang](docs/ARCHITECTURE.md)
- [Mod-Manifest für den geplanten DMC Mod Store](docs/MANIFEST.md)
- [Funktionen und Teststand](docs/STATUS.md)
- [Änderungen](CHANGELOG.md)

## Lizenz und Dank

DMC Hekate steht wie hekate unter der [GPLv2](LICENSE). Ohne die Arbeit von CTCaer, naehrwert, st4rk und allen anderen hinter [hekate](https://github.com/CTCaer/hekate) gäbe es dieses Projekt nicht. Die [README von hekate](docs/README_HEKATE.md) liegt bei, alle weiteren Lizenzen stehen in [docs/THIRD_PARTY.md](docs/THIRD_PARTY.md).

Fehler in DMC Hekate bitte hier melden, nicht beim hekate-Projekt. DMC Hekate gehört nicht zu Nintendo oder zum hekate-Projekt und enthält keine Spiele, keine Schlüssel und keine DLC-Inhalte.
