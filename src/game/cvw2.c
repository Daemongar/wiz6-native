#include "game.h"

/* Second part: menus for items and spells in use, trading, merging,
   changing class, and the main menu. */
int cvw_get_choice(char *keys, struct rect *rects)
{
	int r, old, tick;

	tick = 0;
	old = anim_frame;
	if (label_next != -1)
		blink_label();
	by_mouse = 0;
	for (;;) {
		while (key_ready(1) == 0) {
			r = mouse_rect(rects);
			if (mouse_click == 1) {
				by_mouse = 1;
				return r - 1;
			}
			if (tick == 0) {
				anim_frame = (anim_frame + 1) % 2;
				if (label_next != -1 && anim_frame == old)
					blink_label();
			} else {
				wait_short();
				wait_short();
			}
			tick = (tick + 1) % 10;
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

void cvw_member_name(struct window *win, int n)
{
	set_cursor(win, n % 2 * 9 + 0x16, n / 2 + 1);
	puts_font(win, party[n].name, 3);
}

int cvw_choose_member(struct window *win, struct window *win2, int msg, int sel)
{
	int c;
	char none[10];
	int px, py, x, y;
	int i;

	if (nparty < 2)
		return 0;
	win_hide(party_win);
	for (i = 0; i < nparty; i++)
		cvw_draw_member(party_win, i);
	win_show(party_win);
	win_fill(win2, 0x20, 3, 0);
	redraw_all();
	get_message(msg, msg_buf);
	set_cursor(win2, 10 - (text_len(msg_buf) + 1) / 2, 1);
	puts_font(win2, msg_buf, 3);
	px = 8;
	py = 3;
	get_message(0x1f7, none);
	set_cursor(win2, px, py);
	if (mouse_on == 0 && sel == -1)
		win_puts(win2, none, -5);
	else
		puts_font(win2, none, 3);
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 0x16;
		y = i / 2 + 1;
		set_cursor(win2, x, y);
		if (mouse_on == 0 && i == sel)
			win_puts(win2, party[i].name, -5);
		else
			puts_font(win2, party[i].name, 3);
		set_rect(i, win2->x + x, win2->y + y,
		    text_len(party[i].name) + win2->x + x - 1, win2->y + y);
	}
	set_rect(nparty, win2->x + px, win2->y + py,
	    text_len(none) + win2->x + px - 1, win2->y + py);
	set_rect(nparty + 1, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(win2, px, py);
				win_puts(win2, none, -5);
			} else {
				set_cursor(win2, sel % 2 * 9 + 0x16, sel / 2 + 1);
				win_puts(win2, party[sel].name, -5);
			}
		}
		c = cvw_get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			sel = c < nparty ? c : -1;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel != -1) {
					cvw_member_name(win2, sel);
					if (sel % 2 > 0)
						sel--;
					else
						sel = -1;
				}
				break;
			case 2:
				if (sel != -1 && sel - 2 >= 0) {
					cvw_member_name(win2, sel);
					sel -= 2;
				}
				break;
			case 3:
				if (sel == -1) {
					set_cursor(win2, px, py);
					puts_font(win2, none, 3);
					sel = 0;
				} else if (sel % 2 < 1 && sel + 1 < nparty) {
					cvw_member_name(win2, sel);
					sel++;
				}
				break;
			case 4:
				if (sel != -1 && sel + 2 < nparty) {
					cvw_member_name(win2, sel);
					sel += 2;
				}
				break;
			}
	} while (c != 5);
	win_fill(win2, 0x20, 3, 0);
	win_hide(party_win);
	return sel;
}

void cvw_wait_enter(struct window *win)
{
	int spin;

	win_fill(win, 0x20, 3, 0);
	win_draw(win);
	get_message(0x199, num_buf);
	center_text(win, num_buf, 2, 0x12);
	spin = 1;
	do {
		if (any_click())
			spin = 0;
		if (key_ready(1) == 1 && (unsigned char)read_key(1) == '\r')
			spin = 0;
	} while (spin);
	win_fill(win, 0x20, 3, 0);
	win_draw(win);
}

