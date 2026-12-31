/*
 * DMC Hekate - Launch Center
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"
#include "../frontend/gui.h"

dmc_entry_t dmc_entries[DMC_MAX_ENTRIES];
u32 dmc_entry_cnt = 0;

static lv_img_dsc_t *icon_bmp[DMC_MAX_ENTRIES];

const char *dmc_entry_type_name(u32 type)
{
	switch (type)
	{
	case DMC_SYS_EMUMMC:  return "Atmosph\x8Are emuMMC";
	case DMC_SYS_SYSMMC:  return "Atmosph\x8Are sysMMC";
	case DMC_SYS_STOCK:   return TR("Original Switch OS", "Stock Switch OS");
	case DMC_SYS_TVOS:    return "DMC TV OS";
	case DMC_SYS_ANDROID: return "Android";
	case DMC_SYS_LINUX:   return "Linux";
	default:              return "Payload";
	}
}

const char *dmc_entry_type_icon(u32 type)
{
	switch (type)
	{
	case DMC_SYS_EMUMMC:  return ICO_LAYERS;
	case DMC_SYS_SYSMMC:  return ICO_CPU;
	case DMC_SYS_STOCK:   return ICO_GAMEPAD_2;
	case DMC_SYS_TVOS:    return ICO_TV;
	case DMC_SYS_ANDROID: return ICO_SMARTPHONE;
	case DMC_SYS_LINUX:   return ICO_TERMINAL;
	default:              return ICO_ZAP;
	}
}

static bool _emummc_enabled()
{
	char val[8] = { 0 };

	return dmc_ini_get("emuMMC/emummc.ini", "emummc", "enabled", val, sizeof(val)) && atoi(val);
}

static bool _is_fav(const char *name)
{
	for (u32 i = 0; i < 8; i++)
		if (dmc_cfg.favs[i][0] && !strcmp(dmc_cfg.favs[i], name))
			return true;

	return false;
}

static void _parse(const char *path, bool is_dir, bool emu)
{
	LIST_INIT(secs);
	if (ini_parse(&secs, path, is_dir))
		return;

	u32 idx = 1; // 0 means no autoboot.
	LIST_FOREACH_ENTRY(ini_sec_t, sec, &secs, link)
	{
		// Must count exactly like _auto_launch() in the first stage.
		if (sec->type != INI_CHOICE || !strcmp(sec->name, "config"))
			continue;
		if (dmc_entry_cnt >= DMC_MAX_ENTRIES)
			break;

		dmc_entry_t *e = &dmc_entries[dmc_entry_cnt++];
		memset(e, 0, sizeof(dmc_entry_t));
		strncpy(e->name, sec->name, sizeof(e->name) - 1);
		dmc_from_utf8(e->name);
		e->idx  = idx++;
		e->list = is_dir;
		e->fav  = _is_fav(e->name);

		bool payload = false, l4t = false, stock = false, force_emu = false, no_emu = false, android = false;
		LIST_FOREACH_ENTRY(ini_kv_t, kv, &sec->kvs, link)
		{
			if (!strcmp(kv->key, "icon"))
				strncpy(e->icon, kv->val, sizeof(e->icon) - 1);
			else if (!strcmp(kv->key, "payload"))
				payload = true;
			else if (!strcmp(kv->key, "l4t"))
				l4t = kv->val[0] == '1';
			else if (!strcmp(kv->key, "stock"))
				stock = kv->val[0] == '1';
			else if (!strcmp(kv->key, "emummcforce"))
				force_emu = kv->val[0] == '1';
			else if (!strcmp(kv->key, "emupath"))
				force_emu = true;
			else if (!strcmp(kv->key, "emummc_force_disable"))
				no_emu = kv->val[0] == '1';
			else if (!strcmp(kv->key, "id") || !strcmp(kv->key, "boot_prefixes"))
				android |= dmc_strcasestr(kv->val, "SWANDR") || dmc_strcasestr(kv->val, "android");
		}
		android |= dmc_strcasestr(e->name, "android") || dmc_strcasestr(e->name, "lineage");

		bool tvos = dmc_cfg.tvos[0] ? !strcmp(dmc_cfg.tvos, e->name) : dmc_strcasestr(e->name, "DMC TV");

		if (payload)
			e->type = DMC_SYS_PAYLOAD;
		else if (l4t)
			e->type = tvos ? DMC_SYS_TVOS : android ? DMC_SYS_ANDROID : DMC_SYS_LINUX;
		else if (stock)
			e->type = DMC_SYS_STOCK;
		else if (force_emu)
			e->type = DMC_SYS_EMUMMC;
		else if (no_emu)
			e->type = DMC_SYS_SYSMMC;
		else
			e->type = emu ? DMC_SYS_EMUMMC : DMC_SYS_SYSMMC; // Follows emummc.ini.
	}
	ini_free(&secs);
}

void dmc_entries_scan()
{
	dmc_entry_cnt = 0;
	if (sd_mount())
		return;

	bool emu = _emummc_enabled();
	_parse("bootloader/hekate_ipl.ini", false, emu);
	_parse("bootloader/ini", true, emu);
	sd_unmount();

	// Favourites first, otherwise keep the order.
	dmc_entry_t *tmp = malloc(sizeof(dmc_entries));
	u32 n = 0;
	for (u32 pass = 0; pass < 2; pass++)
		for (u32 i = 0; i < dmc_entry_cnt; i++)
			if (dmc_entries[i].fav == !pass)
				memcpy(&tmp[n++], &dmc_entries[i], sizeof(dmc_entry_t));
	memcpy(dmc_entries, tmp, n * sizeof(dmc_entry_t));
	free(tmp);
}

dmc_entry_t *dmc_entry_find(const char *name)
{
	for (u32 i = 0; name[0] && i < dmc_entry_cnt; i++)
		if (!strcmp(dmc_entries[i].name, name))
			return &dmc_entries[i];

	return NULL;
}

dmc_entry_t *dmc_entry_default()
{
	dmc_entry_t *e = dmc_entry_find(dmc_cfg.last);
	if (e || !dmc_entry_cnt)
		return e;

	return &dmc_entries[0]; // Sorted, so a favourite if there is one.
}

void dmc_entry_start(dmc_entry_t *e)
{
	if (strcmp(dmc_cfg.last, e->name))
	{
		strcpy(dmc_cfg.last, e->name);
		dmc_cfg_save(); // Not fatal if it fails.
	}

	nyx_launch_entry(e->idx, e->list);
}

static void _open(void *arg)
{
	dmc_open_launch();
}

static bool _is_autoboot(const dmc_entry_t *e)
{
	return h_cfg.autoboot == e->idx && !!h_cfg.autoboot_list == e->list;
}

/* --- Menu of one entry --- */

