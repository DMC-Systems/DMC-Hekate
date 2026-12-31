/*
 * DMC Hekate - Mod Manager
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

/*
 * Atmosphere loads game mods from atmosphere/contents/<title id>/. The Mod
 * Manager never touches files inside of such a folder. It only moves whole
 * folders:
 *
 *   dmc/mods/<title id>/<profile>/    profiles that are not in use
 *   dmc/mods/<title id>/state.ini     name of the profile that is in use
 *   atmosphere/contents/<title id>/   the profile that is in use
 *
 * A rename inside one FAT volume only changes directory entries, so switching
 * is instant for any size. State is written before the second rename. After a
 * power loss the content folder is missing in the worst case, which reads as
 * "original game", and no profile is lost.
 */

#define MAX_TITLES   64
#define MAX_PROFILES 32
#define NAME_LEN     64

typedef struct _title_t
{
	char tid[17];
	char active[NAME_LEN]; // Empty: original game.
	u32  stored;           // Number of profiles that are not in use.
} title_t;

static title_t *titles = NULL;
static u32 title_cnt = 0;
static title_t cur;
static char (*profiles)[NAME_LEN] = NULL;
static u32 profile_cnt = 0;

static bool _is_tid(const char *name)
{
	u32 i = 0;
	for (; name[i]; i++)
	{
		char c = name[i];
		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
			return false;
	}

	return i == 16;
}

// Homebrew sysmodules and system titles live in the same folder. They are not game mods.
static bool _is_game(const char *tid)
{
	return !strncmp(tid, "01", 2) && strncmp(tid, "01000000000", 11);
}

static void _upper(char *s)
{
	for (; *s; s++)
		if (*s >= 'a' && *s <= 'z')
			*s -= 32;
}

static const char *_game_name(const char *tid)
{
	static char name[NAME_LEN];
	char path[96];

	// DMC Hub writes the names of installed games here.
	if (!strcmp(tid, "0100152000022000"))
		return "Mario Kart 8 Deluxe";
	s_printf(path, DMC_MODS_DIR"/%s/title.ini", tid);
	if (dmc_ini_get(path, "title", "name", name, sizeof(name)))
		return name;

	return tid;
}

static void _content_path(char *out, const char *tid)
{
	s_printf(out, AMS_CONTENTS"/%s", tid);
}

static void _profile_path(char *out, const char *tid, const char *profile)
{
	s_printf(out, DMC_MODS_DIR"/%s/%s", tid, profile);
}

static int _state_write(const char *tid, const char *profile)
{
	char path[96], buf[NAME_LEN + 32];
	s_printf(path, DMC_MODS_DIR"/%s", tid);
	int res = dmc_mkdirs(path);
	if (res)
		return res;
	strcat(path, "/state.ini");
	s_printf(buf, "[state]\nactive=%s\n", profile);

	return sd_save_to_file(buf, strlen(buf), path);
}

static void _state_read(title_t *t)
{
	char path[128];

	t->active[0] = 0;
	_content_path(path, t->tid);
	if (!dmc_is_dir(path))
		return;

	s_printf(path, DMC_MODS_DIR"/%s/state.ini", t->tid);
	if (!dmc_ini_get(path, "state", "active", t->active, NAME_LEN) || !t->active[0])
		strcpy(t->active, TR("Installierte Mod", "Installed mod")); // Not switched by DMC Hekate yet.
}

typedef void (*dir_cb_t)(const char *name);

static void _each_dir(const char *path, dir_cb_t cb)
{
	DIR *dir = malloc(sizeof(DIR));
	FILINFO *fno = malloc(sizeof(FILINFO));
	if (!f_opendir(dir, path))
	{
		while (!f_readdir(dir, fno) && fno->fname[0])
			if (fno->fattrib & AM_DIR)
				cb(fno->fname);
		f_closedir(dir);
	}
	free(fno);
	free(dir);
}

static void _cb_title(const char *name)
{
	if (!_is_tid(name) || !_is_game(name) || title_cnt >= MAX_TITLES)
		return;

	char tid[17];
	strcpy(tid, name);
	_upper(tid);
	for (u32 i = 0; i < title_cnt; i++)
		if (!strcmp(titles[i].tid, tid))
			return;

	strcpy(titles[title_cnt++].tid, tid);
}

