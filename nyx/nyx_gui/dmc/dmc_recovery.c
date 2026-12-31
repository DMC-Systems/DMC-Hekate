/*
 * DMC Hekate - Recovery Center
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#include "../frontend/gui.h"

typedef struct _check_t
{
	const char *path;
	const char *de;
	const char *en;
	u8 level; // 2: DMC Hekate needs it, 1: something will not start, 0: information.
} check_t;

static const check_t checks[] = {
	{ "bootloader/update.bin",            "Bootloader DMC Hekate",                "DMC Hekate bootloader",           2 },
	{ DMC_NYX_PATH,                       "Oberfläche DMC Hekate",                "DMC Hekate interface",            2 },
	{ DMC_RES_PATH,                       "Schriften und Symbole",                "Fonts and symbols",               2 },
	{ "bootloader/sys/libsys_minerva.bso","Speichertraining",                     "Memory training",                 2 },
	{ "bootloader/sys/libsys_lp0.bso",    "Ruhemodus-Modul",                      "Sleep mode module",               1 },
	{ "bootloader/sys/nyx.bin",           "Originale Nyx-Oberfläche",             "Original Nyx interface",          1 },
	{ "bootloader/sys/res.pak",           "Dateien der originalen Oberfläche",    "Original interface files",        1 },
	{ DMC_STOCK_BIN,                      "Originales hekate als Rückfall",       "Original hekate as fallback",     1 },
	{ "bootloader/sys/thk.bin",           "Schlüssel-Modul",                      "Key module",                      1 },
	{ "bootloader/sys/emummc.kipm",       "emuMMC-Modul",                         "emuMMC module",                   1 },
	{ "bootloader/hekate_ipl.ini",        "Bootkonfiguration",                    "Boot configuration",              1 },
	{ "atmosphere/package3",              "Atmosphère",                           "Atmosphère",                      1 },
	{ "bootloader/payloads/fusee.bin",    "Atmosphère-Payload (fusee), optional", "Atmosphère payload (fusee), optional", 0 },
	{ "atmosphere/reboot_payload.bin",    "Neustart-Payload, optional",           "Reboot payload, optional",        0 },
	{ "emuMMC/emummc.ini",                "emuMMC-Zuordnung, optional",           "emuMMC assignment, optional",     0 },
};

// 0: fine, 1: missing, 2: damaged.
static u32 _check(const check_t *c, char *detail)
{
	FILINFO *fno = malloc(sizeof(FILINFO));
	u32 state = f_stat(c->path, fno) ? 1 : fno->fsize ? 0 : 2;
	if (!state)
		dmc_size_str(detail, fno->fsize);
	free(fno);

	// Bootloader files carry a magic at a fixed position.
	if (!state && (!strcmp(c->path, "bootloader/update.bin") || !strcmp(c->path, DMC_STOCK_BIN) || strstr(c->path, "nyx.bin")))
	{
		FIL fp;
		ipl_ver_meta_t meta = { 0 };
		bool nyx = strstr(c->path, "nyx.bin") != NULL;
		if (!f_open(&fp, c->path, FA_READ))
		{
			f_lseek(&fp, nyx ? 0x98 : 0x94 + sizeof(boot_cfg_t));
			f_read(&fp, &meta, sizeof(meta), NULL);
			f_close(&fp);
		}
		if (meta.magic != (nyx ? NYX_MAGIC : DMC_BL_MAGIC))
			state = 2;
		else
			s_printf(detail + strlen(detail), ", %c.%c.%c", meta.version & 0xFF, (meta.version >> 8) & 0xFF, (meta.version >> 16) & 0xFF);
	}

	if (state)
		strcpy(detail, state == 1 ? TR("fehlt", "missing") : TR("beschädigt", "damaged"));

	return state;
}

/* --- Safe start --- */

static lv_res_t _safe_action(lv_obj_t *btn);

static dmc_entry_t *_cfw_entry()
{
	// The entry that was used last if it is Atmosphere, else the first emuMMC, else the first sysMMC.
	dmc_entry_t *e = dmc_entry_default();
	if (e && e->type <= DMC_SYS_SYSMMC)
		return e;
	for (u32 type = DMC_SYS_EMUMMC; type <= DMC_SYS_SYSMMC; type++)
		for (u32 i = 0; i < dmc_entry_cnt; i++)
			if (dmc_entries[i].type == type)
				return &dmc_entries[i];

	return NULL;
}

