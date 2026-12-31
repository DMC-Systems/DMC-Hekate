# Kompilieren und testen

## Bootloader

Mit [devkitARM](https://devkitpro.org/wiki/Getting_Started) (getestet mit gcc 16.1):

```
export DEVKITARM=/opt/devkitpro/devkitARM
make
```

Ergebnis: `output/hekate.bin` (erste Stufe) und `output/nyx.bin` (Oberfläche). Ohne eigene Installation geht es mit dem Container `devkitpro/devkitarm`.

## Release-Paket

```
tools/dmc_release/make_release.sh hekate_ctcaer_6.5.6_Nyx_1.9.5.zip release
```

Das ZIP ist das offizielle Release von hekate. Das Skript prüft dessen SHA-256 und nimmt daraus die unveränderten Dateien für `bootloader/sys` und `bootloader/res`.

## Tests ohne Konsole

Braucht Linux mit `gcc-multilib`, `mtools`, `dosfstools` und `fdisk`, für den ARM-Test zusätzlich `pip install unicorn pyelftools`.

```
tools/dmc_sim/build.sh                              # Oberfläche für den PC bauen
KEEP_TREE=1 tools/dmc_release/make_release.sh ...   # legt release/sd an
tools/dmc_sim/make_sd.sh release/sd sd.img          # Test-Karte
printf 'wait 5000\nshot home.raw\n' | setarch i686 -R build/sim/sim sd.img
```

Bilder sind roh, 1280x720, BGRA. Die Befehle stehen oben in `sim.c`. `chain.py` braucht ein selbst gebautes hekate als Payload, weil es dessen Symboltabelle nutzt.

## Logo, Schriften, Icons

`python3 tools/dmc_assets/gen_assets.py` erzeugt die Dateien aus `tools/dmc_assets/src/` neu. Das Ergebnis liegt im Repository, für einen normalen Build ist das nicht nötig.

## Neue Version

`DMCVERSION` in `Versions.inc` und `CHANGELOG.md` anpassen, dann einen Tag `v0.1.1` pushen. GitHub Actions baut die Pakete und legt einen Release-Entwurf an.
