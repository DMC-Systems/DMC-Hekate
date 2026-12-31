/*
 * DMC Hekate - Payload Manager, hardware monitor and power menu
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#include "../frontend/gui.h"

/* --- Payload Manager --- */

static dirlist_t *payloads = NULL;
static char sel_path[DMC_PATH_MAX];

static void _payload_ok(void *arg)
{
	nyx_launch_payload_path(sel_path, false);
	dmc_toast(DC_ERR, TR("Payload konnte nicht gestartet werden", "Could not start the payload")); // Only reached on error.
}

static lv_res_t _payload_action(lv_obj_t *btn)
{
	s_printf(sel_path, "bootloader/payloads/%s", payloads->name[lv_obj_get_free_num(btn)]);
	dmc_dialog(TR("Payload starten?", "Start payload?"), sel_path, TR("Starten", "Start"), _payload_ok, NULL);

	return LV_RES_OK;
}

void dmc_open_payloads()
{
	char path[320], size[24], sub[64];

	lv_obj_t *body = dmc_page_open(ICO_ZAP, "Payload Manager", NULL);

	free(payloads);
	payloads = NULL;
	if (!sd_mount())
		payloads = dirlist("bootloader/payloads", "*.bin", 0);

	if (!payloads)
	{
		dmc_label(body, &ds_title, TR("Keine Payloads", "No payloads"), 40, 40);
		dmc_text(body, &ds_body_muted, TR("Kopiere .bin-Dateien nach bootloader/payloads/.", "Copy .bin files to bootloader/payloads/."), 40, 100, 1100);
	}
	else
	{
		lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
		FILINFO *fno = malloc(sizeof(FILINFO));
		for (u32 i = 0; i < DIR_MAX_ENTRIES && payloads->name[i]; i++)
		{
			s_printf(path, "bootloader/payloads/%s", payloads->name[i]);
			bool ok = !f_stat(path, fno) && fno->fsize && fno->fsize <= 0x30000;
			dmc_size_str(size, fno->fsize);
			strcpy(sub, ok ? "" : TR("Zu groß oder leer, kann nicht gestartet werden", "Too big or empty, can't be started"));
			dmc_row(list, ICO_ZAP, payloads->name[i], sub, size, DC_MUTED, ok ? _payload_action : NULL, i);
		}
		free(fno);
	}
	sd_unmount();
}

/* --- Hardware monitor --- */

#define MON_CNT 6

static lv_task_t *mon_task = NULL;
static lv_obj_t *mon_val[MON_CNT], *mon_sub[MON_CNT], *mon_bar[MON_CNT];
static u64 mon_free = 0;

static void _mon_set(u32 i, const char *val, const char *sub, int pct)
{
	lv_label_set_text(mon_val[i], val);
	lv_label_set_text(mon_sub[i], sub);
	if (mon_bar[i])
		lv_obj_set_width(mon_bar[i], MAX(6, 316 * MIN(MAX(pct, 0), 100) / 100));
}

static void _mon_update(void *param)
{
	char val[48], sub[96];
	int soc = 0, volt = 0, curr = 0, temp = 0, charge = 0, full = 0, design = 0;
	u32 duty = 0, rpm = 0;
	const char *point = dmc_cfg.english ? "." : ",";

	max17050_get_property(MAX17050_RepSOC,  &soc);
	max17050_get_property(MAX17050_VCELL,   &volt);
	max17050_get_property(MAX17050_Current, &curr);
	max17050_get_property(MAX17050_TEMP,    &temp);
	max17050_get_property(MAX17050_FullCAP, &full);
	max17050_get_property(MAX17050_DesignCap, &design);
	bq24193_get_property(BQ24193_ChargeStatus, &charge);

	int pct = (soc >> 8) & 0xFF;
	s_printf(val, "%d%%", pct);
	s_printf(sub, "%s, %d mV, %d mA", charge ? TR("Lädt", "Charging") : TR("Akkubetrieb", "On battery"), volt, curr / 1000);
	_mon_set(0, val, sub, pct);

	int soc_t = tmp451_get_soc_temp(true);
	s_printf(val, "%d \xF8""C", soc_t);
	s_printf(sub, TR("Platine %d \xF8""C", "Board %d \xF8""C"), tmp451_get_pcb_temp(true));
	_mon_set(1, val, sub, soc_t);

	int health = design ? full / (design / 100) : 0;
	s_printf(val, "%d%%", health);
	s_printf(sub, TR("%d von %d mAh, %d%s%d \xF8""C", "%d of %d mAh, %d%s%d \xF8""C"), full / 1000, design / 1000, temp / 10, point, temp < 0 ? 0 : temp % 10);
	_mon_set(2, val, sub, health);

	fan_get_speed(&duty, &rpm);
	s_printf(val, "%d", rpm);
	s_printf(sub, TR("Umdrehungen pro Minute, %d%%", "Revolutions per minute, %d%%"), duty * 100 / 236);
	_mon_set(3, val, sub, duty * 100 / 236);
}

static void _mon_close(void *arg)
{
	if (mon_task)
		lv_task_del(mon_task);
	mon_task = NULL;
}

static lv_res_t _classic_action(lv_obj_t *btn)
{
	dmc_page_close();
	nyx_show_classic(true);

	return LV_RES_INV;
}

