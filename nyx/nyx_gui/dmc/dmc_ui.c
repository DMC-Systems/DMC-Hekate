/*
 * DMC Hekate - widgets, page stack and D-pad navigation
 *
 * Copyright (c) 2026 DMC Systems
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include "dmc.h"

lv_style_t ds_screen, ds_clear, ds_card, ds_card_pr, ds_hero, ds_row, ds_row_pr;
lv_style_t ds_btn, ds_btn_pr, ds_btn_red, ds_btn_red_pr;
lv_style_t ds_small, ds_small_muted, ds_body, ds_body_muted, ds_bold, ds_title;
lv_style_t ds_ico26, ds_ico26_red, ds_ico44_red, ds_ico84_red, ds_ico84;

static lv_style_t ds_dim, ds_focus, ds_sb;

#define PAGE_MAX      8
#define SCROLL_MAGIC  0x444D4350 // Marks scrollable lists for the navigation.

typedef struct _page_t
{
	lv_obj_t *obj;
	dmc_cb_t on_close;
} page_t;

static page_t pages[PAGE_MAX];
static u32 page_cnt = 0;

static void _text_style(lv_style_t *s, lv_font_t *font, u32 color)
{
	lv_style_copy(s, &lv_style_plain);
	s->body.empty = 1;
	s->body.padding.hor = 0;
	s->body.padding.ver = 0;
	s->text.font = font;
	s->text.color = LV_COLOR_HEX(color);
	s->text.letter_space = 0;
	s->text.line_space = 2;
}

static void _box_style(lv_style_t *s, u32 color, u32 border, int radius)
{
	lv_style_copy(s, &lv_style_plain);
	s->body.main_color = LV_COLOR_HEX(color);
	s->body.grad_color = s->body.main_color;
	s->body.radius = radius;
	s->body.border.color = LV_COLOR_HEX(border);
	s->body.border.width = border == color ? 0 : 2;
	s->body.border.opa = LV_OPA_COVER;
	s->body.padding.hor = 0;
	s->body.padding.ver = 0;
	s->body.padding.inner = 0;
	s->text.font = &dmc_font_body;
	s->text.color = LV_COLOR_HEX(DC_TEXT);
}

void dmc_ui_init_styles()
{
	_text_style(&ds_small,       &dmc_font_small, DC_TEXT);
	_text_style(&ds_small_muted, &dmc_font_small, DC_MUTED);
	_text_style(&ds_body,        &dmc_font_body,  DC_TEXT);
	_text_style(&ds_body_muted,  &dmc_font_body,  DC_MUTED);
	_text_style(&ds_bold,        &dmc_font_bold,  DC_TEXT);
	_text_style(&ds_title,       &dmc_font_title, DC_TEXT);
	_text_style(&ds_ico26,       &dmc_icons_26,   DC_TEXT);
	_text_style(&ds_ico26_red,   &dmc_icons_26,   DC_RED);
	_text_style(&ds_ico44_red,   &dmc_icons_44,   DC_RED);
	_text_style(&ds_ico84_red,   &dmc_icons_84,   DC_RED);
	_text_style(&ds_ico84,       &dmc_icons_84,   DC_TEXT);

	_box_style(&ds_screen, DC_BG, DC_BG, 0);
	lv_style_copy(&ds_clear, &ds_screen);
	ds_clear.body.empty = 1;

	_box_style(&ds_card,       DC_SURFACE,  DC_SURFACE, 16);
	_box_style(&ds_card_pr,    DC_SURFACE2, DC_RED,     16);
	_box_style(&ds_row,        DC_SURFACE,  DC_SURFACE, 12);
	_box_style(&ds_row_pr,     DC_SURFACE2, DC_RED,     12);
	_box_style(&ds_btn,        DC_SURFACE2, DC_SURFACE2, 12);
	_box_style(&ds_btn_pr,     DC_LINE,     DC_RED,     12);
	_box_style(&ds_btn_red,    DC_RED,      DC_RED,     12);
	_box_style(&ds_btn_red_pr, 0xB00C20,    0xFFFFFF,   12);

	_box_style(&ds_hero, DC_RED_DARK, DC_RED_DARK, 16);
	ds_hero.body.grad_color = LV_COLOR_HEX(DC_SURFACE);

	lv_style_copy(&ds_dim, &ds_screen);
	ds_dim.body.main_color = LV_COLOR_BLACK;
	ds_dim.body.grad_color = LV_COLOR_BLACK;
	ds_dim.body.opa = LV_OPA_70;

	lv_style_copy(&ds_focus, &ds_clear);
	ds_focus.body.radius = 16;
	ds_focus.body.border.color = LV_COLOR_WHITE;
	ds_focus.body.border.width = 3;
	ds_focus.body.border.opa = LV_OPA_COVER;

	_box_style(&ds_sb, DC_LINE, DC_LINE, LV_RADIUS_CIRCLE);
	ds_sb.body.padding.hor = 2;
	ds_sb.body.padding.inner = 6;
}

lv_obj_t *dmc_label(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y)
{
	lv_obj_t *lbl = lv_label_create(parent, NULL);
	lv_label_set_style(lbl, style);
	lv_label_set_text(lbl, text);
	lv_obj_set_pos(lbl, x, y);

	return lbl;
}

// One line, cut with dots.
lv_obj_t *dmc_label_w(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y, int w)
{
	lv_obj_t *lbl = dmc_label(parent, style, text, x, y);
	if (lv_obj_get_width(lbl) > w)
	{
		int h = lv_obj_get_height(lbl);
		lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
		lv_obj_set_size(lbl, w, h);
	}

	return lbl;
}

// Several lines, wrapped.
lv_obj_t *dmc_text(lv_obj_t *parent, lv_style_t *style, const char *text, int x, int y, int w)
{
	lv_obj_t *lbl = lv_label_create(parent, NULL);
	lv_label_set_style(lbl, style);
	lv_label_set_long_mode(lbl, LV_LABEL_LONG_BREAK);
	lv_obj_set_width(lbl, w);
	lv_label_set_text(lbl, text);
	lv_obj_set_pos(lbl, x, y);

	return lbl;
}

lv_obj_t *dmc_card(lv_obj_t *parent, int x, int y, int w, int h)
{
	lv_obj_t *card = lv_obj_create(parent, NULL);
	lv_obj_set_style(card, &ds_card);
	lv_obj_set_pos(card, x, y);
	lv_obj_set_size(card, w, h);
	lv_obj_set_click(card, false);

	return card;
}

static lv_obj_t *_btn_raw(lv_obj_t *parent, lv_style_t *rel, lv_style_t *pr, int x, int y, int w, int h, lv_action_t action)
{
	lv_obj_t *btn = lv_btn_create(parent, NULL);
	lv_btn_set_layout(btn, LV_LAYOUT_OFF);
	lv_btn_set_fit(btn, false, false);
	lv_btn_set_style(btn, LV_BTN_STYLE_REL, rel);
	lv_btn_set_style(btn, LV_BTN_STYLE_PR,  pr);
	lv_btn_set_style(btn, LV_BTN_STYLE_INA, rel);
	lv_obj_set_pos(btn, x, y);
	lv_obj_set_size(btn, w, h);
	if (action)
		lv_btn_set_action(btn, LV_BTN_ACTION_CLICK, action);

	return btn;
}

lv_obj_t *dmc_button(lv_obj_t *parent, bool red, const char *icon, const char *text, int x, int y, int w, lv_action_t action)
{
	lv_obj_t *btn = _btn_raw(parent, red ? &ds_btn_red : &ds_btn, red ? &ds_btn_red_pr : &ds_btn_pr, x, y, w, 60, action);

	lv_obj_t *lbl = NULL;
	if (text && text[0])
		lbl = dmc_label(btn, &ds_bold, text, 0, 0);

	if (icon)
	{
		lv_obj_t *ico = dmc_label(btn, &ds_ico26, icon, 0, 0);
		if (lbl)
		{
			int total = 26 + 12 + lv_obj_get_width(lbl);
			lv_obj_set_pos(ico, (w - total) / 2, 17);
			lv_obj_set_pos(lbl, (w - total) / 2 + 38, 15);
		}
		else
			lv_obj_align(ico, NULL, LV_ALIGN_CENTER, 0, 0);
	}
	else if (lbl)
		lv_obj_align(lbl, NULL, LV_ALIGN_CENTER, 0, 0);

	return btn;
}

lv_obj_t *dmc_list(lv_obj_t *parent, int x, int y, int w, int h)
{
	lv_obj_t *page = lv_page_create(parent, NULL);
	lv_obj_set_pos(page, x, y);
	lv_obj_set_size(page, w, h);
	lv_page_set_style(page, LV_PAGE_STYLE_BG,   &ds_clear);
	lv_page_set_style(page, LV_PAGE_STYLE_SCRL, &ds_clear);
	lv_page_set_style(page, LV_PAGE_STYLE_SB,   &ds_sb);
	lv_page_set_sb_mode(page, LV_SB_MODE_AUTO);
	lv_page_set_scrl_fit(page, false, false);
	lv_page_set_scrl_layout(page, LV_LAYOUT_OFF);
	lv_page_set_scrl_width(page, w);
	lv_page_set_scrl_height(page, 0);
	lv_obj_set_free_num(page, SCROLL_MAGIC);

	return page;
}

#define ROW_H 76

lv_obj_t *dmc_row(lv_obj_t *list, const char *icon, const char *title, const char *sub, const char *right, u32 right_color, lv_action_t action, u32 num)
{
	lv_obj_t *scrl = lv_page_get_scrl(list);
	int w = lv_obj_get_width(list) - 16;
	int y = lv_obj_get_height(scrl);

	lv_obj_t *row = _btn_raw(scrl, &ds_row, action ? &ds_row_pr : &ds_row, 0, y, w, ROW_H, action);
	lv_page_glue_obj(row, true);
	lv_obj_set_free_num(row, num);

	int tx = 24;
	if (icon)
	{
		dmc_label(row, &ds_ico26_red, icon, 24, (ROW_H - 26) / 2);
		tx = 70;
	}

	int rw = 24;
	if (right)
	{
		lv_obj_t *lbl = dmc_label(row, &ds_body, "", 0, 0);
		char *txt = malloc(strlen(right) + 16);
		lv_label_set_recolor(lbl, true);
		s_printf(txt, "#%06X %s#", right_color, right);
		lv_label_set_text(lbl, txt);
		free(txt);
		lv_obj_align(lbl, NULL, LV_ALIGN_IN_RIGHT_MID, -24, 0);
		rw += lv_obj_get_width(lbl) + 20;
	}

	if (sub && sub[0])
	{
		dmc_label_w(row, &ds_bold, title, tx, 11, w - tx - rw);
		dmc_label_w(row, &ds_small_muted, sub, tx, 41, w - tx - rw);
	}
	else
		dmc_label_w(row, &ds_bold, title, tx, (ROW_H - 30) / 2, w - tx - rw);

	lv_page_set_scrl_height(list, y + ROW_H + 10);

	return row;
}

/* --- Page stack --- */