void text_frame(struct window *win)
{
	int i;

	win_fill(win, 0, 1, 0);
	set_cell(win, 0, 0, 9);
	set_cell(win, 0x27, 0, 0xa);
	set_cell(win, 0, 0xf, 6);
	set_cell(win, 0x27, 0xf, 8);
	for (i = 1; i < 0x27; i++) {
		set_cell(win, i, 0, 0xc);
		set_cell(win, i, 0xf, 7);
	}
	for (i = 1; i < 0xf; i++) {
		set_cell(win, 0, i, 4);
		set_cell(win, 0x27, i, 5);
	}
	win_draw(win);
}

void cvw_show_text(struct window *win2, int msg)
{
	int y, x, last;
	struct window *win;
	char *p;

	text_frame(win = open_window(0, 4, 0x28, 0x10, 0x1f, -1, 0, 0));
	y = 1;
	x = 1;
	last = 1;
	do {
		get_message(msg, msg_buf);
		if (msg_missing == 0) {
			p = msg_buf;
			if (*p == '!') {
				p++;
				y++;
			}
			if (*p == '@') {
				p++;
				y = 13;
			}
			if (y == 13) {
				cvw_wait_enter(win2);
				text_frame(win);
				y = 1;
			}
			y++;
			x = 20 - (text_len(p) + 1) / 2;
			if (*p == '$') {
				p++;
				x = 1;
			} else if (*p == '^') {
				p++;
				x = last;
			}
			set_cursor(win, x, y);
			win_puts(win, p, event_color);
			last = x;
			msg++;
		}
	} while (msg_missing == 0);
	cvw_wait_enter(win2);
	close_window(win, 0);
}

void cvw_use_item(struct window *win, struct window *win2, int n, int k)
{
	struct itemrec rec;
	int spell, power, j;

	db_io(1, &rec, party[n].items[k].id, 0);
	if (rec.use > 0) {
		switch (rec.use) {
		case 1:		/* the decoder ring, on a book */
			j = cvw_pick_item(win, win2, 0x198, n, 0);
			if (party[n].items[j].id == 0x18b)
				cvw_show_text(win2, 0x2c56);
			else if (party[n].items[j].id == 0x193)
				cvw_show_text(win2, 0x2fa8);
			break;
		case 2:		/* read */
			cvw_show_text(win2, (int)rec.price);
			break;
		case 3:		/* learn a spell from a book */
			if (get_bit(rec.classes, party[n].klass) == 1) {
				spell = rec.spell % 256;
				if (spells[spell].lvl * 2 > party[n].level)
					cvw_show_text(win2, 0x2d5);
				else {
					set_bit(party[n].spells, spell, 1);
					cvw_show_text(win2, 0x2d0);
					cvw_remove_item(n, k);
				}
			} else
				cvw_show_text(win2, 0x2da);
			break;
		case 4:		/* change the level it belongs to */
			if (game_state_arg == rec.dmg.base) {
				set_bit(event_bits[rec.dmg.base], rec.dmg.n, 0);
				set_bit(scen_hdr.bits[rec.dmg.base], rec.dmg.n, 0);
				set_bit(event_bits[rec.dmg.base], rec.dmg.sides, 1);
				set_bit(scen_hdr.bits[rec.dmg.base], rec.dmg.sides, 1);
				cvw_use_charge(n, k);
			}
			break;
		case 5:
			if (game_state_arg == 8)
				effects[DIRECTION].power = 1;
			break;
		case 6:		/* unlocks a personal log */
			j = cvw_pick_item(win, win2, 0x198, n, 0);
			if (party[n].items[j].id == 0x184)
				cvw_show_text(win2, 0x4858);
			break;
		}
	} else if (rec.spell != 0) {
		power = rec.spell / 256;
		spell = rec.spell % 256;
		if (spells[spell].target == 1)
			if ((spell_target = cvw_choose_member(win, win2, 0x1f8, -1)) == -1)
				return;
		cvw_cast_effect(n, spell, power, spell_target, win, win2);
		cvw_use_charge(n, k);
	}
}

