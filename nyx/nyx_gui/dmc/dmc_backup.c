/*
 * DMC Hekate - Backup Center
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#include "../frontend/gui_emmc_tools.h"
#include "../frontend/gui_emummc_tools.h"
#include "../frontend/gui_tools.h"

/*
 * A configuration backup is a folder dmc/backups/config/<date>/ with a copy
 * of every file and files.txt, one line per file: <sha256> <path>
 */

static const char *cfg_files[] = {
	"bootloader/hekate_ipl.ini",
	"bootloader/nyx.ini",
	"bootloader/patches.ini",
	DMC_NYX_INI,
	DMC_CFG_PATH,
	"exosphere.ini",
	"emuMMC/emummc.ini",
};
static const char *cfg_dirs[] = { "bootloader/ini", "atmosphere/config", "atmosphere/hosts" };

static char sel_dir[96];

static int _add_file(FIL *list, const char *dir, const char *path)
{
	char hex[72];
	char *dst  = malloc(DMC_PATH_MAX);
	char *line = malloc(DMC_PATH_MAX + 80);

	int res = dmc_sha256_file(path, hex, NULL);
	if (!res)
	{
		s_printf(dst, "%s/%s", dir, path);
		char *slash = strrchr(dst, '/');
		*slash = 0;
		res = dmc_mkdirs(dst);
		*slash = '/';
	}
	if (!res)
		res = dmc_copy_file(path, dst);
	if (!res)
	{
		s_printf(line, "%s %s\n", hex, path);
		res = f_puts(line, list) < 0 ? FR_DISK_ERR : FR_OK;
	}
	free(line);
	free(dst);

	return res;
}

// Expects a mounted card. Returns the folder in dir.
static int _create(char *dir, u32 *files)
{
	char stamp[32], path[160];
	FIL fp;

	dmc_timestamp(stamp);
	s_printf(dir, DMC_BACKUP_DIR"/%s", stamp);
	*files = 0;

	int res = dmc_mkdirs(dir);
	if (res)
		return res;

	s_printf(path, "%s/files.txt", dir);
	res = f_open(&fp, path, FA_WRITE | FA_CREATE_ALWAYS);
	if (res)
		return res;

	for (u32 i = 0; i < ARRAY_SIZE(cfg_files) && !res; i++)
	{
		if (!dmc_exists(cfg_files[i]))
			continue;
		res = _add_file(&fp, dir, cfg_files[i]);
		(*files)++;
	}
	for (u32 i = 0; i < ARRAY_SIZE(cfg_dirs) && !res; i++)
	{
		dirlist_t *l = dirlist(cfg_dirs[i], NULL, 0);
		for (u32 k = 0; l && k < DIR_MAX_ENTRIES && l->name[k] && !res; k++)
		{
			char *src = malloc(DMC_PATH_MAX);
			s_printf(src, "%s/%s", cfg_dirs[i], l->name[k]);
			res = _add_file(&fp, dir, src);
			free(src);
			(*files)++;
		}
		free(l);
	}
	int close_res = f_close(&fp);

	return res ? res : close_res;
}

// Calls for every listed file. restore false: only compare the checksums.
static int _process(const char *dir, bool restore, u32 *files)
{
	char path[160], hex[72];
	FIL fp;

	*files = 0;
	s_printf(path, "%s/files.txt", dir);
	int res = f_open(&fp, path, FA_READ);
	if (res)
		return res;

	char *line = malloc(DMC_PATH_MAX);
	char *src  = malloc(DMC_PATH_MAX);
	while (!res && f_gets(line, DMC_PATH_MAX, &fp))
	{
		u32 len = strlen(line);
		if (len && line[len - 1] == '\n')
			line[--len] = 0;
		if (len < 66 || line[64] != ' ' || strstr(line, ".."))
		{
			res = FR_INVALID_PARAMETER;
			break;
		}
		line[64] = 0;
		char *target = line + 65;
		s_printf(src, "%s/%s", dir, target);

		if (!restore)
		{
			res = dmc_sha256_file(src, hex, NULL);
			if (!res && strcmp(hex, line))
				res = FR_INT_ERR;
		}
		// The emuMMC may live at another place now. An old emummc.ini would point to wrong sectors.
		else if (strcmp(target, "emuMMC/emummc.ini"))
		{
			char *slash = strrchr(target, '/');
			if (slash)
			{
				*slash = 0;
				res = dmc_mkdirs(target);
				*slash = '/';
			}
			if (!res)
				res = dmc_copy_file(src, target);
		}
		(*files)++;
	}
	free(src);
	free(line);
	f_close(&fp);

	return res;
}

static void _open(void *arg)
{
	dmc_open_backup();
}

