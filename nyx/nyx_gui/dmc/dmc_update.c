/*
 * DMC Hekate - Update Center and Mod Store
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

/*
 * The bootloader has no network. Downloads are done by DMC Hub inside of
 * Horizon OS. What happens here works offline: show versions, install an
 * update that is already on the SD card, and go back to the version before.
 *
 * A staged update is the folder dmc/updates/dmc-hekate/ with the files below
 * and update.ini: [update] version=..., update.bin=<sha256>, nyx.bin=<sha256>,
 * res.pak=<sha256>.
 */

// Found by dmc_version_read(). Keep the marker.
const char dmc_version_marker[] = "DMC_HEKATE_VERSION=" DMC_VERSION;

typedef struct _sys_file_t
{
	const char *name;
	const char *live;
} sys_file_t;

static const sys_file_t sys_files[] = {
	{ "res.pak",    DMC_RES_PATH },
	{ "nyx.bin",    DMC_NYX_PATH },
	{ "update.bin", "bootloader/update.bin" }, // Last, it needs the other two.
};

bool dmc_version_read(const char *nyx_path, char *out)
{
	u32 size = 0;
	bool found = false;
	u8 *buf = sd_file_read(nyx_path, &size);
	if (!buf)
		return false;

	const u32 len = 19;
	for (u32 i = 0; i + len + 16 < size && !found; i++)
	{
		if (buf[i] != 'D' || memcmp(buf + i, dmc_version_marker, len))
			continue;
		strncpy(out, (char *)buf + i + len, 23);
		out[23] = 0;
		found = true;
	}
	free(buf);

	return found;
}

// Same header as parsed by the first stage in hos/pkg3.c.
void dmc_ams_version(char *out)
{
	FIL fp;
	u32 meta[8];
	u32 ofs = 0;

	strcpy(out, TR("nicht gefunden", "not found"));
	if (f_open(&fp, "atmosphere/package3", FA_READ))
		return;

	strcpy(out, TR("unbekannt", "unknown"));
	if (!f_lseek(&fp, 4) && !f_read(&fp, &ofs, 4, NULL) && ofs < SZ_16K &&
		!f_lseek(&fp, ofs) && !f_read(&fp, meta, sizeof(meta), NULL) && meta[0] == 0x30535346) // FSS0.
		s_printf(out, "%d.%d.%d", meta[6] >> 24, (meta[6] >> 16) & 0xFF, (meta[6] >> 8) & 0xFF);
	f_close(&fp);
}

static int _copy_set(const char *dir, bool to_live)
{
	char path[96];
	int res = to_live ? FR_OK : dmc_mkdirs(dir);
	for (u32 i = 0; i < ARRAY_SIZE(sys_files) && !res; i++)
	{
		s_printf(path, "%s/%s", dir, sys_files[i].name);
		res = to_live ? dmc_copy_file(path, sys_files[i].live) : dmc_copy_file(sys_files[i].live, path);
	}

	return res;
}

static bool _set_complete(const char *dir)
{
	char path[96];
	for (u32 i = 0; i < ARRAY_SIZE(sys_files); i++)
	{
		s_printf(path, "%s/%s", dir, sys_files[i].name);
		if (!dmc_exists(path))
			return false;
	}

	return true;
}

static void _finish(int res, const char *err)
{
	dmc_busy_end();
	sd_unmount();
	if (res)
		dmc_dialog(TR("Fehler", "Error"), err, NULL, NULL, NULL);
	else
		nyx_dmc_reload(NULL);
}

static void _rollback_ok(void *arg)
{
	static const char swap[] = DMC_SYS_DIR"/previous.new";

	if (sd_mount())
		return;
	dmc_busy(TR("Vorherige Version wird wiederhergestellt ...", "Restoring the previous version ..."));

	// Keep the current version, so that this step can be undone as well.
	if (dmc_exists(swap))
		dmc_delete_tree(swap);
	int res = _copy_set(swap, false);
	if (!res)
		res = _copy_set(DMC_PREV_DIR, true);
	if (!res)
	{
		dmc_delete_tree(DMC_PREV_DIR);
		f_rename(swap, DMC_PREV_DIR);
	}
	_finish(res, TR("Die vorherige Version konnte nicht vollständig zurückkopiert werden. Startet DMC Hekate nicht mehr, "
		"lösche bootloader/update.bin am PC. Danach startet das originale hekate.",
		"The previous version could not be copied back completely. If DMC Hekate does not start any more, "
		"delete bootloader/update.bin on a PC. The original hekate starts then."));
}