void view_skills(struct window *win2, int n)
{
	int i;
	struct window *win;
	int flags[10], group, cnt, idx[10], start, acad;

	group = 0;
	acad = 0;
	for (i = 0x11; i < 0x16; i++)
		if (party[n].skill[i] > 0)
			acad = 1;
	win = open_window(0x14, 4, 0x14, 0x10, 0x19, -1, 0, 0);
	do {
		cnt = cvw_list_skills(win, win2, n, group, idx);
		for (i = 0; i <= 4; i++)
			flags[i] = 1;
		flags[group] = 0;
		flags[5] = -1;
		if (acad == 0)
			flags[2] = 0;
		if (group + 1 == 2 && acad == 0)
			start = menu_pos(flags, group + 2);
		else
			start = menu_pos(flags, group + 1);
		win_fill(win2, 0x20, 3, 0);
		win_draw(win2);
		group = cvw_menu(win2, 0x258, flags, 2, 1, 10, 2, 5, start);
	} while (group != 4);
	win_fill(win2, 0x20, 3, 0);
	close_window(win, 1);
}

void cvw_reset_screen(struct window *win, struct window *win2, int n)
{
	win_fill(win, 0, 1, 0);
	win_fill(win2, 0x20, 3, 0);
	win_hide(win);
	cvw_sheet_frame(win);
	draw_sheet(win, n);
	show_items(win, n);
	win_show(win);
	redraw_all();
}

/* Ask for a number of up to `max` digits. */
int ask_long(struct window *win, int msg, int max)
{
	int x, y;
	char buf[15];
	int v;

	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	set_cursor(win, 2, 1);
	print_message(msg, win, 0x12);
	x = win->cx;
	y = win->cy;
	memset(buf, ' ', max + 1);
	buf[max + 1] = 0;
	win_puts(win, buf, 1);
	win_show(win);
	redraw_all();
	set_cursor(win, x, y);
	read_line(win, buf, max, 5, 1);
	v = 0;
	if (buf[0] != 0)
		v = atol(buf);
	return v;
}

void trade_items(struct window *win, struct window *win2, int n)
{
	int i, to, dst, amt, j;
	int gold;
	int ok, whole, mode;

	if ((to = cvw_choose_member(win, win2, 0x1f5, -1)) == -1 || to == n)
		return;
	if (party[n].gold > 0)
		do {
			gold = ask_long(win2, 0x194, 8);
			if (gold >= 0 && gold <= party[n].gold) {
				party[n].gold -= gold;
				party[to].gold += gold;
			} else {
				gold = -1;
				play_sound(0);
			}
		} while (gold == -1);
	cvw_reset_screen(win, win2, n);
	while (party[to].nitems + party[to].nbag < 22 && party[n].nitems > 0) {
		if ((cur_item = cvw_pick_item(win, win2, 0x193, n, 0)) == -1)
			return;
		if (party[n].items[cur_item].flags & 1 ||
		    party[n].items[cur_item].flags & 2) {
			whole = 0;
			ok = 0;
			play_sound(0);
		} else {
			whole = 1;
			ok = 1;
			amt = party[n].items[cur_item].charges;
			if (has_charges[party[n].items[cur_item].kind] == 1) {
				do {
					amt = ask_long(win2, 0x195, 3);
					if (party[n].items[cur_item].charges < amt) {
						amt = -1;
						play_sound(0);
					}
				} while (amt == -1);
				if (party[n].items[cur_item].charges > amt)
					whole = 0;
				if (amt == 0)
					ok = 0;
			}
		}
		if (ok) {
			mode = 1;	/* 0 add to a stack, 1 first list, 2 second */
			dst = party[to].nitems;
			for (i = party[to].nitems - 1; i >= 0; i--)
				if (party[to].items[i].id == party[n].items[cur_item].id &&
				    has_charges[party[to].items[i].kind] == 1 &&
				    party[to].items[i].charges + amt <= 250) {
					dst = i;
					mode = 0;
				}
			if (dst >= 10) {
				mode = 2;
				dst = party[to].nbag + 10;
				for (i = party[to].nbag - 1; i >= 0; i--) {
					j = i + 10;
					if (party[to].items[j].id == party[n].items[cur_item].id &&
					    has_charges[party[to].items[j].kind] == 1 &&
					    party[to].items[j].charges + amt <= 250) {
						dst = j;
						mode = 0;
					}
				}
			}
			if (mode > 0) {
				party[to].items[dst] = party[n].items[cur_item];
				party[to].items[dst].charges = amt;
				party[to].items[dst].flags &= ~1;
				if (mode == 1)
					party[to].nitems++;
				else
					party[to].nbag++;
			} else
				party[to].items[dst].charges += amt;
			if (whole)
				cvw_remove_item(n, cur_item);
			else
				party[n].items[cur_item].charges -= amt;
			cvw_reset_screen(win, win2, n);
		}
	}
}

