/*
 * DMC Hekate - home screen
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

static lv_obj_t *home = NULL;
static lv_obj_t *lbl_clock, *lbl_temp, *lbl_sd, *lbl_batt, *ico_batt;
static char sd_text[24]; // Free space.

typedef struct _tile_t
{
	const char *icon;
	const char *title_de, *title_en;
	const char *sub_de, *sub_en;
	void (*open)();
} tile_t;

static void _open_classic()
{
	nyx_show_classic(true);
}

static const tile_t tiles[] = {
	{ ICO_SHOPPING_BAG, "DMC Mod Store",   "DMC Mod Store",   "Start über DMC Hub",       "Runs in DMC Hub",         dmc_open_store },
	{ ICO_PUZZLE,       "Mod Manager",     "Mod Manager",     "Mods und Profile",         "Mods and profiles",       dmc_open_mods },
	{ ICO_REFRESH_CW,   "Update Center",   "Update Center",   "Versionen und Rollback",   "Versions and rollback",   dmc_open_update },
	{ ICO_TV,           "DMC TV OS",       "DMC TV OS",       "Android starten",          "Start Android",           dmc_open_tvos },
	{ ICO_HARD_DRIVE,   "Backup Center",   "Backup Center",   "NAND und emuMMC",    "NAND and emuMMC",   dmc_open_backup },
	{ ICO_LIFE_BUOY,    "Recovery",        "Recovery",        "Prüfen und reparieren",    "Check and repair",        dmc_open_recovery },
	{ ICO_FOLDER,       "Dateimanager",    "File manager",    "microSD durchsuchen",      "Browse the microSD",      dmc_open_files },
	{ ICO_ZAP,          "Payloads",        "Payloads",        "Payload Manager",          "Payload manager",         dmc_open_payloads },
	{ ICO_ACTIVITY,     "Hardware",        "Hardware",        "Akku, Temperatur, SD",     "Battery, heat, SD",       dmc_open_monitor },
	{ ICO_WRENCH,       "hekate Tools",    "hekate Tools",    "Alle Originalfunktionen",  "All original functions",  _open_classic },
	{ ICO_SETTINGS,     "Einstellungen",   "Settings",        "Sprache, Autostart",       "Language, autostart",     dmc_open_settings },
	{ ICO_POWER,        "Ausschalten",     "Power",           "Neustart, RCM",            "Restart, RCM",            dmc_open_power },
};

static lv_res_t _tile_action(lv_obj_t *btn)
{
	tiles[lv_obj_get_free_num(btn)].open();

	return LV_RES_OK;
}

static lv_res_t _start_action(lv_obj_t *btn)
{
	dmc_entry_t *e = dmc_entry_default();
	if (e)
		dmc_entry_start(e);

	return LV_RES_OK;
}

static lv_res_t _all_action(lv_obj_t *btn)
{
	dmc_open_launch();

	return LV_RES_OK;
}

// Right aligned chain: battery, sd card, temperature, clock.
static void _header_layout()
{
	int x = LV_HOR_RES - 40;

	x -= lv_obj_get_width(lbl_batt);
	lv_obj_set_pos(lbl_batt, x, 26);
	x -= 34;
	lv_obj_set_pos(ico_batt, x, 27);
	x -= 24 + lv_obj_get_width(lbl_sd);
	lv_obj_set_pos(lbl_sd, x, 26);
	x -= 24 + lv_obj_get_width(lbl_temp);
	lv_obj_set_pos(lbl_temp, x, 26);
	x -= 24 + lv_obj_get_width(lbl_clock);
	lv_obj_set_pos(lbl_clock, x, 26);
}

static void _header_task(void *param)
{
	char txt[48];
	int soc = 0, charge = 0;
	rtc_time_t t;

	if (!home || dmc_page_depth())
		return;

	max77620_rtc_get_time_adjusted(&t);
	s_printf(txt, "%02d:%02d", t.hour, t.min);
	lv_label_set_text(lbl_clock, txt);

	s_printf(txt, "%d \xF8""C", tmp451_get_soc_temp(true));
	lv_label_set_text(lbl_temp, txt);

	max17050_get_property(MAX17050_RepSOC, &soc);
	bq24193_get_property(BQ24193_ChargeStatus, &charge);
	s_printf(txt, "%d%%", (soc >> 8) & 0xFF);
	lv_label_set_text(lbl_batt, txt);
	lv_label_set_text(ico_batt, charge ? ICO_BATTERY_CHARGING : ICO_BATTERY);

	if (sd_get_card_removed())
		strcpy(txt, TR("keine SD", "no SD"));
	else
		s_printf(txt, sd_text[0] ? TR("SD %s frei", "SD %s free") : "SD ...", sd_text);
	lv_label_set_text(lbl_sd, txt);
	_header_layout();
}

static void _sd_info_task(void *param)
{
	// Counting free clusters takes a moment on big cards, so do it once after the first frame.
	if (sd_mount())
		return;
	dmc_size_str(sd_text, dmc_sd_free());
	sd_unmount();
	_header_task(NULL);
}

static void _home_fill()
{
	lv_obj_clean(home);

	// Header.
	lv_obj_t *logo = lv_img_create(home, NULL);
	lv_img_set_src(logo, &dmc_logo_small);
	lv_obj_set_pos(logo, 40, 10);

	lbl_clock = dmc_label(home, &ds_body, "", 0, 0);
	lbl_temp  = dmc_label(home, &ds_body_muted, "", 0, 0);
	lbl_sd    = dmc_label(home, &ds_body_muted, "", 0, 0);
	lbl_batt  = dmc_label(home, &ds_body, "", 0, 0);
	ico_batt  = dmc_label(home, &ds_ico26, ICO_BATTERY, 0, 0);
	_header_task(NULL);

	// Launch card.
	lv_obj_t *hero = lv_obj_create(home, NULL);
	lv_obj_set_style(hero, &ds_hero);
	lv_obj_set_pos(hero, 40, 96);
	lv_obj_set_size(hero, 396, 552);
	lv_obj_set_click(hero, false);

	dmc_entry_t *e = dmc_entry_default();
	bool last = e && !strcmp(e->name, dmc_cfg.last);
	dmc_label(hero, &ds_small, last ? TR("ZULETZT GESTARTET", "LAST STARTED") : TR("SCHNELLSTART", "QUICK START"), 32, 30);
	dmc_label(hero, &ds_ico84, e ? dmc_entry_type_icon(e->type) : ICO_ROCKET, 32, 100);
	lv_obj_t *name = dmc_label(hero, &ds_title, e ? e->name : TR("Kein System", "No system"), 32, 214);
	if (lv_obj_get_width(name) > 332) // Too long for the big font.
	{
		lv_obj_del(name);
		dmc_label_w(hero, &ds_bold, e->name, 32, 224, 332);
	}
	if (e)
		dmc_label_w(hero, &ds_body, dmc_entry_type_name(e->type), 32, 266, 332);
	else
		dmc_text(hero, &ds_body, TR("Noch keine Booteinträge gefunden.", "No boot entries found yet."), 32, 266, 332);

	if (e)
		dmc_button(hero, true, ICO_PLAY, TR("Starten", "Start"), 32, 388, 332, _start_action);
	dmc_button(hero, false, ICO_ROCKET, "Launch Center", 32, 460, 332, _all_action);

	// Tiles.
	for (u32 i = 0; i < ARRAY_SIZE(tiles); i++)
	{
		lv_obj_t *btn = lv_btn_create(home, NULL);
		lv_btn_set_layout(btn, LV_LAYOUT_OFF);
		lv_btn_set_fit(btn, false, false);
		lv_btn_set_style(btn, LV_BTN_STYLE_REL, &ds_card);
		lv_btn_set_style(btn, LV_BTN_STYLE_PR, &ds_card_pr);
		lv_obj_set_pos(btn, 456 + (i % 3) * 267, 96 + (i / 3) * 142);
		lv_obj_set_size(btn, 250, 126);
		lv_obj_set_free_num(btn, i);
		lv_btn_set_action(btn, LV_BTN_ACTION_CLICK, _tile_action);

		dmc_label(btn, &ds_ico26_red, tiles[i].icon, 22, 20);
		dmc_label_w(btn, &ds_bold, TR(tiles[i].title_de, tiles[i].title_en), 22, 58, 212);
		dmc_label_w(btn, &ds_small_muted, TR(tiles[i].sub_de, tiles[i].sub_en), 22, 88, 218);
	}

	// Footer.
	char txt[96];
	s_printf(txt, "DMC Hekate %s \xFA hekate %d.%d.%d \xFA Nyx %d.%d.%d", DMC_VERSION,
		DMC_BASE_MJ, DMC_BASE_MN, DMC_BASE_HF, NYX_VER_MJ, NYX_VER_MN, NYX_VER_HF);
	dmc_label(home, &ds_small_muted, txt, 40, 676);
	lv_obj_t *hint = dmc_label(home, &ds_small_muted, TR("Touch oder Steuerkreuz \xFA A Öffnen \xFA B Zurück", "Touch or D-pad \xFA A Open \xFA B Back"), 0, 0);
	lv_obj_set_pos(hint, 1240 - lv_obj_get_width(hint), 676);
}

void dmc_home_refresh()
{
	if (!home)
		return;
	dmc_entries_scan();
	_home_fill();
}

void dmc_home_show(bool show)
{
	dmc_nav_hide();
	if (show)
		dmc_home_refresh();
	lv_obj_set_hidden(home, !show);
}

void dmc_home_create()
{
	dmc_ui_init_styles();

	if (!sd_mount())
	{
		dmc_cfg_load();
		sd_unmount();
	}

	home = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(home, &ds_screen);
	lv_obj_set_size(home, LV_HOR_RES, LV_VER_RES);

	dmc_entries_scan();
	_home_fill();

	lv_task_create(_header_task, 2000, LV_TASK_PRIO_LOW, NULL);
	lv_task_t *once = lv_task_create(_sd_info_task, dmc_cfg.no_animation ? 300 : 2200, LV_TASK_PRIO_LOWEST, NULL);
	lv_task_once(once);

	if (!dmc_cfg.no_animation)
		dmc_boot_animation();
}

/* --- Boot animation: the logo fades in while a red line runs below it --- */