static lv_res_t _back_action(lv_obj_t *btn)
{
	dmc_page_close();

	return LV_RES_INV;
}

static lv_obj_t *_push(lv_obj_t *obj, dmc_cb_t on_close)
{
	if (page_cnt < PAGE_MAX)
	{
		pages[page_cnt].obj = obj;
		pages[page_cnt].on_close = on_close;
		page_cnt++;
	}
	dmc_nav_hide();

	return obj;
}

// Returns the area below the header: 1280 x 624.
lv_obj_t *dmc_page_open(const char *icon, const char *title, dmc_cb_t on_close)
{
	lv_obj_t *win = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(win, &ds_screen);
	lv_obj_set_size(win, LV_HOR_RES, LV_VER_RES);
	_push(win, on_close);

	lv_obj_t *back = _btn_raw(win, &ds_btn, &ds_btn_pr, 40, 18, 60, 60, _back_action);
	lv_obj_align(dmc_label(back, &ds_ico26, ICO_CHEVRON_LEFT, 0, 0), NULL, LV_ALIGN_CENTER, 0, 0);
	dmc_label(win, &ds_ico26_red, icon, 124, 35);
	dmc_label_w(win, &ds_title, title, 164, 25, 1000);

	lv_obj_t *body = lv_obj_create(win, NULL);
	lv_obj_set_style(body, &ds_clear);
	lv_obj_set_pos(body, 0, 96);
	lv_obj_set_size(body, LV_HOR_RES, LV_VER_RES - 96);
	lv_obj_set_click(body, false);

	return body;
}