lv_res_t dmc_rollback_action(lv_obj_t *btn)
{
	char ver[24], txt[200];

	bool ok = false;
	strcpy(ver, "?");
	if (!sd_mount())
	{
		ok = _set_complete(DMC_PREV_DIR);
		if (ok)
			dmc_version_read(DMC_PREV_DIR"/nyx.bin", ver);
		sd_unmount();
	}
	if (!ok)
	{
		dmc_toast(DC_WARN, TR("Es ist noch keine vorherige Version gespeichert", "No previous version is stored yet"));
		return LV_RES_OK;
	}
	s_printf(txt, TR("Zurück von %s auf %s. Einstellungen, Mods und Backups bleiben erhalten.",
		"Go back from %s to %s. Settings, mods and backups are kept."), DMC_VERSION, ver);
	dmc_dialog(TR("Vorherige Version?", "Previous version?"), txt, TR("Wechseln", "Switch"), _rollback_ok, NULL);

	return LV_RES_OK;
}

static int _staged_check()
{
	char want[72], have[72], path[96];
	for (u32 i = 0; i < ARRAY_SIZE(sys_files); i++)
	{
		if (!dmc_ini_get(DMC_STAGED_DIR"/update.ini", "update", sys_files[i].name, want, sizeof(want)))
			return FR_INVALID_PARAMETER;
		s_printf(path, DMC_STAGED_DIR"/%s", sys_files[i].name);
		int res = dmc_sha256_file(path, have, NULL);
		if (res)
			return res;
		if (strcmp(want, have))
			return FR_INT_ERR;
	}

	return FR_OK;
}

static void _install_ok(void *arg)
{
	if (sd_mount())
		return;
	dmc_busy(TR("Update wird geprüft und installiert ...", "Checking and installing the update ..."));

	const char *err = TR("Die Update-Dateien sind unvollständig oder beschädigt. Es wurde nichts verändert.",
		"The update files are incomplete or damaged. Nothing was changed.");
	int res = _staged_check();
	if (!res)
	{
		err = TR("Die aktuelle Version konnte nicht gesichert werden. Es wurde nichts verändert.",
			"Could not back up the current version. Nothing was changed.");
		res = _copy_set(DMC_PREV_DIR, false);
	}
	if (!res)
	{
		err = TR("Das Update konnte nicht vollständig kopiert werden. Nutze im Recovery \"Vorherige Version\".",
			"The update could not be copied completely. Use \"Previous version\" in Recovery.");
		res = _copy_set(DMC_STAGED_DIR, true);
	}
	if (!res)
		dmc_delete_tree(DMC_STAGED_DIR);
	_finish(res, err);
}

static lv_res_t _install_action(lv_obj_t *btn)
{
	dmc_dialog(TR("Update installieren?", "Install update?"),
		TR("Prüfsummen werden vorher verglichen, die aktuelle Version bleibt als Rückfall gespeichert.",
		   "Checksums are compared first and the current version is kept as fallback."), TR("Installieren", "Install"), _install_ok, NULL);

	return LV_RES_OK;
}

static bool _hub_installed()
{
	return dmc_exists("switch/dmc-hub/dmc-hub.nro") || dmc_exists("switch/dmc-hub.nro");
}

static dmc_entry_t *_cfw_entry()
{
	for (u32 type = DMC_SYS_EMUMMC; type <= DMC_SYS_SYSMMC; type++)
		for (u32 i = 0; i < dmc_entry_cnt; i++)
			if (dmc_entries[i].type == type)
				return &dmc_entries[i];

	return NULL;
}

static lv_res_t _start_cfw_action(lv_obj_t *btn)
{
	dmc_entry_t *e = _cfw_entry();
	if (e)
		dmc_entry_start(e);

	return LV_RES_OK;
}

