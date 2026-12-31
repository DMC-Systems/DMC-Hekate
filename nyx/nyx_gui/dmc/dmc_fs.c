/*
 * DMC Hekate - file helpers
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#define COPY_BUF_SZ SZ_1M

bool dmc_exists(const char *path)
{
	return f_stat(path, NULL) == FR_OK;
}

bool dmc_is_dir(const char *path)
{
	FILINFO *fno = malloc(sizeof(FILINFO));
	bool res = f_stat(path, fno) == FR_OK && (fno->fattrib & AM_DIR);
	free(fno);

	return res;
}

int dmc_mkdirs(const char *path)
{
	char *tmp = malloc(DMC_PATH_MAX);
	int res = FR_OK;

	strcpy(tmp, path);
	for (char *c = tmp + 1; ; c++)
	{
		if (*c != '/' && *c)
			continue;

		bool last = !*c;
		*c = 0;
		res = f_mkdir(tmp);
		if (res == FR_EXIST)
			res = FR_OK;
		if (res || last)
			break;
		*c = '/';
	}
	free(tmp);

	return res;
}

int dmc_copy_file(const char *src, const char *dst)
{
	// Write to a temporary name first, so that a power loss can't leave half a file behind.
	FIL *in   = malloc(sizeof(FIL));
	FIL *out  = malloc(sizeof(FIL));
	char *tmp = malloc(DMC_PATH_MAX);
	u8 *buf   = malloc(COPY_BUF_SZ);
	int res;

	s_printf(tmp, "%s.dmctmp", dst);

	res = f_open(in, src, FA_READ);
	if (res)
		goto out;

	if (f_size(in) + SZ_1M > dmc_sd_free())
	{
		f_close(in);
		res = FR_DENIED;
		goto out;
	}

	res = f_open(out, tmp, FA_WRITE | FA_CREATE_ALWAYS);
	if (res)
	{
		f_close(in);
		goto out;
	}

	u64 left = f_size(in);
	while (left && !res)
	{
		UINT chunk = MIN(left, COPY_BUF_SZ);
		UINT done = 0;
		res = f_read(in, buf, chunk, &done);
		if (!res && done != chunk)
			res = FR_DISK_ERR;
		if (!res)
			res = f_write(out, buf, chunk, &done);
		if (!res && done != chunk)
			res = FR_DISK_ERR;
		left -= chunk;
	}

	f_close(in);
	int close_res = f_close(out);
	if (!res)
		res = close_res;

	if (!res)
	{
		f_unlink(dst); // Might not exist.
		res = f_rename(tmp, dst);
	}
	else
		f_unlink(tmp);

out:
	free(buf);
	free(tmp);
	free(out);
	free(in);

	return res;
}

typedef int (*walk_cb_t)(const char *path, FILINFO *fno, void *arg);

// Calls cb for every entry below path. Files first inside each folder, folders after their content.
static int _walk(char *path, walk_cb_t cb, void *arg, u32 depth)
{
	if (depth > 24)
		return FR_INVALID_NAME;

	DIR *dir = malloc(sizeof(DIR));
	FILINFO *fno = malloc(sizeof(FILINFO));
	u32 len = strlen(path);

	int res = f_opendir(dir, path);
	if (!res)
	{
		while (!(res = f_readdir(dir, fno)) && fno->fname[0])
		{
			if (len + strlen(fno->fname) + 2 >= DMC_PATH_MAX)
			{
				res = FR_INVALID_NAME;
				break;
			}

			path[len] = '/';
			strcpy(path + len + 1, fno->fname);

			if (fno->fattrib & AM_DIR)
				res = _walk(path, cb, arg, depth + 1);
			if (!res)
				res = cb(path, fno, arg);

			path[len] = 0;
			if (res)
				break;
		}
		f_closedir(dir);
	}
	free(fno);
	free(dir);

	return res;
}

static int _walk_path(const char *path, walk_cb_t cb, void *arg)
{
	char *tmp = malloc(DMC_PATH_MAX);
	strcpy(tmp, path);
	int res = _walk(tmp, cb, arg, 0);
	free(tmp);

	return res;
}

static int _cb_delete(const char *path, FILINFO *fno, void *arg)
{
	if (fno->fattrib & AM_RDO)
		f_chmod(path, 0, AM_RDO);

	return f_unlink(path);
}

int dmc_delete_tree(const char *path)
{
	if (dmc_is_dir(path))
	{
		int res = _walk_path(path, _cb_delete, NULL);
		if (res)
			return res;
	}

	return f_unlink(path);
}

typedef struct _copy_ctx_t
{
	u32 src_len;
	const char *dst;
	char *out;
} copy_ctx_t;

static int _cb_copy(const char *path, FILINFO *fno, void *arg)
{
	copy_ctx_t *ctx = arg;

	if (strlen(ctx->dst) + strlen(path + ctx->src_len) + 8 >= DMC_PATH_MAX)
		return FR_INVALID_NAME;

	s_printf(ctx->out, "%s%s", ctx->dst, path + ctx->src_len);
	if (fno->fattrib & AM_DIR)
		return dmc_mkdirs(ctx->out);

	// Create the parent folder.
	char *slash = strrchr(ctx->out, '/');
	*slash = 0;
	int res = dmc_mkdirs(ctx->out);
	*slash = '/';

	return res ? res : dmc_copy_file(path, ctx->out);
}

int dmc_copy_tree(const char *src, const char *dst)
{
	if (!dmc_is_dir(src))
		return dmc_copy_file(src, dst);

	// Never copy a folder into itself.
	u32 len = strlen(src);
	if (!strncmp(src, dst, len) && (dst[len] == '/' || !dst[len]))
		return FR_INVALID_PARAMETER;

	int res = dmc_mkdirs(dst);
	if (res)
		return res;

	copy_ctx_t ctx = { .src_len = len, .dst = dst, .out = malloc(DMC_PATH_MAX) };
	res = _walk_path(src, _cb_copy, &ctx);
	free(ctx.out);

	return res;
}

typedef struct _size_ctx_t
{
	u64 size;
	u32 files;
} size_ctx_t;

static int _cb_size(const char *path, FILINFO *fno, void *arg)
{
	size_ctx_t *ctx = arg;
	if (!(fno->fattrib & AM_DIR))
	{
		ctx->size += fno->fsize;
		ctx->files++;
	}

	return FR_OK;
}

int dmc_tree_size(const char *path, u64 *size, u32 *files)
{
	size_ctx_t ctx = { 0 };
	int res = _walk_path(path, _cb_size, &ctx);
	*size  = ctx.size;
	*files = ctx.files;

	return res;
}

int dmc_sha256_file(const char *path, char *hex, u32 *size)
{
	u32 fsize = 0;
	u8 hash[SE_SHA_256_SIZE];

	// The hash engine takes less than 16 MB at once. Enough for boot files and configs.
	FILINFO *fno = malloc(sizeof(FILINFO));
	int res = f_stat(path, fno);
	if (!res && fno->fsize >= SZ_16M)
		res = FR_NOT_ENOUGH_CORE;
	bool empty = !res && !fno->fsize;
	free(fno);
	if (res)
		return res;

	if (empty)
	{
		strcpy(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
		if (size)
			*size = 0;
		return FR_OK;
	}

	u8 *buf = sd_file_read(path, &fsize);
	if (!buf)
		return FR_DISK_ERR;

	if (se_sha_hash_256_oneshot(hash, buf, fsize))
		res = FR_INT_ERR;
	free(buf);

	static const char digits[] = "0123456789abcdef";
	for (u32 i = 0; i < SE_SHA_256_SIZE; i++)
	{
		hex[i * 2]     = digits[hash[i] >> 4];
		hex[i * 2 + 1] = digits[hash[i] & 0xF];
	}
	hex[SE_SHA_256_SIZE * 2] = 0;
	if (size)
		*size = fsize;

	return res;
}

void dmc_timestamp(char *out)
{
	rtc_time_t t;
	max77620_rtc_get_time_adjusted(&t);
	s_printf(out, "%04d-%02d-%02d_%02d%02d%02d", t.year, t.month, t.day, t.hour, t.min, t.sec);
}

void dmc_size_str(char *out, u64 bytes)
{
	static const char *units[] = { "KB", "MB", "GB", "TB" };

	if (bytes < 1000)
	{
		s_printf(out, "%d B", (u32)bytes);
		return;
	}

	u32 unit = 0;
	u64 val  = bytes * 10 >> 10;
	while (val >= 10000 && unit < 3)
	{
		val >>= 10;
		unit++;
	}
	u32 tenths = (u32)val;

	const char *point = dmc_cfg.english ? "." : ",";
	if (tenths >= 1000)
		s_printf(out, "%d %s", tenths / 10, units[unit]);
	else
		s_printf(out, "%d%s%d %s", tenths / 10, point, tenths % 10, units[unit]);
}

u64 dmc_sd_free()
{
	// The free cluster count is not trusted from FSINFO. Scan once per mount, then FatFs keeps it up to date.
	DWORD clst = 0;
	FATFS *fs = NULL;
	if (f_getfree("", &clst, &fs))
		return 0;

	return (u64)clst * sd_fs.csize * SD_BLOCKSIZE;
}

// Files from a PC are UTF-8, fonts and file names are CP850. Converts in place.
void dmc_from_utf8(char *text)
{
	static const u16 cp850[128] = {
		0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
		0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
		0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
		0x00FF, 0x00D6, 0x00DC, 0x00F8, 0x00A3, 0x00D8, 0x00D7, 0x0192,
		0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
		0x00BF, 0x00AE, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
		0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x00C1, 0x00C2, 0x00C0,
		0x00A9, 0x2563, 0x2551, 0x2557, 0x255D, 0x00A2, 0x00A5, 0x2510,
		0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x00E3, 0x00C3,
		0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x00A4,
		0x00F0, 0x00D0, 0x00CA, 0x00CB, 0x00C8, 0x0131, 0x00CD, 0x00CE,
		0x00CF, 0x2518, 0x250C, 0x2588, 0x2584, 0x00A6, 0x00CC, 0x2580,
		0x00D3, 0x00DF, 0x00D4, 0x00D2, 0x00F5, 0x00D5, 0x00B5, 0x00FE,
		0x00DE, 0x00DA, 0x00DB, 0x00D9, 0x00FD, 0x00DD, 0x00AF, 0x00B4,
		0x00AD, 0x00B1, 0x2017, 0x00BE, 0x00B6, 0x00A7, 0x00F7, 0x00B8,
		0x00B0, 0x00A8, 0x00B7, 0x00B9, 0x00B3, 0x00B2, 0x25A0, 0x00A0,
	};

	u8 *in = (u8 *)text, *out = (u8 *)text;
	while (*in)
	{
		u32 len = (*in & 0xE0) == 0xC0 ? 2 : (*in & 0xF0) == 0xE0 ? 3 : (*in & 0xF8) == 0xF0 ? 4 : 1;
		u32 code = *in & (0xFF >> (len + 1));
		bool valid = len > 1;
		for (u32 i = 1; i < len && valid; i++)
		{
			valid = (in[i] & 0xC0) == 0x80; // Stops at the terminator, too.
			code = code << 6 | (in[i] & 0x3F);
		}
		if (!valid) // ASCII or CP850 already.
		{
			*out++ = *in++;
			continue;
		}

		u8 c = '?';
		for (u32 i = 0; i < 128; i++)
			if (cp850[i] == code)
				c = 128 + i;
		*out++ = c;
		in += len;
	}
	*out = 0;
}

bool dmc_ini_get(const char *path, const char *section, const char *key, char *out, u32 max)
{
	bool found = false;
	LIST_INIT(secs);

	if (ini_parse(&secs, path, false))
		return false;

	LIST_FOREACH_ENTRY(ini_sec_t, sec, &secs, link)
	{
		if (sec->type != INI_CHOICE || strcmp(sec->name, section))
			continue;

		LIST_FOREACH_ENTRY(ini_kv_t, kv, &sec->kvs, link)
		{
			if (!found && !strcmp(kv->key, key))
			{
				strncpy(out, kv->val, max - 1);
				out[max - 1] = 0;
				dmc_from_utf8(out);
				found = true;
			}
		}
	}
	ini_free(&secs);

	return found;
}

static char _lower(char c)
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

bool dmc_strcasestr(const char *text, const char *part)
{
	for (; *text; text++)
	{
		u32 i = 0;
		while (part[i] && _lower(text[i]) == _lower(part[i]))
			i++;
		if (!part[i])
			return true;
	}

	return false;
}
