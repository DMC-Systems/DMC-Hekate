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

## Installation

The SD card is not formatted and the RCM loader stays as it is.

**You need** a first generation Switch that boots through RCM, a jig, an RCM loader with hekate (about 4.9 or later), an SD card with FAT32 or exFAT, and `DMC-Hekate-0.1.0.zip` from [Releases](../../releases).

### Copy it to the SD card

1. Copy the `bootloader` folder of the SD card to your PC as a backup. If you have no NAND backup yet, make one with your current hekate.
2. Unpack the zip and merge its `bootloader` folder into the one at the top level of the SD card. Replace existing files.
   **Mac:** do not replace the whole folder, or you lose your boot entries. Hold Option while dragging and choose "Merge".
3. Check that `bootloader/update.bin` is on the card, then eject it.

Boot entries, payloads, Atmosphère, emuMMC, games, Android and your own files are not in the package and stay as they are.

### First start

1. Turn the Switch fully off, insert the card, the jig and the RCM loader, then hold VOL+ and press Power as usual.
2. hekate appears for a moment, then the DMC Hekate logo and the home screen.
3. Choose language, brightness and autostart in **Settings**. Your systems are in the **Launch Center**.

Hold VOL+ once hekate appears to get the original interface. Hold VOL- to cancel autostart.

### If something goes wrong

| You see | What helps |
|---|---|
| Still the old hekate menu | Check that `bootloader/update.bin` was replaced. A hekate older than about 4.9 does not start it by itself: copy it to `bootloader/payloads/` and start it under **Payloads**. |
| The original menu although VOL+ is not held | `bootloader/dmc/nyx.bin` is missing or damaged. Copy the `bootloader` folder again. |
| The interface crashes | Hold VOL+ during boot for the original interface. |
| Black screen | Hold Power for 12 seconds. Delete `bootloader/update.bin` on the PC, then the hekate of your RCM loader starts again. |

### Update and uninstall

To update, copy the new package the same way. To uninstall, delete the `bootloader` folder and restore your backup. Without a backup, delete `bootloader/update.bin`, move `bootloader/dmc/hekate_original.bin` to `bootloader/` and rename it to `update.bin`. The `dmc/` folder holds your own data, including mods that are switched off.

Licence: [GPLv2](LICENSE), see also [third party licences](docs/THIRD_PARTY.md). The other documents are in German.
