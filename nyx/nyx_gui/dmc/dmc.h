/*
 * DMC Hekate - user interface built on top of Nyx
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#ifndef _DMC_H_
#define _DMC_H_

#include <string.h>
#include <stdlib.h>

#include <bdk.h>
#include <libs/fatfs/ff.h>
#include <libs/lvgl/lvgl.h>

#include "../config.h"
#include "dmc_assets.h"

#ifndef DMC_VERSION
#define DMC_VERSION "0.0.0-dev"
#endif

/*
 * SD card layout.
 *  bootloader/dmc/  program files, replaced by updates
 *  dmc/             user data, shared with DMC Hub, never removed by updates
 */
#define DMC_SYS_DIR     "bootloader/dmc"
#define DMC_NYX_PATH    DMC_SYS_DIR"/nyx.bin"
#define DMC_RES_PATH    DMC_SYS_DIR"/res.pak"
#define DMC_NYX_INI     DMC_SYS_DIR"/nyx.ini"
#define DMC_PREV_DIR    DMC_SYS_DIR"/previous"
#define DMC_STOCK_BIN   DMC_SYS_DIR"/hekate_original.bin"
#define DMC_DATA_DIR    "dmc"
#define DMC_CFG_PATH    DMC_DATA_DIR"/config.ini"
#define DMC_MODS_DIR    DMC_DATA_DIR"/mods"
#define DMC_BACKUP_DIR  DMC_DATA_DIR"/backups/config"
#define DMC_LOG_DIR     DMC_DATA_DIR"/logs"
#define DMC_STAGED_DIR  DMC_DATA_DIR"/updates/dmc-hekate"
#define AMS_CONTENTS    "atmosphere/contents"

#define DMC_PATH_MAX 512

/* Palette. */
#define DC_BG       0x131417
#define DC_SURFACE  0x1E2025
#define DC_SURFACE2 0x292C33
#define DC_LINE     0x363A43
#define DC_RED      0xE4102B
#define DC_RED_DARK 0x5A0C18
#define DC_TEXT     0xF5F6F8
#define DC_MUTED    0x9BA1AD
#define DC_OK       0x3DD17F
#define DC_WARN     0xFFB020
#define DC_ERR      0xFF5A4D

/* German first, English second. Encoded as CP850, see Makefile. */
#define TR(de, en) (dmc_cfg.english ? (en) : (de))

typedef struct _dmc_config_t
{
	bool english;
	bool no_animation;
	bool dev_mode;
	char last[64];      // Name of the entry that was started last.
	char tvos[64];      // Entry that is DMC TV OS. Empty: automatic.
	char favs[8][64];
} dmc_config_t;

extern dmc_config_t dmc_cfg;

int  dmc_cfg_load();
int  dmc_cfg_save();

/* --- dmc_ui.c: widgets and navigation --- */
extern lv_style_t ds_screen, ds_clear, ds_card, ds_card_pr, ds_hero, ds_row, ds_row_pr;
extern lv_style_t ds_btn, ds_btn_pr, ds_btn_red, ds_btn_red_pr;
extern lv_style_t ds_small, ds_small_muted, ds_body, ds_body_muted, ds_bold, ds_title;
extern lv_style_t ds_ico26, ds_ico26_red, ds_ico44_red, ds_ico84_red, ds_ico84;

typedef void (*dmc_cb_t)(void *arg);

