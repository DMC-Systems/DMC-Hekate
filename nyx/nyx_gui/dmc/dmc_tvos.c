/*
 * DMC Hekate - DMC TV OS
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

static dmc_entry_t *_find()
{
	static const u8 order[] = { DMC_SYS_TVOS, DMC_SYS_ANDROID };
	for (u32 k = 0; k < sizeof(order); k++)
		for (u32 i = 0; i < dmc_entry_cnt; i++)
			if (dmc_entries[i].type == order[k])
				return &dmc_entries[i];

	return NULL;
}

static lv_res_t _start_action(lv_obj_t *btn)
{
	dmc_entry_t *e = _find();
	if (e)
		dmc_entry_start(e);

	return LV_RES_OK;
}

static lv_res_t _launch_action(lv_obj_t *btn)
{
	dmc_open_launch();

	return LV_RES_OK;
}

static bool _is_android_part(const char *name)
{
	static const char *names[] = { "super", "userdata", "UDA", "APP", "vendor", "boot", "recovery", "dtb", "cache", "CAC", "misc", "MSC", "metadata", "MDA", "SOS", "LNX", "DTB" };
	for (u32 i = 0; i < ARRAY_SIZE(names); i++)
		if (!strcmp(names[i], name))
			return true;

	return false;
}

// Read only. This page never writes to a partition or to the table.
static u32 _partitions(lv_obj_t *list)
{
	char name[40], size[24];
	u32 found = 0;
	u32 sectors = sizeof(gpt_t) / SD_BLOCKSIZE;
	gpt_t *gpt = zalloc(sizeof(gpt_t));

	if (!sdmmc_storage_read(&sd_storage, 1, sectors, gpt) && !memcmp(&gpt->header.signature, "EFI PART", 8))
	{
		for (u32 i = 0; i < 128 && i < gpt->header.num_part_ents; i++)
		{
			gpt_entry_t *e = &gpt->entries[i];
			if (!e->lba_start || e->lba_end < e->lba_start)
				continue;
			for (u32 c = 0; c < 36; c++)
				name[c] = e->name[c] < 127 ? e->name[c] : '?';
			name[36] = 0;
			if (!_is_android_part(name))
				continue;
			dmc_size_str(size, (e->lba_end - e->lba_start + 1) * SD_BLOCKSIZE);
			dmc_row(list, ICO_HARD_DRIVE, name, NULL, size, DC_TEXT, NULL, 0);
			found++;
		}
	}
	free(gpt);

	return found;
}

void dmc_open_tvos()
{
	char ver[64];

	lv_obj_t *body = dmc_page_open(ICO_TV, "DMC TV OS", NULL);
	dmc_entry_t *e = _find();
	lv_obj_t *list = dmc_list(body, 456, 0, 800, 612);

	bool sd = !sd_mount();
	if (!sd || !dmc_ini_get("dmc/tvos/version.ini", "tvos", "version", ver, sizeof(ver)))
		strcpy(ver, TR("Version unbekannt", "Version unknown"));

	lv_obj_t *card = dmc_card(body, 40, 0, 396, 552);
	dmc_label(card, &ds_ico84_red, ICO_TV, 32, 40);
	dmc_label_w(card, &ds_title, e ? e->name : TR("Nicht gefunden", "Not found"), 32, 150, 332);
	if (e)
	{
		dmc_label_w(card, &ds_body_muted, ver, 32, 202, 332);
		dmc_text(card, &ds_small_muted, e->type == DMC_SYS_TVOS ? TR("Als DMC TV OS erkannt.", "Detected as DMC TV OS.")
			: TR("Das ist der erste Android-Eintrag. Ist es nicht DMC TV OS, ordne den richtigen im Launch Center zu.",
				 "This is the first Android entry. If it is not DMC TV OS, assign the right one in the Launch Center."), 32, 246, 332);
		dmc_button(card, true, ICO_PLAY, TR("Starten", "Start"), 32, 388, 332, _start_action);
	}
	else
		dmc_text(card, &ds_small_muted, TR("Es gibt keinen Booteintrag mit l4t=1 für Android. Die Installationspakete für Android legen ihn normalerweise in bootloader/ini/ an.",
			"There is no boot entry with l4t=1 for Android. Android install packages normally create it in bootloader/ini/."), 32, 202, 332);
	dmc_button(card, false, ICO_ROCKET, "Launch Center", 32, 460, 332, _launch_action);

	if (sd)
	{
		if (!_partitions(list))
			dmc_text(lv_page_get_scrl(list), &ds_body_muted, TR("Keine Android-Partitionen auf der SD-Karte gefunden.", "No Android partitions found on the SD card."), 10, 10, 700);
		sd_unmount();
	}
}