static void _safe_ok(void *arg)
{
	u32 cnt = 0;
	dmc_entry_t *e = _cfw_entry();
	if (!e || sd_mount())
		return;
	int res = dmc_mods_disable_all(&cnt);
	sd_unmount();
	if (res)
	{
		dmc_dialog(TR("Fehler", "Error"), TR("Nicht alle Mods konnten ausgeschaltet werden. Der Start wurde abgebrochen.",
			"Not all mods could be turned off. The start was cancelled."), NULL, NULL, NULL);
		return;
	}
	dmc_entry_start(e);
}

static lv_res_t _safe_action(lv_obj_t *btn)
{
	char txt[320];
	dmc_entry_t *e = _cfw_entry();
	if (!e)
	{
		dmc_toast(DC_WARN, TR("Kein Booteintrag für Atmosphère gefunden", "No boot entry for Atmosphère found"));
		return LV_RES_OK;
	}
	s_printf(txt, TR("Alle Spiel-Mods werden ausgeschaltet, danach startet \"%s\". Im Mod Manager schaltest du sie mit einem Tippen wieder ein.",
		"All game mods are turned off, then \"%s\" starts. Turn them on again with one tap in the Mod Manager."), e->name);
	dmc_dialog(TR("Ohne Mods starten?", "Start without mods?"), txt, TR("Starten", "Start"), _safe_ok, NULL);

	return LV_RES_OK;
}

/* --- Original hekate --- */

static void _stock_ok(void *arg)
{
	nyx_launch_payload_path(DMC_STOCK_BIN, true);
	dmc_toast(DC_ERR, TR("Das originale hekate fehlt oder ist beschädigt", "The original hekate is missing or damaged"));
}

static lv_res_t _stock_action(lv_obj_t *btn)
{
	dmc_dialog(TR("Originales hekate starten?", "Start original hekate?"),
		TR("Startet einmalig das unveränderte hekate. Beim nächsten Einschalten kommt wieder DMC Hekate.",
		   "Starts the unmodified hekate once. DMC Hekate is back the next time you turn it on."), TR("Starten", "Start"), _stock_ok, NULL);

	return LV_RES_OK;
}

/* --- File check --- */

static lv_res_t _fix_ini_action(lv_obj_t *btn)
{
	if (sd_mount())
		return LV_RES_OK;
	int res = dmc_exists("bootloader/hekate_ipl.ini") ? FR_EXIST : create_config_entry();
	sd_unmount();
	dmc_page_close();
	dmc_toast(res ? DC_ERR : DC_OK, res ? TR("Anlegen fehlgeschlagen", "Could not create it") : TR("Bootkonfiguration neu angelegt", "Boot configuration created"));

	return LV_RES_INV;
}

static lv_res_t _check_action(lv_obj_t *btn)
{
	char detail[64];
	lv_obj_t *body = dmc_page_open(ICO_SHIELD, TR("Startdateien prüfen", "Check boot files"), NULL);
	if (sd_mount())
		return LV_RES_OK;

	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
	for (u32 i = 0; i < ARRAY_SIZE(checks); i++)
	{
		u32 state = _check(&checks[i], detail);
		bool bad = state && (checks[i].level || state == 2);
		bool fix = state == 1 && !strcmp(checks[i].path, "bootloader/hekate_ipl.ini");
		if (fix)
			strcat(detail, TR(", tippen zum Anlegen", ", tap to create"));
		dmc_row(list, bad ? (checks[i].level == 2 ? ICO_CIRCLE_X : ICO_TRIANGLE_ALERT) : state ? ICO_INFO : ICO_CIRCLE_CHECK,
			TR(checks[i].de, checks[i].en), checks[i].path, detail,
			bad ? (checks[i].level == 2 ? DC_ERR : DC_WARN) : state ? DC_MUTED : DC_OK, fix ? _fix_ini_action : NULL, 0);
	}
	sd_unmount();

	return LV_RES_OK;
}

/* --- microSD test: read only --- */

#define TEST_SPOTS 16
#define TEST_SPOT_SZ SZ_8M