void dmc_open_monitor()
{
	static const char *icons[MON_CNT] = { ICO_BATTERY, ICO_THERMOMETER, ICO_SHIELD, ICO_FAN, ICO_SAVE, ICO_MEMORY_STICK };
	const char *names[MON_CNT] = {
		TR("Akku", "Battery"), TR("Prozessor", "Processor"), TR("Akkuzustand", "Battery health"),
		TR("Lüfter", "Fan"), "microSD", TR("Arbeitsspeicher", "Memory")
	};
	static const char *modes[] = { "-", "1-bit, 25 MB/s", "4-bit, 25 MB/s", "UHS SDR82", "UHS SDR104" };
	char val[48], sub[96], size[24];

	lv_obj_t *body = dmc_page_open(ICO_ACTIVITY, TR("Hardware Monitor", "Hardware monitor"), _mon_close);
	dmc_button(lv_obj_get_parent(body), false, ICO_WRENCH, TR("Alle Details", "All details"), 940, 18, 300, _classic_action);

	for (u32 i = 0; i < MON_CNT; i++)
	{
		lv_obj_t *card = dmc_card(body, 40 + (i % 3) * 408, (i / 3) * 280, 384, 260);
		dmc_label(card, &ds_ico26_red, icons[i], 28, 28);
		dmc_label(card, &ds_bold, names[i], 68, 26);
		mon_val[i] = dmc_label(card, &ds_title, "-", 28, 86);
		mon_sub[i] = dmc_label(card, &ds_small_muted, "", 28, 142);

		lv_obj_t *bg = lv_obj_create(card, NULL);
		lv_obj_set_style(bg, &ds_btn);
		lv_obj_set_pos(bg, 28, 206);
		lv_obj_set_size(bg, 328, 12);
		mon_bar[i] = lv_obj_create(card, NULL);
		lv_obj_set_style(mon_bar[i], &ds_btn_red);
		lv_obj_set_pos(mon_bar[i], 28, 206);
		lv_obj_set_size(mon_bar[i], 6, 12);
	}

	if (!sd_mount())
	{
		u64 total = (u64)(sd_fs.n_fatent - 2) * sd_fs.csize * SD_BLOCKSIZE;
		mon_free = dmc_sd_free();
		u16 *err = sd_get_error_count();
		dmc_size_str(val, mon_free);
		strcat(val, TR(" frei", " free"));
		dmc_size_str(size, total);
		u32 mode = sd_get_mode();
		s_printf(sub, TR("von %s, %s, Fehler: %d", "of %s, %s, errors: %d"), size, mode < ARRAY_SIZE(modes) ? modes[mode] : "?", err[0] + err[1] + err[2]);
		_mon_set(4, val, sub, total ? 100 - (int)(mon_free / (total / 100 + 1)) : 0);
		sd_unmount();
	}
	else
		_mon_set(4, TR("Nicht lesbar", "Not readable"), "", 0);

	heap_monitor_t heap;
	heap_monitor(&heap, false);
	dmc_size_str(val, heap.used);
	strcpy(sub, TR("von 256 MB für den Bootloader belegt", "of 256 MB for the bootloader in use"));
	_mon_set(5, val, sub, heap.used / (IPL_HEAP_SZ / 100));

	_mon_update(NULL);
	mon_task = lv_task_create(_mon_update, 1000, LV_TASK_PRIO_LOW, NULL);
}

/* --- Power --- */

static lv_res_t _off_action(lv_obj_t *btn)
{
	sd_end();
	power_set_state(POWER_OFF_RESET);

	return LV_RES_OK;
}

static lv_res_t _rcm_action(lv_obj_t *btn)
{
	sd_end();
	power_set_state(h_cfg.rcm_patched ? POWER_OFF_REBOOT : REBOOT_RCM);

	return LV_RES_OK;
}

// The original dialog has extra checks for units with changed memory.
static lv_res_t _ofw_action(lv_obj_t *btn)
{
	nyx_open_reboot_dialog();

	return LV_RES_OK;
}

/*
 * Load the first stage from the card again, so that an update is active right
 * away. Fall back to the copy in memory.
 */
void nyx_dmc_reload(void *arg)
{
	nyx_launch_payload_path("bootloader/update.bin", true);
	reload_nyx(NULL, true);
}

static lv_res_t _reload_action(lv_obj_t *btn)
{
	nyx_dmc_reload(NULL);

	return LV_RES_OK;
}

void dmc_open_power()
{
	lv_obj_t *body = dmc_page_open(ICO_POWER, TR("Ausschalten und Neustarten", "Power"), NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);

	dmc_row(list, ICO_POWER, TR("Ausschalten", "Power off"), NULL, NULL, 0, _off_action, 0);
	dmc_row(list, ICO_ZAP, h_cfg.rcm_patched ? TR("Neu starten", "Restart") : TR("Neustart in den RCM-Modus", "Restart into RCM mode"),
		h_cfg.rcm_patched ? NULL : TR("Danach den RCM Loader anschließen, der Jig wird nicht gebraucht", "Connect the RCM loader afterwards, no jig needed"), NULL, 0, _rcm_action, 0);
	dmc_row(list, ICO_GAMEPAD_2, TR("Original-System ohne Bootloader", "Stock system without bootloader"),
		TR("Öffnet die Auswahl von hekate", "Opens the hekate dialog"), NULL, 0, _ofw_action, 0);
	dmc_row(list, ICO_REFRESH_CW, TR("DMC Hekate neu laden", "Reload DMC Hekate"),
		TR("Lädt Bootloader und Einstellungen neu von der SD-Karte", "Loads bootloader and settings from the SD card again"), NULL, 0, _reload_action, 0);
}