void merge_result(struct window *win, int n, int id, int k, int other)
{
	struct itemrec rec;

	db_io(1, &rec, id, 0);
	strcpy(list_names[k], rec.name);
	party[n].items[k].id = id;
	party[n].items[k].flags &= ~2;
	party[n].items[k].glyph = rec.glyph;
	party[n].items[k].kind = rec.kind;
	party[n].items[k].weight = rec.weight;
	party[n].items[k].charges = roll(rec.charges);
	cvw_remove_item(n, other);
	win_hide(win);
	show_items(win, n);
	win_show(win);
	redraw_all();
	if (k > other)
		k--;
	set_cursor(win, 0x16, k + 9);
	win_puts(win, list_names[k], -5);
	pad_to(win, 0x25, 0);
	set_cursor(win, 0x26, k + 9);
	putc_font(win, (unsigned char)(party[n].items[k].glyph + 1), 4);
	play_sound(0);
	delay(text_delay);
}

int combine(struct window *win, int n, int a, int b)
{
	int i;

	for (i = 0; i < 9; i++)
		if ((party[n].items[a].id == recipes[i].a && party[n].items[b].id == recipes[i].b) ||
		    (party[n].items[a].id == recipes[i].b && party[n].items[b].id == recipes[i].a)) {
			merge_result(win, n, recipes[i].result, a, b);
			return 1;
		}
	return 0;
}

void merge_items(struct window *win, struct window *win2, int n)
{
	int t, k, sum;

	if (party[n].nitems < 2)
		return;
	if ((cur_item = cvw_pick_item(win, win2, 0x196, n, 0)) == -1)
		return;
	if ((k = cvw_pick_item(win, win2, 0x197, n, 0)) == -1)
		return;
	if (k == cur_item) {
		play_sound(0);
		return;
	}
	if (party[n].items[k].flags & 1) {
		t = cur_item;
		cur_item = k;
		k = t;
		if (party[n].items[k].flags & 1) {
			play_sound(0);
			return;
		}
	}
	if (party[n].items[cur_item].id == party[n].items[k].id &&
	    has_charges[party[n].items[cur_item].kind] == 1) {
		sum = party[n].items[cur_item].charges + party[n].items[k].charges;
		if (sum <= 250) {
			party[n].items[cur_item].charges = sum;
			cvw_remove_item(n, k);
		} else {
			party[n].items[cur_item].charges = 250;
			party[n].items[k].charges = sum - 250;
		}
	} else if (combine(win, n, cur_item, k) == 0)
		play_sound(0);
	cvw_reset_screen(win, win2, n);
}

void box_frame(struct window *win)
{
	int i;

	put_glyph1(win, 0, 0, 0x14);
	put_glyph1(win, 0x13, 0, 8);
	for (i = 1; i < 0x13; i++)
		put_glyph1(win, i, 0, 7);
	for (i = 1; i < 0xf; i++)
		put_glyph1(win, 0, i, 5);
	put_glyph1(win, 0, 9, 10);
	put_glyph1(win, 0, 0xb, 10);
	put_glyph1(win, 0, 0xd, 10);
	put_glyph1(win, 0, 0xf, 8);
}

int cvw_can_act(int n)
{
	int ok;

	ok = 1;
	if (party[n].status != 0)
		ok = 0;
	if (party[n].cond[2] > 0 || party[n].cond[3] > 0)
		ok = 0;
	return ok;
}

void shut_view(struct window *win2, struct window *win)
{
	close_window(win2, 0);
	close_window(win, 0);
	switch (next_state) {
	case 5:
		win_ornament(bottom_win, 0);
		break;
	case 4:
		win_pattern(bottom_win, 0);
		break;
	case 13:
		win_ornament(bottom_win, 0);
		win_hide(bottom_win);
		break;
	}
}

