<p align="center"><img src="docs/images/logo.png" alt="DMC Hekate" width="640"></p>

<p align="center">Bootloader for the Nintendo Switch with its own interface, by DMC Systems. <a href="README.md">Deutsch</a></p>

DMC Hekate boots Atmosphère, emuMMC, the original system, Android and Linux from a new touch interface in German and English. It is based on [hekate 6.5.6 with Nyx 1.9.5](https://github.com/CTCaer/hekate) by CTCaer, naehrwert and st4rk.

> **Version 0.1.0 is a prototype.** It is compiled and tested on a PC, but not yet on a real Switch. Try it with an empty SD card first.

![Home](docs/images/home-english.png)

*The picture shows the real interface code in the PC test environment. Readings and files are examples.*

## How it works

Your RCM loader starts the hekate stored on it, as always. hekate then looks for `bootloader/update.bin` on the SD card and starts it if it is newer. That file is DMC Hekate, and it loads its interface from `bootloader/dmc/`. The loader itself is never changed.

If the DMC interface is missing or damaged, the original one starts. Hold **VOL+** during boot to get it on purpose.

## What it adds to hekate

- German and English, D-pad control, quick start and favourites
- Mod profiles per game, all mods off and on again
- File manager, configuration backup with SHA-256 checks
- Checked offline updates of the bootloader with rollback
- Check of the boot files, start without mods, diagnosis report

The NAND and emuMMC tools are the original, unchanged ones. The original hekate has been proven on real consoles for years, DMC Hekate has not. Downloads, game version detection and save backups are not possible in the bootloader. A homebrew app called DMC Hub is planned for them and does not exist yet.

## Install

1. Back up the `bootloader` folder of your SD card to your PC.
2. Download `DMC-Hekate-0.1.0.zip` from [Releases](../../releases) and unpack it.
3. Merge its `bootloader` folder into the one on the SD card and replace existing files. On a Mac, do not replace the whole folder, or you lose your boot entries.
4. Eject the card and start with your jig and RCM loader as usual.

To go back, restore your backup. Without one, move `bootloader/dmc/hekate_original.bin` to `bootloader/update.bin`.

Licence: [GPLv2](LICENSE), see also [third party licences](docs/THIRD_PARTY.md). The other documents are in German.
