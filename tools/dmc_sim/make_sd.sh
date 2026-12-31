#!/bin/bash
# Creates a test card. Usage: make_sd.sh <folder with the release files> <image>
set -e
SD=$1; IMG=$2; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cp -r "$SD"/. $T/
mkdir -p $T/bootloader/ini $T/bootloader/payloads $T/atmosphere/{config,crash_reports} $T/emuMMC $T/Nintendo/Contents $T/switch $T/Bilder
cat > $T/bootloader/hekate_ipl.ini <<X
[config]
autoboot=0
autoboot_list=0
bootwait=3
backlight=100
noticker=0
autohosoff=0
autonogc=1
updater2p=1
bootprotect=0

{------ Atmosphere ------}
[Atmosphère emuMMC]
pkg3=atmosphere/package3
kip1patch=nosigpatch
emummcforce=1
icon=bootloader/res/icon_switch.bmp

[Atmosphère sysMMC]
pkg3=atmosphere/package3
emummc_force_disable=1

[Stock]
pkg3=atmosphere/package3
stock=1
emummc_force_disable=1
X
printf '[Android 11]\nl4t=1\nboot_prefixes=switchroot/android/\nid=SWR-AND\n' > $T/bootloader/ini/android.ini
printf '[Ubuntu Noble]\nl4t=1\nboot_prefixes=switchroot/ubuntu/\nid=SWR-UBN\n' > $T/bootloader/ini/ubuntu.ini
printf '[config]\nthemebg=2d2d2d\nthemecolor=167\ntimeoffset=100000\nbpmpclock=1\n' > $T/bootloader/nyx.ini
printf '[emummc]\nenabled=1\nsector=0x8000\npath=emuMMC/RAW1\nid=0x0000\nnintendo_path=emuMMC/RAW1/Nintendo\n' > $T/emuMMC/emummc.ini
head -c 180000 /dev/urandom > $T/bootloader/payloads/fusee.bin
head -c 90000  /dev/urandom > $T/bootloader/payloads/Lockpick_RCM.bin
head -c 400000 /dev/urandom > $T/bootloader/payloads/zu_gross.bin
python3 - $T/atmosphere/package3 <<X
import struct,sys
d=bytearray(8192); struct.pack_into('<I',d,4,0x100)
struct.pack_into('<8I',d,0x100,0x30535346,8192,0,0,0,0x16000000,(1<<24)|(9<<16)|(5<<8),0)
open(sys.argv[1],'wb').write(d)
X
MK=$T/atmosphere/contents/0100152000022000/romfs/Course; mkdir -p $MK; echo eins > $MK/a.szs; echo zwei > $MK/b.szs
printf '[mod]\nname=DMC Expansion\nversion=0.3.0\ngame_version=3.0.5\n' > $T/atmosphere/contents/0100152000022000/dmc_mod.ini
P=$T/dmc/mods/0100152000022000/Testversion/romfs; mkdir -p $P; echo test > $P/t.szs
mkdir -p $T/atmosphere/contents/420000000007E51A $T/atmosphere/contents/01007EF00011E000/romfs; echo z > $T/atmosphere/contents/01007EF00011E000/romfs/z
printf 'Atmosphère Crash Report (v1.7):\nResult: 0xCAFE\n\nProcess Info:\n    Process Name: Application\n' > $T/atmosphere/crash_reports/01735600000_0100152000022000.log
mkdir -p $T/backup/a1b2c3d4; head -c 4194304 /dev/zero > $T/backup/a1b2c3d4/BOOT0; cp $T/backup/a1b2c3d4/BOOT0 $T/backup/a1b2c3d4/BOOT1
for i in $(seq 1 130); do echo $i > "$T/Bilder/Foto $(printf %03d $i).txt"; done
printf 'x' > "$T/Bilder/Müll & Größe.txt"
rm -f "$IMG"; truncate -s 6G "$IMG"
sfdisk -q "$IMG" <<X
label: gpt
start=2048, size=8388608, name=hos_data
start=8390656, size=65536, name=boot
size=2097152, name=super
name=userdata
X
mkfs.fat -F 32 -s 64 -n SWITCH --offset 2048 "$IMG" 4194304 >/dev/null
export MTOOLS_SKIP_CHECK=1
mcopy -i "$IMG@@1M" -s -Q $T/* ::/