static lv_res_t _sd_action(lv_obj_t *btn)
{
	char txt[256], size[24];

	if (sd_mount())
	{
		dmc_dialog("microSD", TR("Die Karte lässt sich nicht lesen.", "The card can't be read."), NULL, NULL, NULL);
		return LV_RES_OK;
	}

	u16 *err = sd_get_error_count();
	u32 before = err[0] + err[1] + err[2];
	u32 step = sd_storage.sec_cnt / TEST_SPOTS;
	u32 failed = 0, time = 0;

	dmc_busy(TR("microSD wird an 16 Stellen gelesen ...", "Reading the microSD at 16 places ..."));
	for (u32 i = 0; i < TEST_SPOTS; i++)
	{
		u32 start = get_tmr_us();
		if (sdmmc_storage_read(&sd_storage, ALIGN_DOWN(i * step, 0x8000), TEST_SPOT_SZ / SD_BLOCKSIZE, (void *)MIXD_BUF_ALIGNED))
			failed++;
		time += get_tmr_us() - start;
		manual_system_maintenance(false);
	}
	dmc_busy_end();

	u32 errors = err[0] + err[1] + err[2] - before;
	dmc_size_str(size, (u64)sd_storage.sec_cnt * SD_BLOCKSIZE);
	u32 speed = time ? (u32)((u64)TEST_SPOTS * TEST_SPOT_SZ / time) : 0; // Bytes per us are MB/s.
	sd_unmount();

	const char *verdict = failed || errors ? TR("Es gab Lesefehler. Sichere deine Daten und prüfe Karte und Kontakte.",
			"There were read errors. Back up your data and check the card and its contacts.")
		: speed < 40 ? TR("Keine Lesefehler, aber die Karte ist langsam.", "No read errors, but the card is slow.")
		: TR("Keine Lesefehler.", "No read errors.");
	s_printf(txt, TR("%s\n\nKapazität %s, Lesen %d MB/s, Fehler %d.\nDas ist eine Stichprobe von 128 MB, kein vollständiger Test.",
		"%s\n\nCapacity %s, reading %d MB/s, errors %d.\nThis is a sample of 128 MB, not a complete test."), verdict, size, speed, failed + errors);
	dmc_dialog("microSD", txt, NULL, NULL, NULL);

	return LV_RES_OK;
}

/* --- Error reports --- */

static const char *log_dirs[] = { "atmosphere/crash_reports", "atmosphere/fatal_reports", "atmosphere/fatal_errors", DMC_LOG_DIR };

static lv_res_t _log_dir_action(lv_obj_t *btn)
{
	dmc_open_dir(log_dirs[lv_obj_get_free_num(btn)]);

	return LV_RES_OK;
}

