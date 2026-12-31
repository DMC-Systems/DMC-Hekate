/*
 * DMC Hekate - file manager
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

#include "../frontend/gui_tools.h"

#define MAX_FILES 1000
#define PER_PAGE  100
#define TEXT_CHUNK 3000

typedef struct _entry_t
{
	char *name;
	u32  size;
	bool dir;
} entry_t;

static entry_t *entries = NULL;
static char *names = NULL;
static u32 entry_cnt = 0;
static u32 page_no = 0;
static char cwd[DMC_PATH_MAX];
static char sel[DMC_PATH_MAX];
static char clip[DMC_PATH_MAX];
static bool clip_cut = false;

static lv_obj_t *list, *lbl_path, *btn_paste;

static void _refresh();

// Deleting or moving these breaks the system or destroys the emuMMC.
static bool _protected(const char *path)
{
	static const char *roots[] = { "Nintendo", "emuMMC", "bootloader", "atmosphere", "switch", "sept", "dmc", "backup", "bootloader/sys", "bootloader/dmc", "bootloader/update.bin", "atmosphere/package3", "atmosphere/stratosphere.romfs" };
	for (u32 i = 0; i < ARRAY_SIZE(roots); i++)
		if (!strcasecmp(path, roots[i]))
			return true;

	return !strncasecmp(path, "emuMMC/", 7) || !strncasecmp(path, "Nintendo/", 9);
}

static void _join(char *out, const char *dir, const char *name)
{
	if (dir[0])
		s_printf(out, "%s/%s", dir, name);
	else
		strcpy(out, name);
}

static int _cmp(const void *a, const void *b)
{
	const entry_t *x = a, *y = b;
	if (x->dir != y->dir)
		return x->dir ? -1 : 1;

	return strcasecmp(x->name, y->name);
}

static int _scan()
{
	const u32 names_sz = SZ_256K;
	u32 used = 0;

	if (!entries)
	{
		entries = malloc(MAX_FILES * sizeof(entry_t));
		names   = malloc(names_sz);
	}
	entry_cnt = 0;

	DIR *dir = malloc(sizeof(DIR));
	FILINFO *fno = malloc(sizeof(FILINFO));
	int res = f_opendir(dir, cwd);
	if (!res)
	{
		while (!(res = f_readdir(dir, fno)) && fno->fname[0])
		{
			if ((fno->fattrib & (AM_HID | AM_SYS)) && !dmc_cfg.dev_mode)
				continue;

			u32 len = strlen(fno->fname) + 1;
			if (entry_cnt >= MAX_FILES || used + len > names_sz)
				break;
			entries[entry_cnt].name = names + used;
			entries[entry_cnt].size = fno->fsize;
			entries[entry_cnt].dir  = fno->fattrib & AM_DIR;
			strcpy(names + used, fno->fname);
			used += len;
			entry_cnt++;
		}
		f_closedir(dir);
	}
	free(fno);
	free(dir);

	qsort(entries, entry_cnt, sizeof(entry_t), _cmp);

	return res;
}

/* --- Text viewer --- */

static char *text = NULL;
static u32 text_len, text_pos;
static lv_obj_t *text_list, *text_lbl;

static void _text_show()
{
	char *buf = malloc(TEXT_CHUNK + 1);
	u32 n = MIN(text_len - text_pos, TEXT_CHUNK);
	u32 k = 0;
	for (u32 i = 0; i < n; i++)
	{
		u8 c = text[text_pos + i];
		if (c == '\t')
			c = ' ';
		if (c == '\n' || c >= 32)
			buf[k++] = c;
	}
	buf[k] = 0;
	dmc_from_utf8(buf);
	lv_label_set_text(text_lbl, buf);
	lv_page_set_scrl_height(text_list, lv_obj_get_height(text_lbl) + 40);
	lv_obj_set_y(lv_page_get_scrl(text_list), 0);
	free(buf);
}

static lv_res_t _text_step_action(lv_obj_t *btn)
{
	if (lv_obj_get_free_num(btn))
	{
		if (text_pos + TEXT_CHUNK < text_len)
			text_pos += TEXT_CHUNK;
	}
	else
		text_pos = text_pos > TEXT_CHUNK ? text_pos - TEXT_CHUNK : 0;
	_text_show();

	return LV_RES_OK;
}

static void _text_close(void *arg)
{
	free(text);
	text = NULL;
}

static void _open_text(const char *path)
{
	FILINFO *fno = malloc(sizeof(FILINFO));
	bool ok = !sd_mount() && !f_stat(path, fno) && fno->fsize && fno->fsize <= SZ_4M;
	free(fno);
	if (ok)
		text = sd_file_read(path, &text_len);
	sd_unmount();
	if (!ok || !text)
	{
		dmc_toast(DC_WARN, TR("Leere, zu große oder nicht lesbare Datei", "Empty, too big or unreadable file"));
		return;
	}

	const char *name = strrchr(path, '/');
	lv_obj_t *body = dmc_page_open(ICO_FILE_TEXT, name ? name + 1 : path, _text_close);
	text_list = dmc_list(body, 40, 0, 1216, 540);
	text_lbl  = dmc_text(lv_page_get_scrl(text_list), &ds_small, "", 4, 4, 1180);
	if (text_len > TEXT_CHUNK)
	{
		dmc_button(body, false, NULL, TR("Zurück", "Previous"), 40, 552, 220, _text_step_action);
		lv_obj_set_free_num(dmc_button(body, false, NULL, TR("Weiter", "Next"), 280, 552, 220, _text_step_action), 1);
	}
	text_pos = 0;
	_text_show();
}