void fit_stats(int n, char *tab, int max)
{
	int i;

	for (i = 0; i < 7; i++)
		if (max == 1) {
			if (party[n].stats[i] > tab[i] - 'A')
				party[n].stats[i] = tab[i] - 'A';
		} else if (party[n].stats[i] < tab[i] - 'A')
			party[n].stats[i] = tab[i] - 'A';
}

void cvw_need_stats(int n, int k, char *tab)
{
	int i;

	class_ok[k] = 1;
	for (i = 0; i < 7; i++)
		if (party[n].stats[i] < tab[i] - 'A')
			class_ok[k] = 0;
}

void cvw_open_classes(int n)
{
	int k;

	for (k = 0; k <= 13; k++)
		switch (k) {
		case 0:
			cvw_need_stats(n, k, "MAAAAAAA");
			break;
		case 1:
			cvw_need_stats(n, k, "AMAAAAAA");
			break;
		case 2:
			cvw_need_stats(n, k, "AAMAAAIA");
			break;
		case 3:
			cvw_need_stats(n, k, "AAAAMIAA");
			break;
		case 4:
			cvw_need_stats(n, k, "KIILKIIA");
			break;
		case 5:
			cvw_need_stats(n, k, "ANAANAAA");
			break;
		case 6:		/* unlocks a personal log */
			cvw_need_stats(n, k, "AKAAMIMA");
			break;
		case 7:
			cvw_need_stats(n, k, "KOAOAAKA");
			break;
		case 8:
			if (party[n].sex == 1)
				cvw_need_stats(n, k, "KALLKLIA");
			else
				class_ok[k] = 0;
			break;
		case 9:
			cvw_need_stats(n, k, "APPAAAIA");
			break;
		case 10:
			cvw_need_stats(n, k, "MJMMJJOA");
			break;
		case 11:
			cvw_need_stats(n, k, "MLAJMOIA");
			break;
		case 12:
			cvw_need_stats(n, k, "NINAKNIA");
			break;
		case 13:
			cvw_need_stats(n, k, "MKKMMMAA");
			break;
		}
}

void cvw_class_stats(int n, int k)
{
	switch (k) {
	case 0:
		fit_stats(n, "MAAAAAAA", 0);
		break;
	case 1:
		fit_stats(n, "AMAAAAAA", 0);
		break;
	case 2:
		fit_stats(n, "AAMAAAIA", 0);
		break;
	case 3:
		fit_stats(n, "AAAAMIAA", 0);
		break;
	case 4:
		fit_stats(n, "KIILKIIA", 0);
		break;
	case 5:
		fit_stats(n, "ANAANAAA", 0);
		break;
	case 6:
		fit_stats(n, "AKAAMIMA", 0);
		break;
	case 7:
		fit_stats(n, "KOAOAAKA", 0);
		break;
	case 8:
		fit_stats(n, "KALLKLIA", 0);
		break;
	case 9:
		fit_stats(n, "APPAAAIA", 0);
		break;
	case 10:
		fit_stats(n, "MJMMJJOA", 0);
		break;
	case 11:
		fit_stats(n, "MLAJMOIA", 0);
		break;
	case 12:
		fit_stats(n, "NINAKNIA", 0);
		break;
	case 13:
		fit_stats(n, "MKKMMMAA", 0);
		break;
	}
}

void cvw_race_stats(int n, int k)
{
	switch (k) {
	case 0:
		fit_stats(n, "JIIJJIIA", 1);
		break;
	case 1:
		fit_stats(n, "HKKHJJIA", 1);
		break;
	case 2:
		fit_stats(n, "LGKMHHHA", 1);
		break;
	case 3:
		fit_stats(n, "KHNKIGGA", 1);
		break;
	case 4:
		fit_stats(n, "IHGJKHNA", 1);
		break;
	case 5:
		fit_stats(n, "FLGGKOMA", 1);
		break;
	case 6:
		fit_stats(n, "MFFOIKDA", 1);
		break;
	case 7:
		fit_stats(n, "KHGMKIGA", 1);
		break;
	case 8:
		fit_stats(n, "HKHHKMKA", 1);
		break;
	case 9:
		fit_stats(n, "IGMKIIKA", 1);
		break;
	case 10:
		fit_stats(n, "KKGKHHJA", 1);
		break;
	}
}