static lv_res_t _logs_action(lv_obj_t *btn)
{
	char right[24];

	lv_obj_t *body = dmc_page_open(ICO_FILE_TEXT, TR("Fehlerberichte", "Error reports"), NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
	if (sd_mount())
		return LV_RES_OK;
	for (u32 i = 0; i < ARRAY_SIZE(log_dirs); i++)
	{
		u64 bytes = 0;
		u32 files = 0;
		if (dmc_is_dir(log_dirs[i]))
			dmc_tree_size(log_dirs[i], &bytes, &files);
		s_printf(right, "%d", files);
		dmc_row(list, ICO_FOLDER, log_dirs[i], NULL, right, files && i < 3 ? DC_WARN : DC_MUTED, files ? _log_dir_action : NULL, i);
	}
	sd_unmount();

	return LV_RES_OK;
}

static lv_res_t _export_action(lv_obj_t *btn)
{
	char stamp[32], path[96], line[256], detail[64];
	FIL fp;

	if (sd_mount())
		return LV_RES_OK;

	dmc_timestamp(stamp);
	s_printf(path, DMC_LOG_DIR"/report_%s.txt", stamp);
	int res = dmc_mkdirs(DMC_LOG_DIR);
	if (!res)
		res = f_open(&fp, path, FA_WRITE | FA_CREATE_ALWAYS);
	if (!res)
	{
		// No serial numbers or keys in here, so that the file can be shared.
		s_printf(line, "DMC Hekate %s\nhekate %d.%d.%d, Nyx %d.%d.%d\n", DMC_VERSION, DMC_BASE_MJ, DMC_BASE_MN, DMC_BASE_HF, NYX_VER_MJ, NYX_VER_MN, NYX_VER_HF);
		f_puts(line, &fp);
		s_printf(line, "SoC: %s\n", h_cfg.t210b01 ? "T210B01" : "T210");
		f_puts(line, &fp);
		dmc_ams_version(detail);
		s_printf(line, "Atmosphere: %s\n", detail);
		f_puts(line, &fp);
		u16 *err = sd_get_error_count();
		dmc_size_str(detail, dmc_sd_free());
		s_printf(line, "microSD: mode %d, errors %d/%d/%d, free %s\n\nFiles\n", sd_get_mode(), err[0], err[1], err[2], detail);
		f_puts(line, &fp);
		for (u32 i = 0; i < ARRAY_SIZE(checks); i++)
		{
			u32 state = _check(&checks[i], detail);
			s_printf(line, "%s %s (%s)\n", state ? "[!!]" : "[ok]", checks[i].path, detail);
			f_puts(line, &fp);
		}
		f_puts("\nBoot entries\n", &fp);
		for (u32 i = 0; i < dmc_entry_cnt; i++)
		{
			s_printf(line, "%d/%d %s (%s)\n", dmc_entries[i].list, dmc_entries[i].idx, dmc_entries[i].name, dmc_entry_type_name(dmc_entries[i].type));
			f_puts(line, &fp);
		}
		res = f_error(&fp);
		int close_res = f_close(&fp);
		if (!res)
			res = close_res;
	}
	sd_unmount();

	if (res)
		dmc_toast(DC_ERR, TR("Bericht konnte nicht gespeichert werden", "Could not save the report"));
	else
	{
		s_printf(line, TR("Gespeichert: %s", "Saved: %s"), path);
		dmc_toast(DC_OK, line);
	}

	return LV_RES_OK;
}

static lv_res_t _backup_action(lv_obj_t *btn)
{
	dmc_open_backup();

	return LV_RES_OK;
}

void dmc_open_recovery()
{
	lv_obj_t *body = dmc_page_open(ICO_LIFE_BUOY, "Recovery Center", NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);

	char detail[64];
	u32 bad = 0;
	if (!sd_mount())
	{
		for (u32 i = 0; i < ARRAY_SIZE(checks); i++)
			if (_check(&checks[i], detail) && checks[i].level)
				bad++;
		sd_unmount();
	}
	if (bad)
		s_printf(detail, TR("%d Auffälligkeiten", "%d findings"), bad);
	else
		strcpy(detail, TR("In Ordnung", "All good"));

	dmc_row(list, ICO_PLAY, TR("Ohne Mods starten", "Start without mods"), TR("Schaltet alle Spiel-Mods aus und startet Atmosphère", "Turns all game mods off and starts Atmosphère"), NULL, 0, _safe_action, 0);
	dmc_row(list, ICO_SHIELD, TR("Startdateien prüfen", "Check boot files"), TR("Bootloader, Atmosphère und Konfiguration", "Bootloader, Atmosphère and configuration"), detail, bad ? DC_WARN : DC_OK, _check_action, 0);
	dmc_row(list, ICO_ARCHIVE, TR("Konfiguration wiederherstellen", "Restore configuration"), TR("Aus einer Sicherung im Backup Center", "From a backup in the Backup Center"), NULL, 0, _backup_action, 0);
	dmc_row(list, ICO_ROTATE_CCW, TR("Vorherige DMC-Hekate-Version", "Previous DMC Hekate version"), TR("Macht das letzte Update rückgängig", "Undoes the last update"), NULL, 0, dmc_rollback_action, 0);
	dmc_row(list, ICO_ROCKET, TR("Originales hekate starten", "Start original hekate"), TR("Unveränderte Version, unabhängig von DMC Hekate", "Unmodified version, independent of DMC Hekate"), NULL, 0, _stock_action, 0);
	dmc_row(list, ICO_MEMORY_STICK, TR("microSD testen", "Test microSD"), TR("Liest 128 MB verteilt über die Karte, schreibt nichts", "Reads 128 MB across the card, writes nothing"), NULL, 0, _sd_action, 0);
	dmc_row(list, ICO_FILE_TEXT, TR("Fehlerberichte", "Error reports"), TR("Abstürze von Spielen und System ansehen", "View crashes of games and the system"), NULL, 0, _logs_action, 0);
	dmc_row(list, ICO_UPLOAD, TR("Diagnosebericht speichern", "Save diagnosis report"), TR("Textdatei in dmc/logs, ohne Seriennummern", "Text file in dmc/logs, without serial numbers"), NULL, 0, _export_action, 0);
}
