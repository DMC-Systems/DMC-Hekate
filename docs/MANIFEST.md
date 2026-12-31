# Mod-Manifest, Format 1

Jede Mod hat eine `manifest.json` als Datei im GitHub-Release, daneben das Paket als ZIP. Ein Katalog (`catalog.json`) listet die Adressen der Manifeste. Beispiel: [examples/dmc-expansion.json](examples/dmc-expansion.json).

| Feld | Pflicht | Bedeutung |
|---|---|---|
| `format` | ja | `1` |
| `id` | ja | eindeutig, Kleinbuchstaben und Bindestrich |
| `name`, `developer`, `version` | ja | Version nach SemVer |
| `description`, `changelog` | nein | Text je Sprache (`de`, `en`) |
| `cover`, `screenshots` | nein | HTTPS-Adressen, nur eigene Bilder |
| `game.name`, `game.title_id` | ja | Title-ID mit 16 Stellen |
| `game.versions` | ja | unterstützte Spielversionen |
| `package.url`, `package.size`, `package.sha256` | ja | ZIP mit Größe in Byte |
| `package.root` | ja | Ordner im ZIP, dessen Inhalt nach `atmosphere/contents/<Title-ID>/` gehört |
| `depends`, `conflicts` | nein | Listen mit `id` |

Ablauf der Installation: Manifest laden, Spiel und Version prüfen, Abhängigkeiten und Konflikte prüfen, freien Speicher prüfen (Paket plus entpackte Dateien), Adresse gegen die Liste vertrauenswürdiger Quellen prüfen, herunterladen, SHA-256 vergleichen, in einen neuen Profilordner entpacken, Pfade mit `..` oder außerhalb des Ziels ablehnen, Profil anzeigen.

Im Mod-Ordner liegt danach `dmc_mod.ini`, die der Bootloader liest:

```ini
[mod]
name=DMC Expansion
version=0.3.0
game_version=3.0.5
```

Erlaubt sind nur eigene Mod-Dateien. Pakete mit Spielen, DLC, Schlüsseln oder originalen Spieldateien gehören nicht in den Katalog.