static lv_obj_t *splash, *splash_logo, *splash_line;

static void _anim_opa(void *obj, int32_t v)
{
	lv_obj_set_opa_scale(obj, v);
}

static void _anim_line(void *obj, int32_t v)
{
	lv_obj_set_width(obj, v);
	lv_obj_set_x(obj, (LV_HOR_RES - v) / 2);
}

static void _splash_end(void *param)
{
	lv_obj_del(splash);
}

void dmc_boot_animation()
{
	splash = lv_obj_create(lv_layer_top(), NULL);
	lv_obj_set_style(splash, &ds_screen);
	lv_obj_set_size(splash, LV_HOR_RES, LV_VER_RES);

	splash_logo = lv_img_create(splash, NULL);
	lv_img_set_src(splash_logo, &dmc_logo_large);
	lv_obj_align(splash_logo, NULL, LV_ALIGN_CENTER, 0, -30);
	lv_obj_set_opa_scale_enable(splash_logo, true);
	lv_obj_set_opa_scale(splash_logo, LV_OPA_TRANSP);

	splash_line = lv_obj_create(splash, NULL);
	lv_obj_set_style(splash_line, &ds_btn_red);
	lv_obj_set_size(splash_line, 4, 6);
	lv_obj_set_pos(splash_line, 638, 560);

	lv_anim_t a;
	memset(&a, 0, sizeof(a));
	a.var = splash_logo;
	a.fp = _anim_opa;
	a.path = lv_anim_path_ease_out;
	a.start = LV_OPA_TRANSP;
	a.end = LV_OPA_COVER;
	a.time = 700;
	lv_anim_create(&a);

	a.var = splash_line;
	a.fp = _anim_line;
	a.path = lv_anim_path_ease_in_out;
	a.start = 4;
	a.end = 760;
	a.time = 1300;
	lv_anim_create(&a);

	// Ends on its own even if frames are slow.
	lv_task_t *task = lv_task_create(_splash_end, 1700, LV_TASK_PRIO_LOW, NULL);
	lv_task_once(task);
}