void dmc_page_close()
{
	if (!page_cnt)
		return;

	page_t page = pages[--page_cnt];
	dmc_nav_hide();
	if (page.on_close)
		page.on_close(NULL);
	lv_obj_del(page.obj);

	if (!page_cnt)
		dmc_home_refresh();
}

void dmc_page_reopen(dmc_cb_t open)
{
	dmc_page_close();
	open(NULL);
}

u32 dmc_page_depth()
{
	return page_cnt;
}

void dmc_ui_back()
{
	// Only if our page is in front. Original Nyx windows close themselves.
	if (page_cnt && lv_obj_get_child(lv_obj_get_parent(pages[page_cnt - 1].obj), NULL) == pages[page_cnt - 1].obj)
		dmc_page_close();
}

/* --- Dialog --- */

typedef struct _dialog_t
{
	dmc_cb_t cb;
	void *arg;
} dialog_t;

static dialog_t dialog;

static lv_res_t _dialog_ok(lv_obj_t *btn)
{
	dialog_t dlg = dialog;
	dmc_page_close();
	if (dlg.cb)
		dlg.cb(dlg.arg);

	return LV_RES_INV;
}

void dmc_dialog(const char *title, const char *text, const char *ok, dmc_cb_t on_ok, void *arg)
{
	lv_obj_t *dim = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dim, &ds_dim);
	lv_obj_set_size(dim, LV_HOR_RES, LV_VER_RES);
	_push(dim, NULL);

	dialog.cb  = on_ok;
	dialog.arg = arg;

	lv_obj_t *box = dmc_card(dim, 0, 0, 760, 100);
	dmc_label_w(box, &ds_title, title, 36, 28, 688);
	lv_obj_t *txt = dmc_text(box, &ds_body, text, 36, 90, 688);

	int y = 90 + lv_obj_get_height(txt) + 30;
	if (ok)
	{
		dmc_button(box, false, NULL, TR("Abbrechen", "Cancel"), 36, y, 334, _back_action);
		dmc_button(box, true,  NULL, ok, 390, y, 334, _dialog_ok);
	}
	else
		dmc_button(box, true, NULL, "OK", 213, y, 334, _back_action);

	lv_obj_set_height(box, y + 60 + 32);
	lv_obj_align(box, NULL, LV_ALIGN_CENTER, 0, 0);
}