static dmc_entry_t sel;

static lv_res_t _menu_start(lv_obj_t *btn)
{
	dmc_entry_start(&sel);

	return LV_RES_OK;
}

static void _menu_done()
{
	dmc_page_close();
	dmc_page_reopen(_open);
}

static lv_res_t _menu_fav(lv_obj_t *btn)
{
	int free_slot = -1;
	bool removed = false;
	for (int i = 0; i < 8; i++)
	{
		if (!strcmp(dmc_cfg.favs[i], sel.name))
		{
			dmc_cfg.favs[i][0] = 0;
			removed = true;
		}
		if (!dmc_cfg.favs[i][0] && free_slot < 0)
			free_slot = i;
	}
	if (!removed)
	{
		if (free_slot < 0)
		{
			dmc_toast(DC_WARN, TR("Es sind höchstens 8 Favoriten möglich", "8 favourites are the maximum"));
			return LV_RES_OK;
		}
		strcpy(dmc_cfg.favs[free_slot], sel.name);
	}
	dmc_cfg_save();
	dmc_entries_scan();
	_menu_done();

	return LV_RES_INV;
}

static lv_res_t _menu_auto(lv_obj_t *btn)
{
	u32 old = h_cfg.autoboot, old_list = h_cfg.autoboot_list;
	if (_is_autoboot(&sel))
	{
		h_cfg.autoboot = 0;
		h_cfg.autoboot_list = 0;
	}
	else
	{
		h_cfg.autoboot = sel.idx;
		h_cfg.autoboot_list = sel.list;
	}

	int res = sd_mount();
	if (!res)
	{
		res = create_config_entry();
		sd_unmount();
	}
	if (res)
	{
		h_cfg.autoboot = old;
		h_cfg.autoboot_list = old_list;
		dmc_toast(DC_ERR, TR("Autostart konnte nicht gespeichert werden", "Could not save autostart"));
		return LV_RES_OK;
	}
	_menu_done();

	return LV_RES_INV;
}

static lv_res_t _menu_tvos(lv_obj_t *btn)
{
	if (!strcmp(dmc_cfg.tvos, sel.name))
		dmc_cfg.tvos[0] = 0;
	else
		strcpy(dmc_cfg.tvos, sel.name);
	dmc_cfg_save();
	dmc_entries_scan();
	_menu_done();

	return LV_RES_INV;
}

