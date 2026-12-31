/*
 * DMC Hekate - settings
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#include "../frontend/gui_options.h"

dmc_config_t dmc_cfg;

int dmc_cfg_load()
{
	memset(&dmc_cfg, 0, sizeof(dmc_cfg));

	LIST_INIT(secs);
	if (ini_parse(&secs, DMC_CFG_PATH, false))
		return 1;

	LIST_FOREACH_ENTRY(ini_sec_t, sec, &secs, link)
	{
		if (sec->type != INI_CHOICE || strcmp(sec->name, "dmc"))
			continue;

		LIST_FOREACH_ENTRY(ini_kv_t, kv, &sec->kvs, link)
		{
			if (!strcmp(kv->key, "language"))
				dmc_cfg.english = !strcmp(kv->val, "en");
			else if (!strcmp(kv->key, "animation"))
				dmc_cfg.no_animation = !atoi(kv->val);
			else if (!strcmp(kv->key, "devmode"))
				dmc_cfg.dev_mode = atoi(kv->val);
			else if (!strcmp(kv->key, "last"))
				strncpy(dmc_cfg.last, kv->val, sizeof(dmc_cfg.last) - 1);
			else if (!strcmp(kv->key, "tvos_entry"))
				strncpy(dmc_cfg.tvos, kv->val, sizeof(dmc_cfg.tvos) - 1);
			else if (!strncmp(kv->key, "fav", 3) && kv->key[3] >= '0' && kv->key[3] <= '7')
				strncpy(dmc_cfg.favs[kv->key[3] - '0'], kv->val, sizeof(dmc_cfg.favs[0]) - 1);
		}
	}
	ini_free(&secs);

	return 0;
}

int dmc_cfg_save()
{
	char *buf = malloc(SZ_4K);
	char *p = buf;

	s_printf(p, "[dmc]\nlanguage=%s\nanimation=%d\ndevmode=%d\n",
		dmc_cfg.english ? "en" : "de", dmc_cfg.no_animation ? 0 : 1, dmc_cfg.dev_mode ? 1 : 0);
	p += strlen(p);
	if (dmc_cfg.last[0])
		s_printf(p, "last=%s\n", dmc_cfg.last);
	p += strlen(p);
	if (dmc_cfg.tvos[0])
		s_printf(p, "tvos_entry=%s\n", dmc_cfg.tvos);
	p += strlen(p);
	for (u32 i = 0; i < 8; i++)
	{
		if (!dmc_cfg.favs[i][0])
			continue;
		s_printf(p, "fav%d=%s\n", i, dmc_cfg.favs[i]);
		p += strlen(p);
	}

	int res = sd_mount();
	if (!res)
	{
		dmc_mkdirs(DMC_DATA_DIR);
		res = sd_save_to_file(buf, strlen(buf), DMC_CFG_PATH);
		sd_unmount();
	}
	free(buf);

	return res;
}

static void _open(void *arg)
{
	dmc_open_settings();
}

static lv_res_t _lang_action(lv_obj_t *btn)
{
	dmc_cfg.english = !dmc_cfg.english;
	dmc_cfg_save();
	dmc_page_reopen(_open);

	return LV_RES_INV;
}

static lv_res_t _anim_action(lv_obj_t *btn)
{
	dmc_cfg.no_animation = !dmc_cfg.no_animation;
	dmc_cfg_save();
	dmc_page_reopen(_open);

	return LV_RES_INV;
}

static lv_res_t _dev_action(lv_obj_t *btn)
{
	dmc_cfg.dev_mode = !dmc_cfg.dev_mode;
	dmc_cfg_save();
	dmc_page_reopen(_open);

	return LV_RES_INV;
}

static bool _save_hekate_cfg()
{
	if (sd_mount())
		return false;
	int res = create_config_entry();
	sd_unmount();
	if (res)
		dmc_toast(DC_ERR, TR("Einstellung konnte nicht gespeichert werden", "Could not save the setting"));

	return !res;
}

static lv_res_t _autoboot_action(lv_obj_t *btn)
{
	if (!h_cfg.autoboot)
	{
		dmc_dialog(TR("Autostart", "Autostart"),
			TR("Öffne im Launch Center bei einem System das Menü und wähle \"Als Autostart festlegen\".",
			   "Open the menu of a system in the Launch Center and choose \"Set as autostart\"."), NULL, NULL, NULL);
		return LV_RES_OK;
	}

	h_cfg.autoboot = 0;
	h_cfg.autoboot_list = 0;
	_save_hekate_cfg();
	dmc_page_reopen(_open);

	return LV_RES_INV;
}

static lv_res_t _wait_action(lv_obj_t *btn)
{
	static const u8 steps[] = { 0, 1, 3, 5, 10, 15, 20 };
	u32 next = 0;
	for (u32 i = 0; i < sizeof(steps); i++)
	{
		if (steps[i] > h_cfg.bootwait)
		{
			next = steps[i];
			break;
		}
	}
	h_cfg.bootwait = next;
	_save_hekate_cfg();
	dmc_page_reopen(_open);

	return LV_RES_INV;
}

static u32 backlight_old;

static lv_res_t _light_action(lv_obj_t *slider)
{
	h_cfg.backlight = lv_slider_get_value(slider);
	display_backlight_brightness(h_cfg.backlight - 20, 0);

	return LV_RES_OK;
}

static void _on_close(void *arg)
{
	if (backlight_old != h_cfg.backlight)
		_save_hekate_cfg();
}

static lv_res_t _nyx_options_action(lv_obj_t *btn)
{
	create_win_nyx_options(btn);

	return LV_RES_OK;
}

static lv_res_t _about_action(lv_obj_t *btn)
{
	dmc_dialog("DMC Hekate "DMC_VERSION,
		TR("Basiert auf hekate und Nyx von CTCaer, naehrwert und st4rk. Lizenz: GPLv2.\n\n"
		   "Schriften: Inter und Exo 2 (SIL OFL 1.1). Icons: Lucide (ISC).\n"
		   "Grafik: Littlev Graphics Library (MIT). Dateisystem: FatFs von ChaN.\n\n"
		   "Kein offizielles Produkt von Nintendo oder dem hekate-Projekt.",
		   "Based on hekate and Nyx by CTCaer, naehrwert and st4rk. License: GPLv2.\n\n"
		   "Fonts: Inter and Exo 2 (SIL OFL 1.1). Icons: Lucide (ISC).\n"
		   "Graphics: Littlev Graphics Library (MIT). File system: FatFs by ChaN.\n\n"
		   "Not an official product of Nintendo or the hekate project."), NULL, NULL, NULL);

	return LV_RES_OK;
}

void dmc_open_settings()
{
	static lv_style_t bar_bg, bar_ind, bar_knob;
	char txt[64];

	backlight_old = h_cfg.backlight;
	lv_obj_t *body = dmc_page_open(ICO_SETTINGS, TR("Einstellungen", "Settings"), _on_close);

	lv_obj_t *card = dmc_card(body, 40, 0, 1200, 76);
	dmc_label(card, &ds_ico26_red, ICO_SUN, 24, 25);
	dmc_label(card, &ds_bold, TR("Helligkeit", "Brightness"), 70, 23);

	lv_style_copy(&bar_bg, &ds_btn);
	bar_bg.body.radius = LV_RADIUS_CIRCLE;
	bar_bg.body.padding.hor = 0;
	bar_bg.body.padding.ver = 14;
	lv_style_copy(&bar_ind, &ds_btn_red);
	bar_ind.body.radius = LV_RADIUS_CIRCLE;
	bar_ind.body.padding.hor = 0;
	bar_ind.body.padding.ver = 14;
	lv_style_copy(&bar_knob, &ds_btn);
	bar_knob.body.main_color = LV_COLOR_WHITE;
	bar_knob.body.grad_color = LV_COLOR_WHITE;
	bar_knob.body.radius = LV_RADIUS_CIRCLE;

	lv_obj_t *slider = lv_slider_create(card, NULL);
	lv_obj_set_size(slider, 600, 38);
	lv_obj_set_pos(slider, 560, 19);
	lv_slider_set_style(slider, LV_SLIDER_STYLE_BG, &bar_bg);
	lv_slider_set_style(slider, LV_SLIDER_STYLE_INDIC, &bar_ind);
	lv_slider_set_style(slider, LV_SLIDER_STYLE_KNOB, &bar_knob);
	lv_slider_set_range(slider, 30, 220);
	lv_slider_set_value(slider, h_cfg.backlight);
	lv_slider_set_action(slider, _light_action);

	lv_obj_t *list = dmc_list(body, 40, 86, 1216, 524);
	dmc_row(list, ICO_LANGUAGES, TR("Sprache", "Language"), NULL, TR("Deutsch", "English"), DC_TEXT, _lang_action, 0);
	dmc_row(list, ICO_PLAY, TR("Startanimation", "Boot animation"), NULL,
		dmc_cfg.no_animation ? TR("Aus", "Off") : TR("Ein", "On"), DC_TEXT, _anim_action, 0);
	dmc_row(list, ICO_ROCKET, TR("Autostart", "Autostart"),
		h_cfg.autoboot ? TR("Antippen, um den Autostart abzuschalten", "Tap to turn autostart off") : TR("Auswahl im Launch Center", "Choose it in the Launch Center"),
		h_cfg.autoboot ? TR("Ein", "On") : TR("Aus", "Off"), DC_TEXT, _autoboot_action, 0);
	s_printf(txt, "%d s", h_cfg.bootwait);
	dmc_row(list, ICO_CLOCK, TR("Countdown vor dem Autostart", "Countdown before autostart"),
		TR("Leiser halten bricht den Autostart ab", "Hold volume down to cancel autostart"), txt, DC_TEXT, _wait_action, 0);
	dmc_row(list, ICO_WRENCH, TR("Uhrzeit, Joy-Con und USB-Rechte", "Clock, Joy-Con and USB rights"),
		TR("Originale Nyx-Einstellungen, auf Englisch", "Original Nyx settings"), NULL, 0, _nyx_options_action, 0);
	dmc_row(list, ICO_TERMINAL, TR("Entwickler-Modus", "Developer mode"),
		TR("Zeigt versteckte Dateien im Dateimanager", "Shows hidden files in the file manager"),
		dmc_cfg.dev_mode ? TR("Ein", "On") : TR("Aus", "Off"), DC_TEXT, _dev_action, 0);
	dmc_row(list, ICO_INFO, TR("Über DMC Hekate", "About DMC Hekate"), NULL, DMC_VERSION, DC_MUTED, _about_action, 0);
}