void dmc_open_update()
{
	char ver[64], sub[96];

	lv_obj_t *body = dmc_page_open(ICO_REFRESH_CW, "Update Center", NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 540);
	bool sd = !sd_mount();

	if (sd && dmc_exists(DMC_STAGED_DIR"/update.ini"))
	{
		strcpy(ver, "?");
		dmc_ini_get(DMC_STAGED_DIR"/update.ini", "update", "version", ver, sizeof(ver));
		s_printf(sub, TR("Version %s liegt auf der SD-Karte bereit", "Version %s is ready on the SD card"), ver);
		dmc_row(list, ICO_DOWNLOAD, TR("DMC Hekate aktualisieren", "Update DMC Hekate"), sub, TR("Installieren", "Install"), DC_OK, _install_action, 0);
	}

	dmc_row(list, ICO_ROCKET, "DMC Hekate", TR("Bootloader und Oberfläche", "Bootloader and interface"), DMC_VERSION, DC_TEXT, NULL, 0);
	s_printf(ver, "hekate %d.%d.%d, Nyx %d.%d.%d", DMC_BASE_MJ, DMC_BASE_MN, DMC_BASE_HF, NYX_VER_MJ, NYX_VER_MN, NYX_VER_HF);
	dmc_row(list, ICO_CPU, TR("Basis", "Base"), TR("Originaler Code, auf dem DMC Hekate aufbaut", "Original code DMC Hekate is built on"), ver, DC_TEXT, NULL, 0);

	if (sd)
	{
		dmc_ams_version(ver);
		dmc_row(list, ICO_LAYERS, "Atmosphère", "atmosphere/package3", ver, DC_TEXT, NULL, 0);
		bool hub = _hub_installed();
		dmc_row(list, ICO_SHOPPING_BAG, "DMC Hub", TR("Lädt Updates und Mods, läuft unter Atmosphère", "Downloads updates and mods, runs in Atmosphère"),
			hub ? TR("installiert", "installed") : TR("nicht installiert", "not installed"), hub ? DC_OK : DC_MUTED, NULL, 0);
		if (!dmc_ini_get("dmc/tvos/version.ini", "tvos", "version", ver, sizeof(ver)))
			strcpy(ver, TR("keine Angabe", "no information"));
		dmc_row(list, ICO_TV, "DMC TV OS", "dmc/tvos/version.ini", ver, DC_TEXT, NULL, 0);
	}
	dmc_row(list, ICO_ROTATE_CCW, TR("Vorherige DMC-Hekate-Version", "Previous DMC Hekate version"),
		TR("Wird bei jedem Update automatisch gesichert", "Saved automatically with every update"), NULL, 0, dmc_rollback_action, 0);
	if (sd)
		sd_unmount();

	dmc_label(body, &ds_small_muted, TR("Der Bootloader hat kein WLAN. Neue Versionen lädt DMC Hub unter Atmosphère, installiert werden sie hier.",
		"The bootloader has no Wi-Fi. DMC Hub downloads new versions in Atmosphère, they are installed here."), 40, 566);
}

void dmc_open_store()
{
	lv_obj_t *body = dmc_page_open(ICO_SHOPPING_BAG, "DMC Mod Store", NULL);

	bool hub = false;
	if (!sd_mount())
	{
		hub = _hub_installed();
		sd_unmount();
	}

	dmc_label(body, &ds_ico84_red, ICO_SHOPPING_BAG, 40, 30);
	dmc_label(body, &ds_title, TR("Der Store läuft in DMC Hub", "The store runs in DMC Hub"), 160, 26);
	dmc_text(body, &ds_body_muted, TR("Für Downloads braucht die Switch WLAN, und das gibt es erst unter Atmosphère. "
		"DMC Hub lädt und prüft dort die Mods. Hier im Bootloader schaltest du sie danach im Mod Manager um.",
		"Downloads need Wi-Fi, which is only available in Atmosphère. "
		"DMC Hub downloads and checks mods there. Afterwards you switch them here in the Mod Manager."), 160, 80, 1000);

	lv_obj_t *card = dmc_card(body, 40, 220, 1200, 100);
	dmc_label(card, &ds_ico26_red, hub ? ICO_CIRCLE_CHECK : ICO_INFO, 32, 37);
	dmc_label_w(card, &ds_bold, hub ? TR("DMC Hub ist installiert", "DMC Hub is installed") : TR("DMC Hub ist noch nicht installiert", "DMC Hub is not installed yet"), 82, 20, 1080);
	dmc_label_w(card, &ds_small_muted, hub ? TR("Öffne es unter Atmosphère im Homebrew-Menü.", "Open it from the homebrew menu in Atmosphère.")
		: TR("Die App erscheint als eigenes Paket und gehört nach switch/dmc-hub/.", "The app is released separately and belongs in switch/dmc-hub/."), 82, 52, 1080);

	if (hub && _cfw_entry())
		dmc_button(body, true, ICO_PLAY, TR("Atmosphère starten", "Start Atmosphère"), 40, 350, 380, _start_cfw_action);
}