void change_class(struct window *win, struct window *win2, int n)
{
	int k, i, flags[20];
	struct window *w;

	cvw_open_classes(n);
	w = open_window(0x14, 4, 0x14, 0x10, 0x1e, -1, 0, 0);
	win_fill(w, 0x20, 3, 0);
	win_hide(w);
	box_frame(w);
	win_show(w);
	win_fill(win2, 0x20, 3, 0);
	redraw_all();
	flags[0] = 1;
	for (i = 0; i <= 13; i++)
		if (class_ok[i] == 1)
			flags[i + 1] = 1;
		else
			flags[i + 1] = 0;
	flags[15] = -1;
	flags[party[n].klass + 1] = 0;
	set_cursor(win2, 4, 1);
	print_message(0x294, win2, 0x12);
	set_cursor(win2, 6, 2);
	print_message(0x295, win2, 0x12);
	k = cvw_menu(w, 0x77, flags, 1, 1, 10, 11, 5, 0);
	close_window(w, 0);
	if (k > 0) {
		party[n].klass = k - 1;
		if (party[n].level < 250) {
#ifndef ORIGINAL_BUGS
			if (party[n].old_level < party[n].level)	/* the highest so far */
#endif
				party[n].old_level = party[n].level;
		} else
			party[n].old_level = 0;
		party[n].level = 1;
		party[n].title = 0;
		party[n].exp = 0;
		cvw_race_stats(n, party[n].race);
		cvw_class_stats(n, party[n].klass);
		cvw_reset_screen(win, win2, n);
		equip_menu(win, win2, n);
	}
}

void draw_portrait(struct window *win, int n, int x, int y)
{
	int i, j, pic;

	pic = face_slot[n] * 9 + 0x48;
	for (i = 0; i < 3; i++) {
		set_cursor(win, x, y + i);
		for (j = 0; j < 3; j++)
			putc_font(win, (unsigned char)(i * 3 + pic + j), 2);
	}
}

void cvw_pick_portrait(struct window *win, int n)
{
	int key, old;
	struct window *w;

	w = open_window(0x14, 4, 0x14, 0x10, 0x1e, -1, 0, 0);
	win_fill(w, 0x20, 3, 0);
	win_hide(w);
	box_frame(w);
	win_show(w);
	win_fill(win, 0x20, 3, 0);
	redraw_all();
	set_cursor(win, 9, 1);
	print_message(0x458, win, 0x12);
	set_cursor(win, 12, 2);
	print_message(0x459, win, 0x12);
	old = -1;
	set_rect(0, win->x + 9, win->y + 1, win->x + 9, win->y + 1);
	set_rect(1, win->x + 10, win->y + 1, win->x + 10, win->y + 1);
	set_rect(2, win->x + 0x12, win->y + 2, win->x + 0x12, win->y + 2);
	set_rect(3, 0xff, 0, 0, 0);
	do {
		if (party[n].portrait != old) {
			load_portrait(party[n].portrait, face_slot[n]);
			old = party[n].portrait;
		}
		draw_portrait(w, n, 8, 6);
		key = cvw_get_choice(menu_keys, click_rects);
		if (by_mouse == 1)
			switch (key) {
			case 0:
				key = 1;
				break;
			case 1:
				key = 3;
				break;
			case 2:
				key = 5;
				break;
			}
		switch (key) {
		case 1:
			party[n].portrait = (party[n].portrait + 41) % 42;
			break;
		case 3:
			party[n].portrait = (party[n].portrait + 1) % 42;
			break;
		}
	} while (key != 5);
	close_window(w, 0);
}

void cvw_rename_char(struct window *win, int n)
{
	char name[10];
	int x, y;

	win_fill(win, 0x20, 3, 0);
	redraw_all();
	set_cursor(win, 1, 1);
	print_message(0x468, win, 0x12);
	x = win->cx;
	y = win->cy;
	clear_lines(win, x, y, x + 7, y);
	set_cursor(win, x, y);
	read_line(win, name, 7, 5, 0);
	if (name[0] != 0)
		strcpy(party[n].name, name);
}

