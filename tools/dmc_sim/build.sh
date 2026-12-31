#!/bin/bash
# Builds the PC test runner. Needs gcc with -m32 support. Run from anywhere.
set -e
cd "$(dirname "$0")/../../nyx"
OUT=../build/sim; mkdir -p $OUT
. <(sed -n 's/^\(DMCVERSION\|[A-Z]*VERSION_[A-Z]*\)\s*:=\s*/\1=/p' ../Versions.inc)
DEF="-DNYX_LOAD_ADDR=0x81000000 -DNYX_MAGIC=0x43544347 -DNYX_VER_MJ=$NYXVERSION_MAJOR -DNYX_VER_MN=$NYXVERSION_MINOR -DNYX_VER_HF=$NYXVERSION_HOTFX -DNYX_VER_RL=0
 -DDMC_VERSION=\"$DMCVERSION\" -DDMC_BASE_MJ=$BASEVERSION_MAJOR -DDMC_BASE_MN=$BASEVERSION_MINOR -DDMC_BASE_HF=$BASEVERSION_HOTFX -DDMC_BL_MAGIC=0x43544349
 -DBDK_MINERVA_CFG_FROM_RAM -DBDK_HW_EXTRA_DEINIT -DBDK_SDMMC_EXTRA_PRINT -DGFX_INC=\"../nyx/nyx_gui/gfx/gfx.h\" -DFFCFG_INC=\"../nyx/nyx_gui/libs/fatfs/ffconf.h\""
FLAGS="-include stdint.h -m32 -O1 -g -w -fno-pie -fno-stack-protector -Dmalloc=nx_malloc -Dfree=nx_free -Dcalloc=nx_calloc -fno-strict-aliasing -std=gnu11 -fcommon $DEF -I../bdk"
SRC="nyx_gui/nyx.c nyx_gui/config.c nyx_gui/gfx/gfx.c nyx_gui/dmc/*.c nyx_gui/dmc/dmc_assets_data.S
 nyx_gui/frontend/*.c nyx_gui/libs/fatfs/diskio.c ../bdk/libs/fatfs/*.c ../bdk/storage/sd.c ../bdk/mem/heap.c
 ../bdk/utils/ini.c ../bdk/utils/dirlist.c ../bdk/utils/sprintf.c ../bdk/utils/util.c ../bdk/libs/compr/blz.c
 $(find ../bdk/libs/lvgl -name '*.c')"
build() { X=; case $1 in *util.c) X="-Dpower_set_state=real_power_set_state -Dpanic=real_panic";; */dmc_*.c) X=-fexec-charset=CP850;; esac
 F=$FLAGS; case $1 in *.S) F=-m32;; esac; gcc $F $X -c $1 -o $OUT/$(basename $1).o; }
export -f build; export FLAGS OUT
ls $SRC | xargs -P 8 -I{} bash -c 'build {}'
gcc $FLAGS -D_GNU_SOURCE -D_LARGEFILE64_SOURCE -c ../tools/dmc_sim/sim.c -o $OUT/sim.o
# Everything else is hardware access. Replace it with functions that return 0.
link() { gcc -m32 -static -no-pie -Wl,--gc-sections $OUT/*.o -o $OUT/sim "$@"; }
rm -f $OUT/stubs.o; link 2> $OUT/link.log || true
DATA="emmc_storage cal0_buf sd_power_cycle_time_start pkg2_newkern_ini1_start pkg2_newkern_ini1_end"
{ sed -n "s/.*undefined reference to \`\(.*\)'/\1/p" $OUT/link.log | sort -u | sed 's/.*/int &() { return 0; }/'; } > $OUT/stubs.c
for d in $DATA; do sed -i "s/^int $d() .*/char $d[4096];/" $OUT/stubs.c; done
gcc -m32 -w -fno-builtin -c $OUT/stubs.c -o $OUT/stubs.o
link; echo "stubs: $(wc -l < $OUT/stubs.c)"
