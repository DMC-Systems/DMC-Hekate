#!/bin/bash
# Creates the release packages after "make".
# Usage: make_release.sh <official hekate release zip> <output folder>
#
# The files in bootloader/sys and bootloader/res come unmodified from the
# official release, so that the original interface stays complete.
set -e
ZIP=$(realpath "$1"); mkdir -p "$2"; OUT=$(realpath "$2")
cd "$(dirname "$0")/../.."
VER=$(sed -n 's/^DMCVERSION\s*:=\s*//p' Versions.inc)
BASE=$(sed -n 's/^BASEVERSION_[A-Z]*\s*:=\s*//p' Versions.inc | paste -sd.)

# Official release this version is based on.
echo "$(cat tools/dmc_release/hekate_base.sha256)  $ZIP" | sha256sum -c --quiet

T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir "$T/orig" "$T/sd"
unzip -q "$ZIP" -d "$T/orig"
STOCK=$T/orig/hekate_ctcaer_$BASE.bin
[ -f "$STOCK" ]

cp -r "$T/orig/bootloader" "$T/sd/"
mkdir -p "$T/sd/bootloader/dmc"
cp output/hekate.bin           "$T/sd/bootloader/update.bin"
cp output/nyx.bin              "$T/sd/bootloader/dmc/nyx.bin"
cp "$T/orig/bootloader/sys/res.pak" "$T/sd/bootloader/dmc/res.pak"
cp "$STOCK"                    "$T/sd/bootloader/dmc/hekate_original.bin"
cp LICENSE                     "$T/sd/bootloader/dmc/LICENSE.txt"
cp THIRD_PARTY.md              "$T/sd/bootloader/dmc/THIRD_PARTY.txt"
chmod -R u=rwX,go=rX "$T/sd"

# Offline update for people who have DMC Hekate already.
U=$T/upd/dmc/updates/dmc-hekate; mkdir -p "$U"
cp "$T/sd/bootloader/update.bin" "$T/sd/bootloader/dmc/nyx.bin" "$T/sd/bootloader/dmc/res.pak" "$U/"
{ echo "[update]"; echo "version=$VER"; for f in update.bin nyx.bin res.pak; do echo "$f=$(sha256sum "$U/$f" | cut -d' ' -f1)"; done; } > "$U/update.ini"

rm -f "$OUT"/DMC-Hekate-"$VER"*.zip
(cd "$T/sd"  && zip -qrX "$OUT/DMC-Hekate-$VER.zip" .)
(cd "$T/upd" && zip -qrX "$OUT/DMC-Hekate-$VER-update.zip" .)
(cd "$OUT" && sha256sum DMC-Hekate-"$VER"*.zip > SHA256SUMS.txt)
rm -rf "$OUT/sd"; [ -z "$KEEP_TREE" ] || cp -r "$T/sd" "$OUT/sd"
ls -l "$OUT"