static lv_res_t _create_action(lv_obj_t *btn)
{
	char dir[96], txt[128];
	u32 files = 0;

	if (sd_mount())
		return LV_RES_OK;
	dmc_busy(TR("Konfiguration wird gesichert ...", "Backing up the configuration ..."));
	int res = _create(dir, &files);
	if (!res)
		res = _process(dir, false, &files);
	dmc_busy_end();
	sd_unmount();

	dmc_page_reopen(_open);
	if (res)
		s_printf(txt, TR("Sicherung fehlgeschlagen (Fehler %d)", "Backup failed (error %d)"), res);
	else
		s_printf(txt, TR("%d Dateien gesichert und geprüft", "%d files backed up and verified"), files);
	dmc_toast(res ? DC_ERR : DC_OK, txt);

	return LV_RES_INV;
}

static lv_res_t _verify_action(lv_obj_t *btn)
{
	char txt[128];
	u32 files = 0;

	if (sd_mount())
		return LV_RES_OK;
	int res = _process(sel_dir, false, &files);
	sd_unmount();

	if (res)
		s_printf(txt, TR("Die Sicherung ist beschädigt (Datei %d)", "The backup is damaged (file %d)"), files);
	else
		s_printf(txt, TR("In Ordnung: %d Dateien geprüft", "All good: %d files verified"), files);
	dmc_toast(res ? DC_ERR : DC_OK, txt);

	return LV_RES_OK;
}

static void _restore_ok(void *arg)
{
	char dir[96];
	u32 files = 0;

	if (sd_mount())
		return;
	dmc_busy(TR("Konfiguration wird wiederhergestellt ...", "Restoring the configuration ..."));
	int res = _process(sel_dir, false, &files); // Check everything before the first write.
	const char *err = TR("Die Sicherung ist beschädigt. Es wurde nichts verändert.", "The backup is damaged. Nothing was changed.");
	if (!res)
	{
		res = _create(dir, &files);
		err = TR("Der aktuelle Stand konnte nicht gesichert werden. Es wurde nichts verändert.", "Could not back up the current state. Nothing was changed.");
	}
	if (!res)
	{
		res = _process(sel_dir, true, &files);
		err = TR("Wiederherstellung unvollständig. Der vorige Stand liegt als neueste Sicherung bereit.", "Restore is incomplete. The previous state is the newest backup.");
	}
	sd_unmount();

	if (res)
	{
		dmc_busy_end();
		dmc_dialog(TR("Fehler", "Error"), err, NULL, NULL, NULL);
		return;
	}

	// Settings in memory are old now and must not be written again. Reload everything.
	dmc_busy(TR("Wiederhergestellt. DMC Hekate startet neu ...", "Restored. DMC Hekate restarts ..."));
	msleep(1500);
	nyx_dmc_reload(NULL);
}

static lv_res_t _restore_action(lv_obj_t *btn)
{
	dmc_dialog(TR("Konfiguration wiederherstellen?", "Restore configuration?"),
		TR("Bootkonfiguration und Atmosphère-Einstellungen werden ersetzt. Der aktuelle Stand wird vorher gesichert. "
		   "Die emuMMC-Zuordnung bleibt, wie sie ist.",
		   "Boot configuration and Atmosphère settings are replaced. The current state is backed up first. "
		   "The emuMMC assignment stays as it is."), TR("Wiederherstellen", "Restore"), _restore_ok, NULL);

	return LV_RES_OK;
}

static void _delete_ok(void *arg)
{
	if (sd_mount())
		return;
	int res = dmc_delete_tree(sel_dir);
	sd_unmount();
	dmc_page_close();
	dmc_page_reopen(_open);
	if (res)
		dmc_toast(DC_ERR, TR("Löschen fehlgeschlagen", "Deleting failed"));
}

static lv_res_t _delete_action(lv_obj_t *btn)
{
	dmc_dialog(TR("Sicherung löschen?", "Delete backup?"), sel_dir, TR("Löschen", "Delete"), _delete_ok, NULL);

	return LV_RES_OK;
}

static dirlist_t *backups = NULL;

// 2026-12-31_104500 to a readable date.
static void _date_str(char *out, const char *name)
{
	if (strlen(name) != 17 || name[10] != '_')
		strcpy(out, name);
	else if (dmc_cfg.english)
		s_printf(out, "%c%c%c%c-%c%c-%c%c, %c%c:%c%c", name[0], name[1], name[2], name[3], name[5], name[6], name[8], name[9], name[11], name[12], name[13], name[14]);
	else
		s_printf(out, "%c%c.%c%c.%c%c%c%c, %c%c:%c%c Uhr", name[8], name[9], name[5], name[6], name[0], name[1], name[2], name[3], name[11], name[12], name[13], name[14]);
}

