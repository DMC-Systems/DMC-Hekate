/*
 * DMC Hekate - runs the real Nyx/DMC code on a PC for tests
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * Usage: sim <sd image> < script
 * The memory map of the console is mapped at the same addresses. Only the
 * hardware drivers are replaced. Time is virtual, 5 ms for each GUI loop.
 *
 * Script: wait <ms> | tap <x> <y> | key <left|right|up|down|a|b> | shot <file>
 */

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#define usleep libc_usleep
#include <unistd.h>
#undef usleep
#include <sys/mman.h>
#include <sys/syscall.h>

#undef bool
#include <bdk.h>
#include "../../nyx/nyx_gui/config.h"

static int img_fd;
static u32 now_us = 1000000;
static u32 img_secs;

/* --- Script --- */

enum { S_IDLE, S_WAIT, S_TAP, S_KEY };
static int state = S_IDLE;
static u32 until, tx, ty;
static char key[16];

static int read_line(char *out, u32 max)
{
	u32 n = 0;
	char c;
	while (syscall(SYS_read, 0, &c, 1) == 1)
	{
		if (c == '\n')
			break;
		if (n < max - 1)
			out[n++] = c;
		out[n] = 0;
	}
	out[n] = 0;
	return n || c == '\n';
}

static void shot(const char *path)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	syscall(SYS_write, fd, (void *)NYX_FB2_ADDRESS, 1280 * 720 * 4);
	close(fd);
}

static void script()
{
	char line[256];

	if (state != S_IDLE)
	{
		if ((s32)(now_us / 1000 - until) < 0)
			return;
		if (state == S_TAP || state == S_KEY) // Pause after the release.
		{
			state = S_WAIT;
			until = now_us / 1000 + 200;
			return;
		}
		state = S_IDLE;
	}

	line[0] = 0;
	if (!read_line(line, sizeof(line)))
	{
		dprintf(1, "sim: end\n");
		_exit(0);
	}

	char a[200];
	if (sscanf(line, "wait %u", &until) == 1)
	{
		until += now_us / 1000;
		state = S_WAIT;
	}
	else if (sscanf(line, "tap %u %u", &tx, &ty) == 2)
	{
		until = now_us / 1000 + 120;
		state = S_TAP;
	}
	else if (sscanf(line, "key %15s", key) == 1)
	{
		until = now_us / 1000 + 120;
		state = S_KEY;
	}
	else if (sscanf(line, "shot %199s", a) == 1)
		shot(a);
}

int touch_poll(touch_event_t *ev)
{
	ev->touch  = state == S_TAP;
	ev->finger = ev->touch;
	if (ev->touch)
	{
		ev->x = tx;
		ev->y = ty;
	}
	return 0;
}

jc_gamepad_rpt_t *joycon_poll()
{
	static jc_gamepad_rpt_t pad;
	memset(&pad, 0, sizeof(pad));
	pad.conn_l = pad.conn_r = 1;
	pad.lstick_x = pad.lstick_y = pad.rstick_x = pad.rstick_y = 0x800;
	if (state == S_KEY)
	{
		pad.left  = !strcmp(key, "left");
		pad.right = !strcmp(key, "right");
		pad.up    = !strcmp(key, "up");
		pad.down  = !strcmp(key, "down");
		pad.a     = !strcmp(key, "a");
		pad.b     = !strcmp(key, "b");
	}
	return &pad;
}

/* --- Time --- */

u32  get_tmr_us() { return now_us; }
u32  get_tmr_ms() { return now_us / 1000; }
u32  get_tmr_s()  { return now_us / 1000000; }
void usleep(u32 us) { now_us += us; }
void msleep(u32 ms) { now_us += ms * 1000; }

void minerva_change_freq(minerva_freq_t freq)
{
	if (freq == FREQ_1600) // Called once for each GUI loop.
	{
		now_us += 5000;
		script();
	}
}

/* --- Storage --- */

int sdmmc_get_sd_inserted() { return 1; }

int sdmmc_storage_init_sd(sdmmc_storage_t *s, sdmmc_t *sdmmc, u32 width, u32 type)
{
	s->sec_cnt = img_secs;
	s->initialized = 1;
	return 0;
}

static int io(sdmmc_storage_t *s, u32 sector, u32 num, void *buf, int wr)
{
	if (s != &sd_storage)
		return 1;
	off64_t ofs = (off64_t)sector * 512;
	u32 size = num * 512;
	now_us += size / 80; // About 80 MB/s.
	int n = wr ? pwrite64(img_fd, buf, size, ofs) : pread64(img_fd, buf, size, ofs);
	return n != (int)size;
}

int sdmmc_storage_read(sdmmc_storage_t *s, u32 sector, u32 num, void *buf)  { return io(s, sector, num, buf, 0); }
int sdmmc_storage_write(sdmmc_storage_t *s, u32 sector, u32 num, void *buf) { return io(s, sector, num, buf, 1); }

/* --- Values --- */