static void _cb_profile(const char *name)
{
	if (profile_cnt < MAX_PROFILES && strlen(name) < NAME_LEN)
		strcpy(profiles[profile_cnt++], name);
}

static void _profiles_scan(const char *tid)
{
	char path[96];

	if (!profiles)
		profiles = malloc(MAX_PROFILES * NAME_LEN);
	profile_cnt = 0;
	s_printf(path, DMC_MODS_DIR"/%s", tid);
	_each_dir(path, _cb_profile);
}

static void _titles_scan()
{
	if (!titles)
		titles = malloc(MAX_TITLES * sizeof(title_t));
	memset(titles, 0, MAX_TITLES * sizeof(title_t));
	title_cnt = 0;

	_each_dir(AMS_CONTENTS, _cb_title);
	_each_dir(DMC_MODS_DIR, _cb_title);

	for (u32 i = 0; i < title_cnt; i++)
	{
		_state_read(&titles[i]);
		_profiles_scan(titles[i].tid);
		titles[i].stored = profile_cnt;
	}
}

// profile: name of a stored profile, or an empty string for the original game.
static int _switch_to(const char *tid, const char *profile)
{
	int res;
	title_t t;
	char *content = malloc(DMC_PATH_MAX);
	char *store   = malloc(DMC_PATH_MAX);

	strcpy(t.tid, tid);
	_state_read(&t);
	_content_path(content, tid);

	// Check the new profile before anything is moved.
	if (profile[0])
	{
		_profile_path(store, tid, profile);
		if (!dmc_is_dir(store))
		{
			res = FR_NO_PATH;
			goto out;
		}
	}

	// Store the current one.
	if (t.active[0])
	{
		s_printf(store, DMC_MODS_DIR"/%s", tid);
		res = dmc_mkdirs(store);
		if (res)
			goto out;

		_profile_path(store, tid, t.active);
		if (dmc_exists(store))
		{
			res = FR_EXIST; // Never merge or overwrite.
			goto out;
		}
		res = f_rename(content, store);
		if (res)
			goto out;
	}

	res = _state_write(tid, profile);
	if (!res && profile[0])
	{
		dmc_mkdirs(AMS_CONTENTS);
		_profile_path(store, tid, profile);
		res = f_rename(store, content);
	}

	// Put the old one back if the new one could not be activated.
	if (res && t.active[0])
	{
		_profile_path(store, tid, t.active);
		_state_write(tid, t.active);
		f_rename(store, content);
	}

out:
	free(store);
	free(content);

	return res;
}

/* --- All off / restore --- */

#define ALL_OFF_PATH DMC_MODS_DIR"/all_off.ini"

bool dmc_mods_all_disabled()
{
	return dmc_exists(ALL_OFF_PATH);
}

// Both expect a mounted card.
int dmc_mods_disable_all(u32 *count)
{
	*count = 0;
	if (dmc_mods_all_disabled())
		return FR_OK;

	_titles_scan();

	// Remember first, then switch.
	char *buf = malloc(SZ_16K);
	char *p = buf;
	strcpy(p, "[active]\n");
	p += strlen(p);
	u32 active = 0;
	for (u32 i = 0; i < title_cnt; i++)
	{
		if (!titles[i].active[0])
			continue;
		s_printf(p, "%s=%s\n", titles[i].tid, titles[i].active);
		p += strlen(p);
		active++;
	}

	int res = FR_OK;
	if (active)
	{
		res = dmc_mkdirs(DMC_MODS_DIR);
		if (!res)
			res = sd_save_to_file(buf, p - buf, ALL_OFF_PATH);
	}
	free(buf);

	for (u32 i = 0; i < title_cnt && !res && active; i++)
	{
		if (!titles[i].active[0])
			continue;
		res = _switch_to(titles[i].tid, "");
		if (!res)
			(*count)++;
	}

	return res;
}