/* --- Actions --- */

static void _op_done(int res, const char *ok)
{
	char txt[96];

	dmc_busy_end();
	sd_unmount();
	_refresh();
	if (res == FR_DENIED)
		dmc_toast(DC_ERR, TR("Nicht genug freier Speicher", "Not enough free space"));
	else if (res)
	{
		s_printf(txt, TR("Fehlgeschlagen (Fehler %d)", "Failed (error %d)"), res);
		dmc_toast(DC_ERR, txt);
	}
	else
		dmc_toast(DC_OK, ok);
}

static void _delete_ok(void *arg)
{
	if (sd_mount())
		return;
	dmc_busy(TR("Wird gelöscht ...", "Deleting ..."));
	_op_done(dmc_delete_tree(sel), TR("Gelöscht", "Deleted"));
}

static lv_res_t _menu_action(lv_obj_t *btn)
{
	u32 num = lv_obj_get_free_num(btn);
	const char *name = strrchr(sel, '/');
	name = name ? name + 1 : sel;

	dmc_page_close();
	switch (num)
	{
	case 0:
		_open_text(sel);
		break;
	case 1:
	case 2:
		if (num == 2 && _protected(sel))
		{
			dmc_toast(DC_WARN, TR("Dieser Ordner gehört zum System und bleibt, wo er ist", "This belongs to the system and stays where it is"));
			break;
		}
		strcpy(clip, sel);
		clip_cut = num == 2;
		lv_obj_set_hidden(btn_paste, false);
		dmc_toast(DC_OK, TR("Wechsle in den Zielordner und tippe auf Einfügen", "Go to the target folder and tap Paste"));
		break;
	case 3:
		if (_protected(sel))
			dmc_toast(DC_WARN, TR("Dieser Ordner gehört zum System und ist geschützt", "This belongs to the system and is protected"));
		else
		{
			char *txt = malloc(DMC_PATH_MAX + 128);
			s_printf(txt, TR("%s\n\nDas lässt sich nicht rückgängig machen.", "%s\n\nThis can't be undone."), sel);
			dmc_dialog(TR("Endgültig löschen?", "Delete for good?"), txt, TR("Löschen", "Delete"), _delete_ok, NULL);
			free(txt);
		}
		break;
	}

	return LV_RES_INV;
}

static lv_res_t _more_action(lv_obj_t *btn)
{
	entry_t *e = &entries[lv_obj_get_free_num(btn)];
	_join(sel, cwd, e->name);

	lv_obj_t *body = dmc_page_open(e->dir ? ICO_FOLDER : ICO_FILE, e->name, NULL);
	lv_obj_t *l = dmc_list(body, 40, 0, 1216, 612);
	if (!e->dir)
		dmc_row(l, ICO_FILE_TEXT, TR("Als Text ansehen", "View as text"), sel, NULL, 0, _menu_action, 0);
	dmc_row(l, ICO_COPY, TR("Kopieren", "Copy"), NULL, NULL, 0, _menu_action, 1);
	dmc_row(l, ICO_SCISSORS, TR("Ausschneiden", "Cut"), NULL, NULL, 0, _menu_action, 2);
	dmc_row(l, ICO_TRASH_2, TR("Löschen", "Delete"), NULL, NULL, 0, _menu_action, 3);

	return LV_RES_OK;
}

static void _up()
{
	char *slash = strrchr(cwd, '/');
	if (slash)
		*slash = 0;
	else
		cwd[0] = 0;
	page_no = 0;
	_refresh();
}

static lv_res_t _entry_action(lv_obj_t *btn)
{
	u32 num = lv_obj_get_free_num(btn);
	if (!entries[num].dir)
		return _more_action(btn);

	if (strlen(cwd) + strlen(entries[num].name) + 2 < DMC_PATH_MAX)
	{
		_join(sel, cwd, entries[num].name);
		strcpy(cwd, sel);
		page_no = 0;
		_refresh();
	}

	return LV_RES_INV;
}

static lv_res_t _up_action(lv_obj_t *btn)
{
	_up();

	return LV_RES_INV;
}

static lv_res_t _page_action(lv_obj_t *btn)
{
	page_no = lv_obj_get_free_num(btn);
	_refresh();

	return LV_RES_INV;
}