void      dmc_ui_init_styles();
lv_obj_t *dmc_page_open(const char *icon, const char *title, dmc_cb_t on_close);
void      dmc_page_close();
void      dmc_page_reopen(dmc_cb_t open); // Close the top page and open it again with fresh data.
u32       dmc_page_depth();
void      dmc_ui_back();
lv_obj_t *dmc_label(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y);
lv_obj_t *dmc_label_w(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y, int w);
lv_obj_t *dmc_text(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y, int w);
lv_obj_t *dmc_card(lv_obj_t *parent, int x, int y, int w, int h);
lv_obj_t *dmc_button(lv_obj_t *parent, bool red, const char *icon, const char *text, int x, int y, int w, lv_action_t action);
lv_obj_t *dmc_list(lv_obj_t *parent, int x, int y, int w, int h);
lv_obj_t *dmc_row(lv_obj_t *list, const char *icon, const char *title, const char *sub, const char *right, u32 right_color, lv_action_t action, u32 num);
void      dmc_dialog(const char *title, const char *text, const char *ok, dmc_cb_t on_ok, void *arg);
void      dmc_toast(u32 color, const char *text);
void      dmc_busy(const char *text);     // Show or update the blocking overlay.
void      dmc_busy_end();
bool      dmc_nav(int dx, int dy, s16 *x, s16 *y); // D-pad navigation. True if a button got the focus.
void      dmc_nav_hide();
bool      dmc_nav_active();

/* --- dmc_fs.c: file helpers. All of them expect a mounted SD card. --- */
bool dmc_exists(const char *path);
bool dmc_is_dir(const char *path);
int  dmc_mkdirs(const char *path);
int  dmc_copy_file(const char *src, const char *dst);
int  dmc_copy_tree(const char *src, const char *dst);
int  dmc_delete_tree(const char *path);
int  dmc_sha256_file(const char *path, char *hex, u32 *size);
int  dmc_tree_size(const char *path, u64 *size, u32 *files);
void dmc_timestamp(char *out);           // YYYY-MM-DD_HHMMSS
void dmc_size_str(char *out, u64 bytes);
u64  dmc_sd_free();
void dmc_from_utf8(char *text);
bool dmc_ini_get(const char *path, const char *section, const char *key, char *out, u32 max);
bool dmc_strcasestr(const char *text, const char *part);

/* --- dmc_launch.c --- */
enum { DMC_SYS_EMUMMC, DMC_SYS_SYSMMC, DMC_SYS_STOCK, DMC_SYS_TVOS, DMC_SYS_ANDROID, DMC_SYS_LINUX, DMC_SYS_PAYLOAD };

typedef struct _dmc_entry_t
{
	char name[64];
	char icon[128];
	u8   idx;   // Index as counted by the first stage.
	u8   list;  // 0: hekate_ipl.ini, 1: bootloader/ini.
	u8   type;
	bool fav;
} dmc_entry_t;

#define DMC_MAX_ENTRIES 64
extern dmc_entry_t dmc_entries[DMC_MAX_ENTRIES];
extern u32 dmc_entry_cnt;

void        dmc_entries_scan();           // Mounts the SD card by itself.
dmc_entry_t *dmc_entry_find(const char *name);
dmc_entry_t *dmc_entry_default();         // Last started, else first favourite, else first.
const char  *dmc_entry_type_name(u32 type);
const char  *dmc_entry_type_icon(u32 type);
void        dmc_entry_start(dmc_entry_t *e);

/* --- dmc_mods.c --- */
int  dmc_mods_disable_all(u32 *count);
int  dmc_mods_restore_all(u32 *count);
bool dmc_mods_all_disabled();

/* --- dmc_update.c --- */
bool dmc_version_read(const char *nyx_path, char *out);
void dmc_ams_version(char *out);
lv_res_t dmc_rollback_action(lv_obj_t *btn);

/* --- Pages --- */
void dmc_home_create();
void dmc_home_refresh();
void dmc_home_show(bool show);
void dmc_boot_animation();
void dmc_open_launch();
void dmc_open_store();
void dmc_open_mods();
void dmc_open_update();
void dmc_open_tvos();
void dmc_open_backup();
void dmc_open_recovery();
void dmc_open_files();
void dmc_open_dir(const char *path);
void dmc_open_payloads();
void dmc_open_monitor();
void dmc_open_settings();
void dmc_open_power();

/* --- Provided by Nyx (nyx.c, frontend/gui.c) --- */
void nyx_launch_entry(u8 idx, u8 list);
void nyx_launch_payload_path(const char *path, bool is_bootloader); // Only returns on error.
void nyx_show_classic(bool show);
void nyx_dmc_reload(void *arg);
void nyx_open_reboot_dialog();
void nyx_open_emmc_tool(bool restore);

#endif
