<div align="center">

<img src="docs/images/logo.png" alt="DMC Hekate" width="480">

# DMC Hekate

**Bootloader with its own interface for Nintendo Switch**

[Download](https://github.com/DMC-Systems/DMC-Hekate/releases/tag/v0.1.0) · [Installation](#installation) · [Features](#interface) · [Screenshots](docs/GALLERY.md) · [Changelog](CHANGELOG.md) · [Deutsch](README.de.md)

| Version | Platform | Base |
| :---: | :---: | :---: |
| 0.1.0 (prototype) | Nintendo Switch V1 (HAC-001) | hekate 6.5.6 / Nyx 1.9.5 |

</div>

DMC Hekate boots Atmosphère, emuMMC, the original system, Android and Linux from a new interface in English and German. Mods, backups, updates and repair have their own areas. It is based on [hekate](https://github.com/CTCaer/hekate) by CTCaer, naehrwert and st4rk. Your RCM loader stays unchanged.

![DMC Hekate home screen](docs/screenshots/01-home.png)

> **Version 0.1.0 is a prototype.** It is compiled and tested on a PC, but not yet on a real Switch. Try it with an empty SD card first.

[Explore the full screenshot gallery](docs/GALLERY.md)

## Installation

The SD card is not formatted and the RCM loader stays as it is.

**You need** a first generation Switch that boots through RCM, a jig, an RCM loader with hekate (about 4.9 or later), an SD card with FAT32 or exFAT, and [DMC-Hekate-0.1.0.zip](https://github.com/DMC-Systems/DMC-Hekate/releases/download/v0.1.0/DMC-Hekate-0.1.0.zip).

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

## Interface

| Launch Center | Mod Manager |
| :---: | :---: |
| [![Launch Center](docs/screenshots/02-launch-center.png)](docs/screenshots/02-launch-center.png) | [![Mod Manager](docs/screenshots/03-mod-manager.png)](docs/screenshots/03-mod-manager.png) |

| Backup Center | Recovery Center |
| :---: | :---: |
| [![Backup Center](docs/screenshots/04-backup-center.png)](docs/screenshots/04-backup-center.png) | [![Recovery Center](docs/screenshots/05-recovery-center.png)](docs/screenshots/05-recovery-center.png) |

- Home screen with quick start, battery, temperature, free space and clock
- Touch, D-pad or stick control
- Launch Center with favorites, recently started systems, autostart and countdown
- Mod profiles per game, all mods off and on again with one tap
- Back up the configuration, check it with SHA-256 and restore it
- Checked offline updates with a way back to the previous version
- Start without mods, boot file check, SD test and diagnosis report
- File manager, payload manager and hardware monitor
- All original functions through **hekate Tools**

## How it works

```
RCM loader with hekate  →  bootloader/update.bin  →  DMC interface  →  Atmosphère, Android, Linux ...
     (unchanged)               (DMC Hekate)
```

1. The RCM loader starts the hekate stored on it, as always.
2. hekate looks for `bootloader/update.bin` on the SD card and starts it if it is newer. hekate has been able to do this since about version 4.9.
3. That file is DMC Hekate. It loads its interface from `bootloader/dmc/`.
4. Your choice is started by the original hekate code. The boot routines for the systems are unchanged.

If the DMC interface is missing or damaged, the original one starts. See [architecture](docs/ARCHITECTURE.md) (German).

## Compared to the original hekate

| | hekate 6.5.6 | DMC Hekate 0.1.0 |
| --- | --- | --- |
| Language | English | English and German, original windows stay English |
| Control | Touch, stick as pointer | also D-pad, A and B |
| Systems | Boot entries from `hekate_ipl.ini` | also favorites, recently started, creates missing entries |
| Mods | not included | Profiles per game, all mods off and on again |
| Files | microSD over USB on the PC | also a file manager on the console |
| Configuration backup | not included | back up, check with SHA-256, restore |
| Bootloader update | copy a new `update.bin` by hand | staged update is checked before it is installed, with rollback |
| Troubleshooting | Hardware info and SD benchmark | also boot file check, start without mods, diagnosis report |
| NAND and emuMMC tools | yes | the same, unchanged code |
| Proven on real consoles | **yes, for years** | **not yet** |

If you need reliability above all today, use the original hekate. It is included and can be started from the Recovery Center.

**Not possible in the bootloader:** downloading mods or updates, detecting the installed game version and backing up saves. hekate has no Wi-Fi and does not read this data. An app called **DMC Hub** for Atmosphère is planned for this. It does not exist yet.

## Development status

- **Compiled:** first stage and interface, with devkitARM.
- **Tested on a PC:** the interface with an SD card image, and the boot chain with the compiled files in a processor emulator. The hardware drivers were replaced for these tests.
- **Tested on a Switch:** nothing yet.

The pictures show the real interface code in this test environment. Readings and files in them are examples. Every function is listed in the [test status](docs/STATUS.md) (German). Please report issues here on GitHub, not to the hekate project.

## More screenshots

| Update Center | File manager |
| :---: | :---: |
| [![Update Center](docs/screenshots/06-update-center.png)](docs/screenshots/06-update-center.png) | [![File manager](docs/screenshots/07-file-manager.png)](docs/screenshots/07-file-manager.png) |

| Hardware monitor | DMC TV OS |
| :---: | :---: |
| [![Hardware monitor](docs/screenshots/08-hardware-monitor.png)](docs/screenshots/08-hardware-monitor.png) | [![DMC TV OS](docs/screenshots/09-dmc-tv-os.png)](docs/screenshots/09-dmc-tv-os.png) |

[View all screenshots at full size](docs/GALLERY.md)

## Documentation

These guides are in German.

| Area | Guide |
| --- | --- |
| Test status | [Functions and tests](docs/STATUS.md) |
| Technology | [Architecture and boot chain](docs/ARCHITECTURE.md) |
| Mods | [Mod manifest](docs/MANIFEST.md) |
| Development | [Build guide](docs/BUILD.md) |
| Original | [README of hekate](docs/README_HEKATE.md) (English) |

## Building from source

See the [build guide](docs/BUILD.md) (German).

## Disclaimer

DMC Hekate is an independent hobby project and is not affiliated with Nintendo or the hekate project. All trademarks belong to their respective owners. It contains no games, keys or DLC. Like hekate, it is licensed under the [GPLv2](LICENSE). See also [third-party components](THIRD_PARTY.md). Use at your own risk.
