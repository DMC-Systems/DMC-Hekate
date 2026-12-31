# Aufbau

## Startvorgang

```
RCM Loader (unverändert, hekate-Payload)
  └─ bootloader/update.bin           erste Stufe von DMC Hekate
       ├─ Autostart gesetzt?         startet das System direkt, wie hekate
       ├─ bootloader/dmc/nyx.bin     DMC-Oberfläche
       └─ bootloader/sys/nyx.bin     originale Oberfläche: wenn die andere fehlt,
                                     beschädigt ist oder Lauter gehalten wird
```

hekate vergleicht beim Start seine Version mit der von `bootloader/update.bin`. Ist die Datei neuer, startet hekate sie. Ist sie älter, **überschreibt hekate sie mit sich selbst**. Deshalb meldet DMC Hekate für diesen Vergleich fest 9.0.0 (`BLVERSION_*` in `Versions.inc`). Die sichtbare Version steht getrennt davon in `DMCVERSION`, die Version der Basis in `BASEVERSION_*`. Sollte hekate je 9.0.0 erreichen, muss die Zahl steigen.

"Originales hekate starten" setzt das Bit, mit dem hekate selbst ein schon gestartetes Update markiert. Damit startet es nicht gleich wieder `update.bin`.

## Ordner

| Ort | Inhalt |
|---|---|
| `bootloader/` | erste Stufe, Original bis auf Logo, Auswahl der Oberfläche und Versionsanzeige |
| `nyx/nyx_gui/dmc/` | alles von DMC, ein Modul je Bereich |
| `nyx/nyx_gui/` | Nyx, kleine Änderungen in `nyx.c`, `config.c` und `frontend/gui.c` |
| `tools/dmc_assets/` | erzeugt Logo, Schriften und Icons |
| `tools/dmc_sim/` | PC-Test und ARM-Test |
| `tools/dmc_release/` | baut die Pakete |

Auf der SD-Karte:

| Ort | Inhalt |
|---|---|
| `bootloader/dmc/` | Programmdateien, `previous/` für den Rollback, `nyx.ini` |
| `dmc/config.ini` | Einstellungen der Oberfläche |
| `dmc/mods/<Title-ID>/<Profil>/` | Mods, die gerade nicht aktiv sind |
| `dmc/backups/config/<Datum>/` | Sicherungen mit SHA-256 je Datei |
| `dmc/updates/dmc-hekate/` | bereitgelegtes Update |
| `dmc/logs/` | Diagnoseberichte |
| `dmc/tvos/version.ini` | `[tvos]` `version=...`, legt DMC TV OS selbst ab |

## Mod-Profile

Atmosphère lädt Mods aus `atmosphere/contents/<Title-ID>/`. Der Mod Manager verschiebt nur ganze Ordner zwischen dort und `dmc/mods/`. Auf FAT ändert das nur Verzeichniseinträge, deshalb dauert ein Wechsel auch bei großen Mods nicht lange, und Spieldateien werden nie angefasst. Fällt mittendrin der Strom aus, ist im schlimmsten Fall das Original aktiv.

## DMC Hub (nächster Schritt)

Native Homebrew-App für Horizon OS. Bootloader und App tauschen sich nur über Dateien in `dmc/` aus:

1. Katalog über HTTPS laden, Manifest prüfen (siehe [MANIFEST.md](MANIFEST.md))
2. installierte Spiele und Versionen über den Dienst `ns` lesen
3. herunterladen nach `dmc/downloads/`, SHA-256 prüfen, nach `dmc/mods/<Title-ID>/<Name>/` entpacken
4. Bootloader-Updates nach `dmc/updates/dmc-hekate/` legen, installiert wird im Update Center

## DMC Companion (vorbereitet)

Programm für Windows und macOS. Es braucht kein eigenes Protokoll: Über USB-Massenspeicher sieht es die SD-Karte und nutzt dieselben Ordner und Formate wie der Hub. Sinnvolle Aufgaben sind Installation, Sicherung des Ordners `bootloader`, Mods bereitlegen und Berichte lesen.