void edit_menu(struct window *win, struct window *win2, int n)
{
	int i, c, flags[10];

	do {
		win_fill(win2, 0x20, 3, 0);
		redraw_all();
		for (i = 0; i <= 4; i++)
			flags[i] = 1;
		flags[3] = 0;
		flags[5] = -1;
		c = cvw_menu(win2, 0x28a, flags, 2, 1, 0x12, 2, 5, menu_pos(flags, 4));
		switch (c) {
		case 0:
			cvw_rename_char(win2, n);
			break;
		case 1:
			cvw_pick_portrait(win2, n);
			break;
		case 2:
			change_class(win, win2, n);
			break;
		}
		cvw_reset_screen(win, win2, n);
	} while (c != 4);
}

void view_member(int n)
{
	struct window *win, *win2;
	int c, flags[15], cast;
	int i;

	game_state = next_state;
	get_message(0x12c, menu_keys);
	party_win = open_window(0x14, 4, 0x14, 0x10, 0x1a, -1, 0, 0);
	win_fill(party_win, 0x20, 3, 0);
	win_hide(party_win);
	box_frame(party_win);
	win = open_window(0, 0, 0x28, 0x14, 0x14, -1, 0, 0);
	win2 = open_window(0, 0x14, 0x28, 4, 0xf, -1, 0, 0);
	win_show(bottom_win);
	win_pattern(bottom_win, 0);
	items_drawn = 0;
	do {
		cvw_reset_screen(win, win2, n);
		cast = 1;
		for (i = 0; i <= 11; i++)
			flags[i] = 1;
		if (next_state == 4) {
			for (i = 0; i < 11; i++)
				flags[i] = 0;
			flags[0] = 1;
			flags[3] = 1;
			flags[8] = 1;
			flags[10] = 1;
			flags[1] = 1;
			flags[4] = 1;
			cast = 0;
		} else if (next_state == 13) {
			for (i = 0; i < 11; i++)
				flags[i] = 0;
			flags[0] = 1;
			flags[7] = 1;
			flags[3] = 1;
			flags[8] = 1;
			flags[1] = 1;
			flags[4] = 1;
			cast = 0;
		}
		if (nparty < 2) {
			flags[10] = 0;
			flags[2] = 0;
		}
		if (party[n].nitems == 0) {
			flags[3] = 0;
			flags[7] = 0;
			flags[6] = 0;
		}
		if (party[n].nitems < 2)
			flags[5] = 0;
		if (party[n].gold == 0 && party[n].nitems == 0)
			flags[2] = 0;
		if (cvw_can_act(n) == 0) {
			flags[1] = 0;
			flags[6] = 0;
		}
		flags[12] = -1;
		flush_keys();
		c = cvw_menu(win2, 0x12d, flags, 2, 1, 6, 2, 5, menu_pos(flags, 11));
		switch (c) {
		case 0:
			equip_menu(win, win2, n);
			break;
		case 1:
			cvw_cast_menu(win, win2, n, cast);
			break;
		case 2:
			trade_items(win, win2, n);
			break;
		case 3:
			if ((cur_item = cvw_pick_item(win, win2, 0x1c2, n, 0)) != -1)
				item_info(win2, n, cur_item, 0);
			break;
		case 7:
			if ((cur_item = cvw_pick_item(win, win2, 0x192, n, 0)) != -1) {
				if (party[n].items[cur_item].flags & 1 ||
				    party[n].items[cur_item].flags & 2 ||
				    party[n].items[cur_item].flags & 0x40)
					play_sound(0);
				else
					cvw_remove_item(n, cur_item);
			}
			break;
		case 6:		/* unlocks a personal log */
			if ((cur_item = cvw_pick_item(win, win2, 0x190, n, 0)) != -1)
				cvw_use_item(win, win2, n, cur_item);
			break;
		case 5:
			merge_items(win, win2, n);
			break;
		case 9:
			edit_menu(win, win2, n);
			break;
		case 4:
			bag_menu(win, win2, n);
			break;
		case 8:
			view_skills(win2, n);
			break;
		case 10:
			if ((cur_member = cvw_choose_member(win, win2, 0x1f4, n)) != -1) {
				n = cur_member;
				items_drawn = 0;
			} else
				cur_member = n;
			break;
		}
	} while (c != 11);
	close_window(party_win, 0);
	shut_view(win2, win);
}