/* --- Toast and busy overlay --- */

static lv_obj_t *toast = NULL;
static lv_task_t *toast_task = NULL;

static void _toast_end(void *param)
{
	if (toast_task)
		lv_task_del(toast_task);
	if (toast)
		lv_obj_del(toast);
	toast_task = NULL;
	toast = NULL;
}

void dmc_toast(u32 color, const char *text)
{
	static lv_style_t style;

	_toast_end(NULL);

	_box_style(&style, DC_SURFACE2, color, 14);
	toast = lv_obj_create(lv_layer_top(), NULL);
	lv_obj_set_style(toast, &style);
	lv_obj_set_click(toast, false);
	lv_obj_t *lbl = dmc_label(toast, &ds_body, text, 28, 16);
	if (lv_obj_get_width(lbl) > 1000)
	{
		lv_label_set_long_mode(lbl, LV_LABEL_LONG_BREAK);
		lv_obj_set_width(lbl, 1000);
	}
	lv_obj_set_size(toast, lv_obj_get_width(lbl) + 56, lv_obj_get_height(lbl) + 32);
	lv_obj_align(toast, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, -40);

	toast_task = lv_task_create(_toast_end, 3500, LV_TASK_PRIO_LOW, NULL);
}

static lv_obj_t *busy = NULL;
static lv_obj_t *busy_lbl = NULL;

void dmc_busy(const char *text)
{
	if (!busy)
	{
		busy = lv_obj_create(lv_layer_top(), NULL);
		lv_obj_set_style(busy, &ds_dim);
		lv_obj_set_size(busy, LV_HOR_RES, LV_VER_RES);

		lv_obj_t *box = dmc_card(busy, 290, 290, 700, 140);
		dmc_label(box, &ds_ico44_red, ICO_CLOCK, 40, 48);
		busy_lbl = dmc_text(box, &ds_body, "", 116, 40, 550);
	}
	lv_label_set_text(busy_lbl, text);
	lv_obj_align(busy_lbl, NULL, LV_ALIGN_IN_LEFT_MID, 116, 0);

	// The caller blocks the main loop, so draw now.
	lv_refr_now();
}

void dmc_busy_end()
{
	if (busy)
		lv_obj_del(busy);
	busy = NULL;
	busy_lbl = NULL;
}

/* --- D-pad navigation: moves the pointer to the nearest button --- */

static lv_obj_t *focus = NULL;

void dmc_nav_hide()
{
	if (focus)
		lv_obj_set_hidden(focus, true);
}

static lv_obj_t *focus_root = NULL;