static lv_res_t _card_menu(lv_obj_t *btn)
{
	memcpy(&sel, &dmc_entries[lv_obj_get_free_num(btn)], sizeof(sel));

	lv_obj_t *body = dmc_page_open(dmc_entry_type_icon(sel.type), sel.name, NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 610);
	dmc_row(list, ICO_PLAY, TR("Starten", "Start"), NULL, dmc_entry_type_name(sel.type), DC_MUTED, _menu_start, 0);
	dmc_row(list, ICO_STAR, sel.fav ? TR("Aus Favoriten entfernen", "Remove from favourites") : TR("Zu Favoriten hinzufügen", "Add to favourites"),
		TR("Favoriten stehen im Launch Center vorn", "Favourites come first in the Launch Center"), NULL, 0, _menu_fav, 0);
	dmc_row(list, ICO_ROCKET, _is_autoboot(&sel) ? TR("Autostart abschalten", "Turn autostart off") : TR("Als Autostart festlegen", "Set as autostart"),
		TR("Startet beim Einschalten nach dem Countdown von selbst", "Starts by itself after the countdown"), NULL, 0, _menu_auto, 0);
	if (sel.type == DMC_SYS_ANDROID || sel.type == DMC_SYS_LINUX || sel.type == DMC_SYS_TVOS)
		dmc_row(list, ICO_TV, !strcmp(dmc_cfg.tvos, sel.name) ? TR("Zuordnung zu DMC TV OS aufheben", "Unset as DMC TV OS") : TR("Das ist DMC TV OS", "This is DMC TV OS"),
			TR("Verknüpft den Eintrag mit der DMC-TV-OS-Kachel", "Links the entry to the DMC TV OS tile"), NULL, 0, _menu_tvos, 0);

	return LV_RES_OK;
}

static lv_res_t _card_start(lv_obj_t *btn)
{
	dmc_entry_start(&dmc_entries[lv_obj_get_free_num(btn)]);

	return LV_RES_OK;
}

/* --- Create missing entries --- */

static lv_res_t _detect_action(lv_obj_t *btn)
{
	static const char path[] = "bootloader/ini/zz_dmc_systems.ini"; // Sorted last, so existing entries keep their index.
	bool have[3] = { 0 };

	for (u32 i = 0; i < dmc_entry_cnt; i++)
		if (dmc_entries[i].type <= DMC_SYS_STOCK)
			have[dmc_entries[i].type] = true;

	if (sd_mount())
		return LV_RES_OK;

	u32 added = 0;
	if (!dmc_exists("atmosphere/package3"))
	{
		sd_unmount();
		dmc_toast(DC_WARN, TR("Atmosph\x8Are wurde nicht gefunden (atmosphere/package3 fehlt)", "Atmosph\x8Are not found (atmosphere/package3 is missing)"));
		return LV_RES_OK;
	}

	FIL fp;
	dmc_mkdirs("bootloader/ini");
	int res = f_open(&fp, path, FA_WRITE | FA_OPEN_APPEND);
	if (!res)
	{
		if (!have[DMC_SYS_EMUMMC] && _emummc_enabled())
		{
			res |= f_puts("[Atmosphere emuMMC]\npkg3=atmosphere/package3\nemummcforce=1\n\n", &fp) < 0;
			added++;
		}
		if (!have[DMC_SYS_SYSMMC])
		{
			res |= f_puts("[Atmosphere sysMMC]\npkg3=atmosphere/package3\nemummc_force_disable=1\n\n", &fp) < 0;
			added++;
		}
		if (!have[DMC_SYS_STOCK])
		{
			res |= f_puts("[Original Switch OS]\npkg3=atmosphere/package3\nstock=1\nemummc_force_disable=1\n\n", &fp) < 0;
			added++;
		}
		res |= f_close(&fp);
		if (!added && dmc_exists(path))
		{
			FILINFO *fno = malloc(sizeof(FILINFO));
			if (!f_stat(path, fno) && !fno->fsize)
				f_unlink(path);
			free(fno);
		}
	}
	sd_unmount();

	if (res)
		dmc_toast(DC_ERR, TR("Booteinträge konnten nicht geschrieben werden", "Could not write the boot entries"));
	else if (!added)
		dmc_toast(DC_OK, TR("Alle erkannten Systeme haben schon einen Eintrag", "All detected systems already have an entry"));
	else
	{
		dmc_entries_scan();
		dmc_page_reopen(_open);
		dmc_toast(DC_OK, TR("Fehlende Booteinträge wurden angelegt", "Missing boot entries were created"));
		return LV_RES_INV;
	}

	return LV_RES_OK;
}