int max17050_get_property(enum MAX17050_reg reg, int *value)
{
	switch (reg)
	{
	case MAX17050_RepSOC:    *value = 82 << 8; break;
	case MAX17050_VCELL:     *value = 4012; break;
	case MAX17050_Current:   *value = -356000; break;
	case MAX17050_TEMP:      *value = 287; break;
	case MAX17050_FullCAP:   *value = 4021000; break;
	case MAX17050_DesignCap: *value = 4310000; break;
	default: *value = 0;
	}
	return 0;
}

int  bq24193_get_property(enum BQ24193_reg_prop prop, int *value) { *value = 0; return 0; }
u16  tmp451_get_soc_temp(bool intenger) { return intenger ? 38 : (38 << 8) | 50; }
u16  tmp451_get_pcb_temp(bool intenger) { return intenger ? 33 : 33 << 8; }
void fan_get_speed(u32 *duty, u32 *rpm) { *duty = 47; *rpm = 2150; }

void max77620_rtc_get_time_adjusted(rtc_time_t *t)
{
	memset(t, 0, sizeof(*t));
	t->year = 2026; t->month = 12; t->day = 31; t->hour = 20; t->min = 15;
	t->sec = (now_us / 1000000) % 60;
}

/* --- SHA-256, done by the security engine on the console --- */

static u32 ror(u32 v, u32 n) { return v >> n | v << (32 - n); }

int se_sha_hash_256_oneshot(void *hash, const void *src, u32 size)
{
	static const u32 k[64] = {
		0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
		0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
		0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
		0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
	u32 h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
	const u8 *p = src;
	u32 total = (size + 9 + 63) / 64;
	for (u32 b = 0; b < total; b++)
	{
		u8 blk[64];
		u32 w[64], v[8];
		for (u32 i = 0; i < 64; i++)
		{
			u32 pos = b * 64 + i;
			blk[i] = pos < size ? p[pos] : pos == size ? 0x80 : 0;
		}
		if (b == total - 1)
			for (u32 i = 0; i < 8; i++)
				blk[56 + i] = (u8)(((u64)size * 8) >> (56 - 8 * i));
		for (u32 i = 0; i < 16; i++)
			w[i] = blk[i * 4] << 24 | blk[i * 4 + 1] << 16 | blk[i * 4 + 2] << 8 | blk[i * 4 + 3];
		for (u32 i = 16; i < 64; i++)
			w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10);
		memcpy(v, h, 32);
		for (u32 i = 0; i < 64; i++)
		{
			u32 t1 = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
			u32 t2 = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
			memmove(v + 1, v, 28);
			v[4] += t1;
			v[0] = t1 + t2;
		}
		for (u32 i = 0; i < 8; i++)
			h[i] += v[i];
	}
	for (u32 i = 0; i < 32; i++)
		((u8 *)hash)[i] = h[i / 4] >> (24 - 8 * (i % 4));
	return 0;
}

/* --- Exits: say what would be started --- */

void hw_deinit(bool coreboot)
{
	boot_cfg_t *b = (boot_cfg_t *)(((nyx_storage_t *)NYX_STORAGE_ADDR)->hekate + 0x94);
	const u8 *pl = (u8 *)0xC0000000 + 0xA0;
	dprintf(1, "sim: leave nyx. boot_cfg=%02X autoboot=%d list=%d payload=%02X%02X%02X%02X skip_update=%d payload_boot_cfg=%02X\n",
		b->boot_cfg, b->autoboot, b->autoboot_list, pl[0], pl[1], pl[2], pl[3], !!(EMC(EMC_SCRATCH0) & EMC_HEKA_UPD), pl[0x94]);
	_exit(0);
}

void power_set_state(power_state_t s)
{
	dprintf(1, "sim: power state %d\n", s);
	_exit(0);
}

u8 btn_wait() { dprintf(1, "sim: fatal screen\n"); _exit(3); }

int emmc_initialize(bool power_cycle) { return 1; }
u32 emmc_get_mode() { return EMMC_MMC_HS400; }

char *itoa(int val, char *str, int base)
{
	if (base == 16)
		sprintf(str, "%x", val);
	else
		sprintf(str, "%d", val);
	return str;
}

extern void ipl_main();
int main(int argc, char **argv)
{
	static const u32 maps[][2] = { { 0x40000000, 0x40000 }, { 0x50000000, 0x1000000 }, { 0x60000000, 0x100000 }, { 0x70000000, 0x100000 }, { 0x80000000, 0x77A00000 } };
	for (u32 i = 0; i < sizeof(maps) / sizeof(maps[0]); i++)
		if (mmap((void *)maps[i][0], maps[i][1], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) == MAP_FAILED)
		{
			dprintf(2, "sim: can't map %08X\n", maps[i][0]);
			return 2;
		}

	img_fd = open64(argv[1], O_RDWR);
	if (img_fd < 0)
		return 2;
	img_secs = lseek64(img_fd, 0, SEEK_END) / 512;

	ipl_main();
	return 0;
}