int dmc_mods_restore_all(u32 *count)
{
	*count = 0;
	LIST_INIT(secs);
	if (ini_parse(&secs, ALL_OFF_PATH, false))
		return FR_NO_FILE;

	int res = FR_OK;
	LIST_FOREACH_ENTRY(ini_sec_t, sec, &secs, link)
	{
		if (sec->type != INI_CHOICE)
			continue;
		LIST_FOREACH_ENTRY(ini_kv_t, kv, &sec->kvs, link)
		{
			title_t t;
			if (!_is_tid(kv->key))
				continue;
			strcpy(t.tid, kv->key);
			_state_read(&t);
			if (t.active[0]) // Switched by hand in the meantime.
				continue;

			int r = _switch_to(kv->key, kv->val);
			if (!r)
				(*count)++;
			else
				res = r;
		}
	}
	ini_free(&secs);
	if (!res)
		f_unlink(ALL_OFF_PATH);

	return res;
}

/* --- Pages --- */

static void _open(void *arg)
{
	dmc_open_mods();
}

static void _show_error(int res)
{
	char txt[160];
	if (res == FR_EXIST)
		strcpy(txt, TR("Unter diesem Namen ist schon ein Profil gespeichert. Es wurde nichts verändert.",
			"A profile with this name is stored already. Nothing was changed."));
	else
		s_printf(txt, TR("Umschalten fehlgeschlagen (Fehler %d)", "Switching failed (error %d)"), res);
	dmc_toast(DC_ERR, txt);
}

static lv_res_t _toggle_all_action(lv_obj_t *btn)
{
	if (sd_mount())
		return LV_RES_OK;

	u32 cnt = 0;
	bool restore = dmc_mods_all_disabled();
	int res = restore ? dmc_mods_restore_all(&cnt) : dmc_mods_disable_all(&cnt);
	sd_unmount();

	dmc_page_reopen(_open);
	if (res)
		_show_error(res);
	else
	{
		char txt[96];
		s_printf(txt, restore ? TR("%d Mods wieder eingeschaltet", "%d mods turned on again") : TR("%d Mods ausgeschaltet", "%d mods turned off"), cnt);
		dmc_toast(DC_OK, txt);
	}

	return LV_RES_INV;
}

static void _open_title();

static void _reopen_both()
{
	title_t keep = cur;
	dmc_page_close();
	dmc_page_reopen(_open);
	cur = keep;
	if (!sd_mount())
	{
		_state_read(&cur);
		sd_unmount();
	}
	_open_title();
}

static lv_res_t _profile_action(lv_obj_t *btn)
{
	u32 num = lv_obj_get_free_num(btn); // 0: original game, 1: active, 2..: stored.

	if (num == 1 || (!num && !cur.active[0]))
	{
		dmc_toast(DC_OK, TR("Dieses Profil ist schon aktiv", "This profile is active already"));
		return LV_RES_OK;
	}

	if (sd_mount())
		return LV_RES_OK;
	char name[NAME_LEN];
	strcpy(name, num ? profiles[num - 2] : "");
	int res = _switch_to(cur.tid, name);
	sd_unmount();

	_reopen_both();
	if (res)
		_show_error(res);
	else
		dmc_toast(DC_OK, TR("Profil gewechselt", "Profile switched"));

	return LV_RES_INV;
}

static char del_path[DMC_PATH_MAX];

static void _delete_ok(void *arg)
{
	if (sd_mount())
		return;
	dmc_busy(TR("Profil wird gelöscht ...", "Deleting profile ..."));
	int res = dmc_delete_tree(del_path);
	dmc_busy_end();
	sd_unmount();

	_reopen_both();
	if (res)
		dmc_toast(DC_ERR, TR("Löschen fehlgeschlagen", "Deleting failed"));
}

static lv_res_t _delete_action(lv_obj_t *btn)
{
	const char *name = profiles[lv_obj_get_free_num(btn) - 2];
	char *txt = malloc(256);

	_profile_path(del_path, cur.tid, name);
	s_printf(txt, TR("\"%s\" wird endgültig von der SD-Karte gelöscht. Das Spiel selbst und deine Spielstände bleiben unverändert.",
		"\"%s\" is removed from the SD card for good. The game itself and your saves stay as they are."), name);
	dmc_dialog(TR("Profil löschen?", "Delete profile?"), txt, TR("Löschen", "Delete"), _delete_ok, NULL);
	free(txt);

	return LV_RES_OK;
}