// The window in front, also if it belongs to the original interface.
static lv_obj_t *_front()
{
	lv_obj_t *root = NULL;
	while ((root = lv_obj_get_child(lv_scr_act(), root)))
	{
		if (!lv_obj_get_hidden(root) && lv_obj_get_width(root) >= LV_HOR_RES)
			break;
	}

	return root;
}

bool dmc_nav_active()
{
	if (!focus || lv_obj_get_hidden(focus))
		return false;

	// Never click into a window that opened in the meantime.
	if (_front() != focus_root)
	{
		dmc_nav_hide();
		return false;
	}

	return true;
}

typedef struct _nav_t
{
	int x, y, dx, dy;
	bool first; // Nothing is selected yet.
	int best;
	lv_obj_t *obj;
	lv_obj_t *list;
} nav_t;

static int _abs(int v)
{
	return v < 0 ? -v : v;
}

static void _nav_scan(nav_t *nav, lv_obj_t *obj, lv_obj_t *list)
{
	lv_obj_t *child = NULL;
	while ((child = lv_obj_get_child(obj, child)))
	{
		if (lv_obj_get_hidden(child))
			continue;

		// Only pages, containers and buttons are of interest.
		lv_obj_type_t type;
		lv_obj_get_type(child, &type);
		if (type.type[0] && !strcmp(type.type[0], "lv_btn"))
		{
			if (!lv_btn_get_action(child, LV_BTN_ACTION_CLICK) || !lv_obj_get_click(child))
				continue;

			lv_area_t a;
			lv_obj_get_coords(child, &a);
			int cx = (a.x1 + a.x2) / 2;
			int cy = (a.y1 + a.y2) / 2;

			// Outside of a list, buttons that are off screen can't be reached.
			if (!list && (cx < 0 || cx >= LV_HOR_RES || cy < 0 || cy >= LV_VER_RES))
				continue;

			int along, across;
			if (nav->first)
			{
				// Pages start with the first entry below the header. In a dialog that is Cancel.
				along  = page_cnt ? cx + cy * 4 + (cy < 96 ? 10000 : 0) : _abs(cx - nav->x) + _abs(cy - nav->y) + 8;
				across = 0;
			}
			else if (nav->dx)
			{
				along  = (cx - nav->x) * nav->dx;
				across = (nav->y < a.y1) ? a.y1 - nav->y : (nav->y > a.y2) ? nav->y - a.y2 : 0;
			}
			else
			{
				along  = (cy - nav->y) * nav->dy;
				across = (nav->x < a.x1) ? a.x1 - nav->x : (nav->x > a.x2) ? nav->x - a.x2 : 0;
			}
			if (along < 8)
				continue;

			int score = along + across * 3;
			if (!nav->obj || score < nav->best)
			{
				nav->best = score;
				nav->obj  = child;
				nav->list = list;
			}
		}

		_nav_scan(nav, child, lv_obj_get_free_num(child) == SCROLL_MAGIC ? child : list);
	}
}

bool dmc_nav(int dx, int dy, s16 *x, s16 *y)
{
	if (busy)
		return false;

	// Search in the foremost window only.
	lv_obj_t *root = _front();
	if (!root)
		return false;

	nav_t nav = { .x = *x, .y = *y, .dx = dx, .dy = dy, .first = !dmc_nav_active() };
	_nav_scan(&nav, root, NULL);
	if (!nav.obj)
		return false;

	if (nav.list)
	{
		// Get the row itself, not a button inside of it.
		lv_obj_t *row = nav.obj;
		while (lv_obj_get_parent(row) != lv_page_get_scrl(nav.list))
			row = lv_obj_get_parent(row);
		lv_page_focus(nav.list, row, 0);
	}

	lv_area_t a;
	lv_obj_get_coords(nav.obj, &a);
	*x = (a.x1 + a.x2) / 2;
	*y = (a.y1 + a.y2) / 2;

	if (!focus)
	{
		focus = lv_obj_create(lv_layer_top(), NULL);
		lv_obj_set_style(focus, &ds_focus);
		lv_obj_set_click(focus, false);
	}
	focus_root = root;
	lv_obj_set_hidden(focus, false);
	lv_obj_set_pos(focus, a.x1 - 4, a.y1 - 4);
	lv_obj_set_size(focus, a.x2 - a.x1 + 9, a.y2 - a.y1 + 9);
	lv_obj_set_top(focus, false);

	return _abs(dx) + _abs(dy) > 0;
}