static lv_res_t _entry_action(lv_obj_t *btn)
{
	char title[64];
	const char *name = backups->name[lv_obj_get_free_num(btn)];

	s_printf(sel_dir, DMC_BACKUP_DIR"/%s", name);
	_date_str(title, name);
	lv_obj_t *body = dmc_page_open(ICO_ARCHIVE, title, NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 610);
	dmc_row(list, ICO_ROTATE_CCW, TR("Wiederherstellen", "Restore"), TR("Der aktuelle Stand wird vorher gesichert", "The current state is backed up first"), NULL, 0, _restore_action, 0);
	dmc_row(list, ICO_SHIELD, TR("Prüfen", "Verify"), TR("Vergleicht alle Prüfsummen", "Compares all checksums"), NULL, 0, _verify_action, 0);
	dmc_row(list, ICO_TRASH_2, TR("Löschen", "Delete"), sel_dir, NULL, 0, _delete_action, 0);

	return LV_RES_OK;
}

static lv_res_t _emmc_action(lv_obj_t *btn)
{
	// The original window decides between backup and restore by the button text.
	bool restore = lv_obj_get_free_num(btn);
	nyx_open_emmc_tool(restore);

	return LV_RES_OK;
}

static lv_res_t _emummc_action(lv_obj_t *btn)
{
	return create_win_emummc_tools(btn);
}

void dmc_open_backup()
{
	char title[64], sub[96], size[24], path[320];

	lv_obj_t *body = dmc_page_open(ICO_HARD_DRIVE, "Backup Center", NULL);
	dmc_button(lv_obj_get_parent(body), true, ICO_SAVE, TR("Konfiguration sichern", "Back up configuration"), 860, 18, 380, _create_action);

	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
	dmc_row(list, ICO_DOWNLOAD, TR("NAND sichern", "Back up NAND"), TR("BOOT0/1, SYS und USER oder komplett. Dauert je nach Karte bis zu einer Stunde", "BOOT0/1, SYS and USER or everything. Takes up to an hour"), "eMMC", DC_MUTED, _emmc_action, 0);
	dmc_row(list, ICO_UPLOAD, TR("NAND wiederherstellen", "Restore NAND"), TR("Überschreibt den internen Speicher", "Overwrites the internal storage"), "eMMC", DC_WARN, _emmc_action, 1);
	dmc_row(list, ICO_LAYERS, TR("emuMMC verwalten", "Manage emuMMC"), TR("Erstellen, umziehen und auswählen", "Create, migrate and select"), "emuMMC", DC_MUTED, _emummc_action, 0);

	if (sd_mount())
		return;

	// Full backups made by hekate: backup/<eMMC serial>/.
	dirlist_t *nand = dirlist("backup", NULL, DIR_SHOW_DIRS);
	for (u32 i = 0; nand && i < DIR_MAX_ENTRIES && nand->name[i]; i++)
	{
		u64 bytes = 0;
		u32 files = 0;
		s_printf(path, "backup/%s", nand->name[i]);
		if (!dmc_is_dir(path) || dmc_tree_size(path, &bytes, &files) || !files)
			continue;
		FILINFO *fno = malloc(sizeof(FILINFO));
		f_stat(path, fno);
		dmc_size_str(size, bytes);
		s_printf(sub, TR("%d Dateien, Ordner vom %02d.%02d.%04d", "%d files, folder from %02d/%02d/%04d"), files,
			dmc_cfg.english ? (fno->fdate >> 5) & 15 : fno->fdate & 31, dmc_cfg.english ? fno->fdate & 31 : (fno->fdate >> 5) & 15, (fno->fdate >> 9) + 1980);
		dmc_row(list, ICO_CIRCLE_CHECK, path, sub, size, DC_TEXT, NULL, 0);
		free(fno);
	}
	free(nand);

	free(backups);
	backups = dirlist(DMC_BACKUP_DIR, NULL, DIR_SHOW_DIRS | DIR_ASCII_ORDER);
	u32 cnt = 0;
	while (backups && cnt < DIR_MAX_ENTRIES && backups->name[cnt])
		cnt++;
	for (u32 i = cnt; i; i--) // Newest first.
	{
		u64 bytes = 0;
		u32 files = 0;
		_date_str(title, backups->name[i - 1]);
		s_printf(path, DMC_BACKUP_DIR"/%s", backups->name[i - 1]);
		dmc_tree_size(path, &bytes, &files);
		dmc_size_str(size, bytes);
		s_printf(sub, TR("Konfiguration, %d Dateien", "Configuration, %d files"), files ? files - 1 : 0);
		dmc_row(list, ICO_ARCHIVE, title, sub, size, DC_MUTED, _entry_action, i - 1);
	}
	sd_unmount();
}