// Mods installed by DMC Hub carry their version.
static void _profile_info(const char *dir, char *out)
{
	char path[DMC_PATH_MAX], ver[32], game[32];
	s_printf(path, "%s/dmc_mod.ini", dir);
	if (!dmc_ini_get(path, "mod", "version", ver, sizeof(ver)))
	{
		strcpy(out, TR("Ohne Versionsangabe", "No version information"));
		return;
	}
	if (dmc_ini_get(path, "mod", "game_version", game, sizeof(game)))
		s_printf(out, TR("Version %s, für Spielversion %s", "Version %s, for game version %s"), ver, game);
	else
		s_printf(out, "Version %s", ver);
}

static void _open_title()
{
	lv_obj_t *body = dmc_page_open(ICO_PUZZLE, _game_name(cur.tid), NULL);
	lv_obj_t *list = dmc_list(body, 40, 0, 1216, 540);

	char info[128], path[DMC_PATH_MAX];
	dmc_row(list, ICO_GAMEPAD_2, TR("Originales Spiel", "Original game"), TR("Ohne Mods", "Without mods"),
		cur.active[0] ? NULL : TR("Aktiv", "Active"), DC_OK, _profile_action, 0);

	bool sd = !sd_mount();
	if (cur.active[0])
	{
		_content_path(path, cur.tid);
		_profile_info(path, info);
		dmc_row(list, ICO_PUZZLE, cur.active, info, TR("Aktiv", "Active"), DC_OK, _profile_action, 1);
	}

	_profiles_scan(cur.tid);
	for (u32 i = 0; i < profile_cnt; i++)
	{
		_profile_path(path, cur.tid, profiles[i]);
		_profile_info(path, info);
		lv_obj_t *row = dmc_row(list, ICO_PUZZLE, profiles[i], info, NULL, 0, _profile_action, i + 2);
		lv_obj_t *del = dmc_button(row, false, ICO_TRASH_2, NULL, 1116, 8, 60, _delete_action);
		lv_obj_set_free_num(del, i + 2);
	}
	if (sd)
		sd_unmount();

	s_printf(info, TR("Weitere Profile: Mod-Ordner nach dmc/mods/%s/<Name>/ kopieren.", "More profiles: copy a mod folder to dmc/mods/%s/<name>/."), cur.tid);
	dmc_label(body, &ds_small_muted, info, 40, 566);
}

static lv_res_t _title_action(lv_obj_t *btn)
{
	cur = titles[lv_obj_get_free_num(btn)];
	_open_title();

	return LV_RES_OK;
}

void dmc_open_mods()
{
	lv_obj_t *body = dmc_page_open(ICO_PUZZLE, "Mod Manager", NULL);

	title_cnt = 0;
	bool off = false;
	if (!sd_mount())
	{
		_titles_scan();
		off = dmc_mods_all_disabled();
	}

	bool any = off;
	for (u32 i = 0; i < title_cnt; i++)
		any |= titles[i].active[0] != 0;
	if (any)
		dmc_button(lv_obj_get_parent(body), off, off ? ICO_ROTATE_CCW : ICO_POWER,
			off ? TR("Mods wieder einschalten", "Turn mods on again") : TR("Alle ausschalten", "Turn all off"), 860, 18, 380, _toggle_all_action);

	if (!title_cnt)
	{
		dmc_label(body, &ds_title, TR("Keine Spiel-Mods gefunden", "No game mods found"), 40, 40);
		dmc_text(body, &ds_body_muted, TR("Mods liegen in atmosphere/contents/<Title-ID>/. Nach der Installation erscheinen sie hier und lassen sich als Profile umschalten.",
			"Mods live in atmosphere/contents/<title id>/. Once installed they show up here and can be switched as profiles."), 40, 100, 1100);
	}
	else
	{
		lv_obj_t *list = dmc_list(body, 40, 0, 1216, 612);
		for (u32 i = 0; i < title_cnt; i++)
		{
			char sub[96];
			title_t *t = &titles[i];
			s_printf(sub, TR("%s, %d weitere Profile", "%s, %d more profiles"), t->tid, t->stored);
			dmc_row(list, ICO_GAMEPAD_2, _game_name(t->tid), sub,
				t->active[0] ? t->active : TR("Original", "Original"), t->active[0] ? DC_OK : DC_MUTED, _title_action, i);
		}
	}
	sd_unmount();
}