static lv_res_t _paste_action(lv_obj_t *btn)
{
	char *dst = malloc(DMC_PATH_MAX);
	const char *name = strrchr(clip, '/');
	name = name ? name + 1 : clip;
	u32 len = strlen(clip);

	if (strlen(cwd) + strlen(name) + 2 >= DMC_PATH_MAX || sd_mount())
	{
		free(dst);
		return LV_RES_OK;
	}
	_join(dst, cwd, name);

	int res;
	dmc_busy(clip_cut ? TR("Wird verschoben ...", "Moving ...") : TR("Wird kopiert. Das kann bei großen Ordnern dauern ...", "Copying. Big folders take a while ..."));
	if (dmc_exists(dst)) // Never overwrite silently.
		res = FR_EXIST;
	else if (!strncmp(clip, dst, len) && dst[len] == '/')
		res = FR_INVALID_PARAMETER;
	else
		res = clip_cut ? f_rename(clip, dst) : dmc_copy_tree(clip, dst);
	free(dst);
	if (!res && clip_cut)
	{
		clip[0] = 0;
		lv_obj_set_hidden(btn_paste, true);
	}
	_op_done(res, TR("Fertig", "Done"));
	if (res == FR_EXIST)
		dmc_toast(DC_WARN, TR("Hier gibt es schon einen Eintrag mit diesem Namen", "There is an entry with this name already"));

	return LV_RES_OK;
}

static lv_res_t _new_action(lv_obj_t *btn)
{
	char *path = malloc(DMC_PATH_MAX), name[32];

	if (strlen(cwd) + 40 >= DMC_PATH_MAX || sd_mount())
	{
		free(path);
		return LV_RES_OK;
	}
	int res = FR_EXIST;
	for (u32 i = 1; i < 100 && res == FR_EXIST; i++)
	{
		s_printf(name, TR("Neuer Ordner %d", "New folder %d"), i);
		_join(path, cwd, name);
		res = f_mkdir(path);
	}
	free(path);
	_op_done(res, TR("Ordner angelegt", "Folder created"));

	return LV_RES_OK;
}

static lv_res_t _usb_action(lv_obj_t *btn)
{
	action_ums_sd(btn);

	return LV_RES_OK;
}

static void _refresh()
{
	char size[24], txt[64];

	dmc_nav_hide();
	int res = sd_mount();
	if (!res)
		res = _scan();
	sd_unmount();

	s_printf(txt, TR("microSD, %d Einträge", "microSD, %d entries"), entry_cnt);
	lv_label_set_text(lbl_path, cwd[0] ? cwd : txt);

	lv_obj_clean(lv_page_get_scrl(list));
	lv_page_set_scrl_height(list, 0);
	lv_obj_set_y(lv_page_get_scrl(list), 0);

	if (cwd[0])
		dmc_row(list, ICO_ARROW_UP, TR("Eine Ebene höher", "One level up"), NULL, NULL, 0, _up_action, 0);
	if (page_no)
		dmc_row(list, ICO_CHEVRON_LEFT, TR("Vorherige Einträge", "Previous entries"), NULL, NULL, 0, _page_action, page_no - 1);

	u32 end = MIN(entry_cnt, (page_no + 1) * PER_PAGE);
	for (u32 i = page_no * PER_PAGE; i < end; i++)
	{
		if (!entries[i].dir)
			dmc_size_str(size, entries[i].size);
		lv_obj_t *row = dmc_row(list, entries[i].dir ? ICO_FOLDER : ICO_FILE, entries[i].name, NULL, NULL, 0, _entry_action, i);
		if (!entries[i].dir)
		{
			lv_obj_t *lbl = dmc_label(row, &ds_body_muted, size, 0, 0);
			lv_obj_align(lbl, NULL, LV_ALIGN_IN_RIGHT_MID, -100, 0);
		}
		lv_obj_t *more = dmc_button(row, false, ICO_ELLIPSIS, NULL, 1116, 8, 60, _more_action);
		lv_obj_set_free_num(more, i);
	}
	if (end < entry_cnt)
		dmc_row(list, ICO_CHEVRON_RIGHT, TR("Weitere Einträge", "More entries"), NULL, NULL, 0, _page_action, page_no + 1);

	if (res)
		dmc_toast(DC_ERR, TR("Ordner konnte nicht gelesen werden", "Could not read the folder"));
}

static u32 open_cnt = 0;

static void _close(void *arg)
{
	open_cnt--;
}

void dmc_open_dir(const char *path)
{
	if (open_cnt) // The page has one state only.
		return;
	open_cnt++;

	strcpy(cwd, path);
	page_no = 0;

	lv_obj_t *body = dmc_page_open(ICO_FOLDER, TR("Dateimanager", "File manager"), _close);
	lv_obj_t *win = lv_obj_get_parent(body);
	btn_paste = dmc_button(win, true, ICO_CLIPBOARD, TR("Einfügen", "Paste"), 584, 18, 200, _paste_action);
	lv_obj_set_hidden(btn_paste, !clip[0]);
	dmc_button(win, false, ICO_FOLDER_PLUS, TR("Neuer Ordner", "New folder"), 800, 18, 248, _new_action);
	dmc_button(win, false, ICO_USB, "USB", 1064, 18, 176, _usb_action);

	lbl_path = dmc_label(body, &ds_body_muted, "", 44, 0);
	list = dmc_list(body, 40, 40, 1216, 572);
	_refresh();
}

void dmc_open_files()
{
	dmc_open_dir("");
}