static void _on_close(void *arg)
{
	for (u32 i = 0; i < DMC_MAX_ENTRIES; i++)
	{
		if (icon_bmp[i])
			free(icon_bmp[i]);
		icon_bmp[i] = NULL;
	}
}

static lv_img_dsc_t *_load_icon(const dmc_entry_t *e)
{
	lv_img_dsc_t *bmp = NULL;
	if (e->icon[0])
		bmp = bmp_to_lvimg_obj(e->icon);
	else
	{
		static const char *variants[] = { "", "_nobox", "_hue", "_hue_nobox" };
		char *path = malloc(DMC_PATH_MAX);
		for (u32 i = 0; i < ARRAY_SIZE(variants) && !bmp; i++)
		{
			s_printf(path, "bootloader/res/%s%s.bmp", e->name, variants[i]);
			if (dmc_exists(path))
				bmp = bmp_to_lvimg_obj(path);
		}
		free(path);
	}

	// The card has room for 192 x 192.
	if (bmp && (bmp->header.w > 192 || bmp->header.h > 192))
	{
		free(bmp);
		bmp = NULL;
	}

	return bmp;
}

void dmc_open_launch()
{
	lv_obj_t *body = dmc_page_open(ICO_ROCKET, "Launch Center", _on_close);
	dmc_button(lv_obj_get_parent(body), false, ICO_REFRESH_CW, TR("Systeme erkennen", "Detect systems"), 940, 18, 300, _detect_action);

	if (!dmc_entry_cnt)
	{
		dmc_label(body, &ds_title, TR("Keine Booteinträge", "No boot entries"), 40, 40);
		dmc_text(body, &ds_body_muted, TR("In bootloader/hekate_ipl.ini und bootloader/ini/ steht noch kein System. "
			"\"Systeme erkennen\" legt Einträge für ein vorhandenes Atmosph\x8Are an.",
			"There is no system in bootloader/hekate_ipl.ini and bootloader/ini/ yet. "
			"\"Detect systems\" creates entries for an existing Atmosph\x8Are."), 40, 100, 1100);
		return;
	}

	bool sd = !sd_mount();
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
	lv_obj_t *scrl = lv_page_get_scrl(list);
	for (u32 i = 0; i < dmc_entry_cnt; i++)
	{
		dmc_entry_t *e = &dmc_entries[i];
		int x = (i % 4) * 304;
		int y = (i / 4) * 316;

		lv_obj_t *btn = lv_btn_create(scrl, NULL);
		lv_btn_set_layout(btn, LV_LAYOUT_OFF);
		lv_btn_set_fit(btn, false, false);
		lv_btn_set_style(btn, LV_BTN_STYLE_REL, &ds_card);
		lv_btn_set_style(btn, LV_BTN_STYLE_PR, &ds_card_pr);
		lv_obj_set_pos(btn, x, y);
		lv_obj_set_size(btn, 288, 300);
		lv_obj_set_free_num(btn, i);
		lv_btn_set_action(btn, LV_BTN_ACTION_CLICK, _card_start);
		lv_page_glue_obj(btn, true);

		if (sd)
			icon_bmp[i] = _load_icon(e);
		if (icon_bmp[i])
		{
			lv_obj_t *img = lv_img_create(btn, NULL);
			lv_img_set_src(img, icon_bmp[i]);
			lv_obj_align(img, NULL, LV_ALIGN_IN_TOP_MID, 0, 14 + (192 - icon_bmp[i]->header.h) / 2);
		}
		else
			dmc_label(btn, &ds_ico84_red, dmc_entry_type_icon(e->type), 102, 68);

		dmc_label_w(btn, &ds_bold, e->name, 18, 218, 262);
		dmc_label_w(btn, &ds_small_muted, _is_autoboot(e) ? "Autostart" : dmc_entry_type_name(e->type), 18, 252, 262);

		if (e->fav)
			dmc_label(btn, &ds_ico26_red, ICO_STAR, 18, 18);

		// Menu button in the corner. Not inside of the card, else D-pad navigation would not see it.
		lv_obj_t *menu = dmc_button(scrl, false, ICO_ELLIPSIS, NULL, x + 224, y + 14, 50, _card_menu);
		lv_obj_set_free_num(menu, i);
		lv_page_glue_obj(menu, true);

		lv_page_set_scrl_height(list, y + 316);
	}
	if (sd)
		sd_unmount();
}
