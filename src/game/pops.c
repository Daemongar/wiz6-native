#include "game.h"

/* WPOPS: a combat round's commands. The party picks its actions, then the
   monsters and allies choose theirs (game_state 12 -> 13). */
/* udata: 0x5010 */

/* The choice being flashed: position, window, which of its two texts is next. */
int pops_main(void)
{
	if (game_state == 12)
		command_round();
	return 0;
}

void draw_groups(struct window *win, int flush)
{
	int g, i;

	draw_title();
	win_hide(win);
	win_wipe(win, 1);
	for (g = 1; g <= ngroups; g++) {
		groups[g]->nable[0] = 0;
		for (i = 0; i < groups[g]->count; i++)
			if (groups[g]->m[i].status < 2 && groups[g]->m[i].cond[3] == 0
			    && groups[g]->m[i].cond[2] == 0)
				groups[g]->nable[0]++;
		set_cursor(win, 0, g - 1);
		win_putc(win, (unsigned char)(groups[g]->count + '0'), 6);
		win->cx++;
		win_puts(win, mon_recs[g]->name[groups[g]->vague][groups[g]->count == 1 ? 0 : 1], 14);
		set_cursor(win, 0x13, g - 1);
		win_putc(win, (unsigned char)(groups[g]->nable[0] + '0'), 9);
	}
	win_show(win);
	if (flush == 1) {
		win_draw(active_window);
		win_draw(win);
	}
}

void draw_allies(void)
{
	int i;

	win_hide(ally_win);
	win_fill(ally_win, 0x1c, 3, 0);
	set_cursor(ally_win, 4, 0);
	print_message(0xdbc, ally_win, 0x12);
	clear_lines(ally_win, 0, 1, 0x15, 1);
	groups[6]->nable[0] = 0;
	for (i = 0; i < groups[6]->count; i++)
		if (groups[6]->m[i].status < 2 && groups[6]->m[i].cond[3] == 0
		    && groups[6]->m[i].cond[2] == 0)
			groups[6]->nable[0]++;
	set_cursor(ally_win, 1, 1);
	win_putc(ally_win, (unsigned char)(groups[6]->count + '0'), 4);
	ally_win->cx++;
	win_puts(ally_win, mon_recs[6]->name[groups[6]->vague][groups[6]->count == 1 ? 0 : 1], 12);
	set_cursor(ally_win, 0x14, 1);
	win_putc(ally_win, (unsigned char)(groups[6]->nable[0] + '0'), 9);
	win_show(ally_win);
}

void pops_queue_monster(int row, int col)
{
	int g, s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	g = grid[row][col];
	if (g == 0 || row > back_row)
		return;
	s = groups[g]->slot;
	x0 = 0x48;
	lim = 0xf8;
	if (row == 0)
		step_anim(g, col, buf);
	else {
		buf[0] = picslots[s].back_frame;
		buf[1] = 0;
	}
	if (buf[0] == 0)
		return;
	h = col % 2;
	if (rnd(10) == 9) {
		mon_dx[row][col] = rnd(picslots[s].jitter_x);
		mon_dy[row][col] = rnd(picslots[s].jitter_y);
	}
	k = buf[0];
	f = frame_x(s, k, h % 2);
	key = picslots[s].cels[k].key;
	if (key == 0)
		key = draw_key[row][col] - g;
	xx = picslots[s].off[row][col][0] + mon_dx[row][col] + f;
	if (xx < 0)
		xx = 0;
	else if (xx >= lim)
		return;
	add_sprite(key, s, xx, picslots[s].off[row][col][1] + mon_dy[row][col]
	    + picslots[s].fy[k], x0, lim, h, buf);
}

void flash_pick(void)
{
	set_cursor(flip_win, flip_x, flip_y);
	if (flip_color[flip_now] >= 16)
		puts_font(flip_win, flip_text[flip_now], flip_color[flip_now] - 15);
	else
		win_puts(flip_win, flip_text[flip_now], flip_color[flip_now]);
	flip_now = (flip_now + 1) % 2;
}

void pops_anim_step(void)
{
	int r, c;

	switch (draw_step) {
	case -3:
		show_rect(view_win);
		anim_frame = (anim_frame + 1) % 2;
		break;
	case -2:
		draw_maze();
		for (r = 0; r < 12; r++)
			sprites[r]->key = 0xff;
		nsprites = 0;
		break;
	case -1:
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++)
				pops_queue_monster(r, c);
		break;
	default:
		draw_sprite(draw_step);
		break;
	}
	if (++draw_step == 12)
		draw_step = -3;
}

void pops_anim_cycle(void)
{
	draw_step = -2;
	do
		pops_anim_step();
	while (draw_step != -2);
}

int pops_get_choice(char *keys, struct rect *rects)
{
	int r, old;

	flush_keys();
	old = anim_frame;
	if (flip_now != -1)
		flash_pick();
	by_mouse = 0;
	for (;;) {
		while (key_ready(1) == 0) {
			r = mouse_rect(rects);
			if (mouse_click == 1) {
				by_mouse = 1;
				return r - 1;
			}
			pops_anim_step();
			if (draw_step == -2 && flip_now != -1 && anim_frame == old)
				flash_pick();
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

int pick_option(struct window *win, int msg, int *flags, int x, int y, int dx, int rows, int color, int sel)
{
	int c, n, idx[15];
	char text[15][20];
	int px, py;

	n = 0;
	c = 0;
	while (flags[c] != -1) {
		if (flags[c] == 1) {
			px = n / rows * dx + x;
			py = n % rows + y;
			set_cursor(win, px, py);
			get_message(msg + c, text[n]);
			if (mouse_on == 0 && sel == n)
				win_puts(win, text[n], 0 - color);
			else
				puts_font(win, text[n], 3);
			idx[n] = c;
			set_rect(n, win->x + px, win->y + py,
			    text_len(text[n]) + win->x + px - 1, win->y + py);
			n++;
		}
		c++;
	}
	set_rect(n, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0) {
			set_cursor(win, sel / rows * dx + x, sel % rows + y);
			win_puts(win, text[sel], 0 - color);
		}
		c = pops_get_choice(fight_keys, click_rects);
		if (by_mouse == 1) {
			sel = c;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel - rows >= 0) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					puts_font(win, text[sel], 3);
					sel -= rows;
				}
				break;
			case 2:
				if (sel % rows > 0) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					puts_font(win, text[sel], 3);
					sel--;
				}
				break;
			case 3:
				if (sel + rows < n) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					puts_font(win, text[sel], 3);
					sel += rows;
				}
				break;
			case 4:
				if (sel % rows < rows - 1 && sel + 1 < n) {
					set_cursor(win, sel / rows * dx + x, sel % rows + y);
					puts_font(win, text[sel], 3);
					sel++;
				}
				break;
			}
	} while (c != 5);
	return idx[sel];
}

int pops_pick_group(struct window *win, int msg, int range, int sel)
{
	char text[80], name[80], back[10];
	int i, n;

	if (ngroups == 1)
		return 1;
	win_fill(win, 0x20, 3, 0);
	redraw_all();
	get_message(0xe10, text);
	get_message(msg, name);
	str_subst(text, name, '$');
	i = 10 - (text_len(text) + 1) / 2;
	set_cursor(win, i, 1);
	puts_font(win, text, 3);
	get_message(0xe16, back);
	set_cursor(win, 7, 3);
	puts_font(win, back, 3);
	n = 5;
	switch (range) {
	case 0:
	case 1:
		n = 2;
		break;
	case 2:
		n = 3;
		break;
	case 3:
		n = 5;
		break;
	}
	n = n > ngroups ? ngroups : n;
	for (i = 0; i < n; i++)
		set_rect(i, foes_win->x, foes_win->y + i, foes_win->x + 0x13, foes_win->y + i);
	set_rect(n, win->x + 7, win->y + 3, text_len(back) + win->x + 6, win->y + 3);
	set_rect(n + 1, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(win, 7, 3);
				win_puts(win, back, -7);
			} else {
				set_cursor(foes_win, 0, sel);
				win_putc(foes_win, (unsigned char)(groups[sel + 1]->count + '0'), -7);
				win_putc(foes_win, 0x20, -7);
				win_puts(foes_win, mon_recs[sel + 1]->name[groups[sel + 1]->vague][groups[sel + 1]->count == 1 ? 0 : 1], -7);
				while (foes_win->cx < 0x13)
					win_putc(foes_win, 0x20, -7);
				win_putc(foes_win, (unsigned char)(groups[sel + 1]->nable[0] + '0'), -7);
			}
		}
		i = pops_get_choice(fight_keys, click_rects);
		if (by_mouse == 1) {
			sel = i < n ? i : -1;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel != -1) {
					draw_groups(foes_win, 1);
					sel = -1;
				}
				break;
			case 2:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					puts_font(win, back, 3);
					sel = 0;
				} else {
					draw_groups(foes_win, 1);
					if (sel - 1 >= 0)
						sel--;
					else
						sel = -1;
				}
				break;
			case 3:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					puts_font(win, back, 3);
					sel = 0;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(win, 7, 3);
					puts_font(win, back, 3);
					sel = 0;
				} else {
					draw_groups(foes_win, 1);
					if (sel + 1 < n)
						sel++;
					else
						sel = -1;
				}
				break;
			}
	} while (i != 5);
	if (sel == -1)
		return -1;
	return sel + 1;
}

int pops_choose_member(int msg)
{
	int c;
	struct window *win;
	int sel;
	char text[40];
	char lbl1[50];
	char lbl2[10];
	int px, py, x, y;
	int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	win_fill(win, 0x20, 3, 0);
	get_message(0xe17, lbl1);
	get_message(0xe18, lbl2);
	get_message(msg, text);
	prompt(text, 5);
	active_window->cx++;
	px = active_window->cx;
	py = active_window->cy;
	win_draw(active_window);
	win_draw(win);
	set_cursor(active_window, px, py);
	if (mouse_on == 1)
		puts_font(active_window, lbl1, 3);
	else
		win_puts(active_window, lbl2, -5);
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		puts_font(win, party[i].name, 3);
		set_rect(i, win->x + x, win->y + y,
		    text_len(party[i].name) + win->x + x - 1, win->y + y);
	}
	set_rect(nparty, active_window->x + px, active_window->y + py,
	    text_len(lbl2) + active_window->x + px - 1, active_window->y + py);
	set_rect(nparty + 1, 0xff, 0, 0, 0);
	sel = -1;
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, -5);
			} else {
				set_cursor(win, sel % 2 * 9 + 2, sel / 2 + 1);
				win_puts(win, party[sel].name, -5);
			}
		}
		c = pops_get_choice(fight_keys, click_rects);
		if (by_mouse == 1) {
			sel = c < nparty ? c : -1;
			c = 5;
		} else
			switch (c) {
			case 1:
				if (sel != -1 && sel % 2 > 0) {
					member_name(win, sel);
					sel--;
				}
				break;
			case 2:
				if (sel != -1) {
					member_name(win, sel);
					if (sel - 2 >= 0)
						sel = sel - 2;
					else
						sel = -1;
				}
				break;
			case 3:
				if (sel != -1 && sel % 2 < 1 && sel + 1 < nparty) {
					member_name(win, sel);
					sel++;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					puts_font(active_window, lbl1, 3);
					sel = 0;
				} else if (sel + 2 < nparty) {
					member_name(win, sel);
					sel += 2;
				}
				break;
			}
	} while (c != 5);
	close_window(win, 0);
	return sel;
}

int pick_target(int n, int g)
{
	int row, col, i, k, flag;

	flag = 1;
	for (i = 0; i < groups[g]->count; i++)
		if (groups[g]->m[i].pos != -1)
			flag = 0;
	if (flag == 1) {
		k = 0;
		for (;;)
			for (i = 0; i < groups[g]->count; i++) {
				if (targeted[g - 1][i] == 0 || k == n) {
					targeted[g - 1][i] = 1;
					return i;
				}
				k++;
			}
	}
	k = 0;
	flag = 0;
	while (flag < 10) {
		flag++;
		for (row = 0; row < 2; row++)
			for (col = 0; col < 5; col++)
				if (grid[row][reach_cols[n][col]] == g)
					for (i = 0; i < groups[g]->count; i++)
						if (row * 10 + reach_cols[n][col] == groups[g]->m[i].pos) {
							if (targeted[g - 1][i] == 0 || k == n) {
								targeted[g - 1][i] = 1;
								return i;
							}
							k++;
						}
	}
	return 0;
}

/* Note the monsters that the first n members have picked. */
void mark_targets(int n)
{
	struct member *m;
	int i;

	for (i = 0; i < n; i++) {
		m = &groups[0]->m[i];
#ifdef ORIGINAL_BUGS
		if (m->tgroup > 0 && m->tgroup < 5)
			targeted[m->tgroup][m->tmember] = 1;
#else
		if (m->tgroup >= 1 && m->tgroup <= 5)
			targeted[m->tgroup - 1][m->tmember] = 1;
#endif
	}
}

int pops_choose_spell(struct window *win, int n)
{
	struct window *win1, *win2;
	int c, cnt;
	int list[20];
	int spell, power, maxpow, pos, back, school, cost, g, who, redraw;
	int x, y;

	win1 = open_window(0, 0x12, 0x17, 7, 0x19, -1, 0, 0);
	win2 = open_window(0x16, 0x13, 0x12, 6, 0x1a, -5, 0, 0);
	draw_stats(win1, n);
	draw_frame(win2, 1);
	school = 0;
	for (c = 0; c < 6; c++) {
		x = c / 3 * 6 + 1;
		y = c % 3 * 2 + 1;
		set_rect(c, win1->x + x, win1->y + y, win1->x + x, win1->y + y);
	}
	set_rect(6, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	do {
		set_rect(7, 0xff, 0, 0, 0);
		redraw = 1;
		flip_win = win1;
		do {
			if (redraw == 1) {
				flip_now = 1;
				if (school == -1) {
					flip_x = 0xd;
					flip_y = 3;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(0xf74, win1, 9);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = -1;
					draw_frame(win2, 1);
				} else {
					flip_x = school / 3 * 6 + 1;
					flip_y = school % 3 * 2 + 1;
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, school_colors[school]);
					clear_lines(win1, 0x12, 5, 0x14, 5);
					cnt = known_spells(n, school, list);
					draw_spell_list(win2, n, school, 0, 0, cnt, list);
				}
				flip_text[1][0] = 'c';
				flip_text[1][1] = 0;
				flip_color[1] = 5;
				flip_text[0][0] = school + 0x23;
				flip_text[0][1] = 0;
				flip_color[0] = 0x11;
				redraw = 0;
			}
			c = pops_get_choice(fight_keys, click_rects);
			if (by_mouse == 1) {
				if (c == school)
					c = 5;
				else {
					draw_slot(win1, school);
					if (c < 6) {
						school = c;
						c = 0;
					} else {
						school = -1;
						c = 5;
						cnt = -1;
					}
				}
				redraw = 1;
			} else
				switch (c) {
				case 1:
					if (school == -1) {
						draw_slot(win1, school);
						school = 4;
						redraw = 1;
					} else if (school - 3 >= 0) {
						draw_slot(win1, school);
						school -= 3;
						redraw = 1;
					}
					break;
				case 2:
					if (school != -1 && school % 3 > 0) {
						draw_slot(win1, school);
						school--;
						redraw = 1;
					}
					break;
				case 3:
					if (school != -1) {
						draw_slot(win1, school);
						redraw = 1;
						if (school + 3 < 6)
							school = school + 3;
						else
							school = -1;
					}
					break;
				case 4:
					if (school != -1 && school % 3 + 1 < 3) {
						draw_slot(win1, school);
						school++;
						redraw = 1;
					}
					break;
				}
		} while (c != 5 || cnt == 0);
		if (school == -1) {
			flip_now = -1;
			close_window(win1, 0);
			close_window(win2, 0);
			return -1;
		}
		draw_slot(win1, school);
		pos = 0;
		back = 0;
		flip_win = win2;
		flip_x = 2;
		flip_y = 2;
		strcpy(flip_text[0], "               ");
		flip_color[0] = 0;
		set_rect(7, win2->x + 1, win2->y, win2->x + 1, win2->y);
		set_rect(8, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
		set_rect(9, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
		set_rect(10, 0xff, 0, 0, 0);
		do {
			flip_now = 1;
			get_message(list[pos] + 0xfa0, flip_text[1]);
			flip_color[1] = school_colors[school];
			draw_spell_list(win2, n, school, pos, 1, cnt, list);
			cost = spells[list[pos]].cost;
			set_cursor(win1, 0x12, 5);
			if (party[n].mana[school].cur < cost)
				win_puts(win1, "***", school_colors[school]);
			else
				print_int(win1, cost, 3, school_colors[school]);
			c = pops_get_choice(fight_keys, click_rects);
			if (by_mouse == 1)
				switch (c) {
				case 0:
				case 1:
				case 2:
				case 3:
				case 4:
				case 5:
					school = c;
					c = 1;
					break;
				case 6:
					flip_now = -1;
					close_window(win1, 0);
					close_window(win2, 0);
					return -1;
				case 7:
					c = 2;
					break;
				case 8:
					c = 4;
					break;
				case 9:
					c = 5;
					break;
				}
			switch (c) {
			case 1:
				back = 1;
				break;
			case 2:
				if (pos > 0)
					pos--;
				break;
			case 4:
				if (pos + 1 < cnt)
					pos++;
				break;
			}
		} while (c != 5 && back != 1);
	} while (back == 1);
	spell = list[pos];
	draw_frame(win2, 0);
	win_hide(win2);
	set_cursor(win2, 2, 2);
	print_message(spell + 0xfa0, win2, 0x12);
	win_show(win2);
	win_draw(win2);
	flip_win = win1;
	power = 1;
	maxpow = party[n].level - spells[spell].lvl + 1;
	maxpow = maxpow < 1 ? 1 : maxpow > 6 ? 6 : maxpow;
	for (c = 0; c < maxpow; c++)
		set_rect(c, win1->x + c + 0xf, win1->y + 3, win1->x + c + 0xf, win1->y + 3);
	set_rect(maxpow, win1->x + 0xd, win1->y + 3, win1->x + 0xd, win1->y + 3);
	set_rect(maxpow + 1, 0xff, 0, 0, 0);
	redraw = 1;
	do {
		cost = spells[spell].cost * power;
		if (redraw == 1) {
			redraw = 0;
			flip_now = 1;
			if (power == 0) {
				flip_x = 0xd;
				flip_y = 3;
				flip_text[1][0] = 'c';
				flip_text[1][1] = 0;
				flip_color[1] = 5;
				flip_text[0][0] = 0x22;
				flip_text[0][1] = 0;
				flip_color[0] = 0x11;
				clear_lines(win1, 0xd, 1, 0x14, 1);
				set_cursor(win1, 0xd, 1);
				print_message(0xf74, win1, 9);
				clear_lines(win1, 0x12, 5, 0x14, 5);
			} else {
				flip_x = power + 0xe;
				flip_y = 3;
				flip_text[1][0] = power + 0x17;
				flip_text[1][1] = 0;
				flip_color[1] = 7;
				flip_text[0][0] = 0x20;
				flip_text[0][1] = 0;
				flip_color[0] = 0;
				set_cursor(win1, 0x12, 5);
				if (party[n].mana[school].cur < cost)
					win_puts(win1, "***", school_colors[school]);
				else
					print_int(win1, cost, 3, school_colors[school]);
			}
		}
		c = pops_get_choice(fight_keys, click_rects);
		if (by_mouse == 1) {
			if (c + 1 == power)
				c = 5;
			else {
				set_cursor(win1, power + 0xe, 3);
				win_putc(win1, (unsigned char)(power + 0x17), 5);
				power = c < maxpow ? c + 1 : 0;
				c = power == 0 ? 5 : 0;
			}
			redraw = 1;
		} else
			switch (c) {
			case 1:
				if (power > 0) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power--;
					redraw = 1;
				}
				break;
			case 3:
				if (power == 0) {
					draw_slot(win1, -1);
					clear_lines(win1, 0xd, 1, 0x14, 1);
					set_cursor(win1, 0xd, 1);
					print_message(school + 0xf6e, win1, school_colors[school]);
					power = 1;
					redraw = 1;
				} else if (power < maxpow) {
					set_cursor(win1, power + 0xe, 3);
					win_putc(win1, (unsigned char)(power + 0x17), 5);
					power++;
					redraw = 1;
				}
				break;
			}
	} while (c != 5 || party[n].mana[school].cur < cost);
	flip_now = -1;
	close_window(win1, 0);
	close_window(win2, 0);
	if (power == 0)
		return -1;
	if (spells[spell].target == 1) {
		win_fill(win, 0x20, 3, 0);
		redraw_all();
		groups[0]->m[n].tgroup = 0;
		if ((who = pops_choose_member(0xe19)) == -1)
			return -1;
		groups[0]->m[n].tmember = who;
	} else if (spells[spell].target == 2) {
		if ((g = pops_pick_group(win, 0xe13, 3, 0)) == -1)
			return -1;
		groups[0]->m[n].tgroup = g;
	}
	return (power << 8) + spell;
}

void put_option(struct window *win, int k, char *str, int color)
{
	set_cursor(win, k / 5 * 20 + 2, k % 5);
	win_puts(win, str, color);
}

void pops_draw_item_list(struct window *win, int n, int pos, int active, char (*names)[16], int *qty)
{
	int i;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < party[n].nitems) {
			set_cursor(win, 2, i + 2);
			if (active == 1 && i == 0) {
				win_puts(win, names[pos + i], 3);
				if (qty[pos + i] > 0) {
					while (win->cx < 0xf)
						win_putc(win, 0x20, 3);
					print_int(win, qty[pos + i], 3, 1);
				} else
					while (win->cx < 0x12)
						win_putc(win, 0x20, 3);
			} else {
				puts_font(win, names[pos + i], 3);
				if (qty[pos + i] > 0) {
					set_cursor(win, 0xf, i + 2);
					print_int(win, qty[pos + i], 3, 0x12);
				}
			}
			set_cursor(win, 0x12, i + 2);
			putc_font(win, (unsigned char)(party[n].items[pos + i].glyph + 1), 4);
		}
	}
	win_show(win);
	win_draw(win);
}

int choose_item(struct window *win, int n)
{
	struct window *win1, *win2;
	int c, k, mode;
	struct itemrec rec;
	char names[10][16];
	int qty[10];
	char text[10];
	int spell, power, g, who;

	win1 = open_window(0, 0x13, 0x13, 5, 0xc, -4, 0, 0);
	win_fill(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	win_fill(win2, 0x20, 3, 0);
	win_hide(win1);
	set_cursor(win1, 2, 1);
	print_message(0xdb0, win1, 0x12);
	win_show(win1);
	draw_frame(win2, 0);
	redraw_all();
	for (k = 0; k < party[n].nitems; k++) {
		db_io(1, &rec, party[n].items[k].id, 0);
		strcpy(names[k], rec.name);
		if (has_charges[party[n].items[k].kind] == 1)
			qty[k] = party[n].items[k].charges;
		else
			qty[k] = 0;
	}
	get_message(0xdb1, text);
	k = 0;
	mode = 0;
	set_rect(0, win2->x + 2, win2->y + 2, win2->x + 0x13, win2->y + 2);
	set_rect(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	set_rect(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	set_rect(3, win1->x + 7, win1->y + 3, text_len(text) + win1->x + 6, win1->y + 3);
	set_rect(4, 0xff, 0, 0, 0);
	do {
		if (mode == 1) {
			set_cursor(win1, 7, 3);
			win_puts(win1, text, -3);
			pops_draw_item_list(win2, n, k, 0, names, qty);
		} else {
			set_cursor(win1, 7, 3);
			puts_font(win1, text, 3);
			pops_draw_item_list(win2, n, k, 1, names, qty);
		}
		c = pops_get_choice(fight_keys, click_rects);
		if (by_mouse == 1)
			switch (c) {
			case 0:
				c = 5;
				break;
			case 1:
				c = 2;
				break;
			case 2:
				c = 4;
				break;
			case 3:
				mode = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (mode != 1)
				mode = 1;
			break;
		case 2:
			if (mode == 1)
				mode = 0;
			else if (k > 0)
				k--;
			break;
		case 3:
			if (mode == 1)
				mode = 0;
			break;
		case 4:
			if (mode == 1)
				mode = 0;
			else if (k + 1 < party[n].nitems)
				k++;
			break;
		}
	} while (c != 5);
	close_window(win1, 0);
	close_window(win2, 0);
	if (mode == 1)
		return -1;
	db_io(1, &rec, party[n].items[k].id, 0);
	if (rec.spell != 0) {
		power = rec.spell / 256;
		spell = rec.spell % 256;
		if (spells[spell].target == 1) {
			win_fill(win, 0x20, 3, 0);
			redraw_all();
			groups[0]->m[n].tgroup = 0;
			if ((who = pops_choose_member(0xe1a)) == -1)
				return -1;
			groups[0]->m[n].tmember = who;
		} else if (spells[spell].target == 2) {
			if ((g = pops_pick_group(win, 0xe14, 3, 0)) == -1)
				return -1;
			groups[0]->m[n].tgroup = g;
		}
	}
	return k;
}

int rnd_bit(unsigned char *bits)
{
	int i, n, tries;

	i = -1;
	tries = 0;
	n = rnd(8) + 1;
	do {
		i = (i + 1) % 8;
		if (get_bit(bits, i) == 1)
			n--;
		else
			tries++;
	} while (n > 0 && tries < 100);
	return i;
}

void party_actions(struct window *win)
{
	int i, k, n, act, tries, opts[15], opt2[15], cnt;
	char text[80], name[8];
	int arg, tgt, redo, back, j;
	int init, step, natt;
	struct member *m;
	int w1, w2, nopt, range, nstack, stack[6], at;

	for (n = 0; n < nparty; n++) {
		m = &groups[0]->m[n];
		if ((init = rnd(10) + party[n].init + groups[0]->m[n].speed_mod) < 1)
			init = 1;
		step = init / party[n].attacks;
		if (m->blink > 0) {
			at = rnd(init / 2);
			m->blink_at = at + rnd(20) + init / 2;
		}
		m->nact = 0;
		m->hand[0] = 0;
		m->hand[1] = 1;
		if ((natt = party[n].attacks + groups[0]->m[n].speed_mod / 10) < 1)
			natt = 1;
		if (natt > 4)
			natt = 4;
		for (j = 0; j < 4; j++)
			if (j >= natt || party[n].status >= 2 || party[n].cond[3] > 0
			    || party[n].cond[2] > 0)
				m->init[j] = 0;
			else {
				m->init[j] = init;
				init -= step;
			}
	}
	memset(targeted, 0, sizeof targeted);
	nstack = 0;
	n = 0;
	while (n < nparty) {
		if (party[n].status < 2 && party[n].cond[3] == 0 && party[n].cond[2] == 0) {
			stack[nstack] = n;
			nstack++;
			m = &groups[0]->m[n];
			for (i = 0; i < 11; i++)
				opts[i] = 1;
			if (party[n].race != 7)
				opts[8] = 0;
			if (groups[0]->m[n].away != 0 || party[n].klass != 3 && party[n].klass != 13
			    && party[n].klass != 4 && party[n].klass != 6 && party[n].klass != 12
			    && party[n].skill[16] == 0)
				opts[6] = 0;
			if (party[n].nitems == 0)
				opts[4] = 0;
			if (nstack < 2) {
				opts[9] = 0;
				opts[10] = 0;
			}
			/* a missile weapon needs its own kind of ammunition */
			if ((w1 = party[n].equip[0]) != 0xff && party[n].items[w1].kind == 3) {
				if ((w2 = party[n].equip[1]) != 0xff) {
					if (party[n].items[w2].kind != 4)
						opts[0] = 0;
					else if (party[n].items[w1].glyph == 11 && party[n].items[w2].glyph != 0x16
					    || party[n].items[w1].glyph == 13 && party[n].items[w2].glyph != 0x17
					    || party[n].items[w1].glyph == 12 && party[n].items[w2].glyph != 0x53)
						opts[0] = 0;
				} else
					opts[0] = 0;
			}
			if (n >= 3 && party[n].slots[0].range == 0 && groups[0]->m[n].away != 1)
				opts[0] = 0;
			opts[11] = -1;
			str_lower(party[n].name, name);
			do {
				draw_groups(foes_win, 0);
				win_fill(win, 0x20, 3, 0);
				get_message(0xdac, text);
				str_subst(text, name, '$');
				prompt(text, 0);
				redraw_all();
				cnt = 0;
				k = 0;
				while (opts[k] != -1) {
					if (opts[k] == 1)
						cnt++;
					k++;
				}
				act = pick_option(win, 0xbb8, opts, 1, 1, 6, cnt > 9 ? 4 : 3, 5, 0);
				arg = -1;
				groups[0]->m[n].tgroup = -1;
				groups[0]->m[n].tmember = 0;
				redo = 0;
				back = 0;
				switch (act) {
				case 0:
				win_fill(win, 0x20, 3, 0);
				get_message(0xdad, text);
				str_subst(text, name, '$');
				prompt(text, 0);
					if ((w1 = party[n].equip[0]) != 0xff && party[n].items[w1].kind == 3) {
						nopt = 1;
						arg = 8;
					}
					if (arg == -1) {
						nopt = 0;
						for (i = 0; i < 8; i++) {
							opt2[i] = get_bit(&party[n].slots[0].ways, i);
							if (i != 4 && n >= 3 && w1 != 0xff
							    && party[n].items[w1].kind == 2)
								opt2[i] = 0;
							if (opt2[i] == 1) {
								nopt++;
								arg = i;
							}
						}
						opt2[8] = -1;
					}
					if (nopt > 1) {
						redraw_all();
						arg = pick_option(win, 0xbea, opt2, 3, 1, 8, 3, 5, 0);
					}
					if (arg != -1) {
						if ((range = party[n].slots[0].range) == 2 && arg != 4)
							range = 0;
						if (range == 0 && n >= 3 && groups[0]->m[n].away != 1) {
							play_sound(0);
							tgt = -1;
						} else
							tgt = pops_pick_group(win, 0xe12, range, 0);
					}
					if (arg == -1 || tgt == -1)
						redo = 1;
					else
						groups[0]->m[n].tgroup = tgt;
					break;
				case 1:
				win_fill(win, 0x20, 3, 0);
				get_message(0xdae, text);
				str_subst(text, name, '$');
				prompt(text, 0);
					redraw_all();
					for (i = 0; i < 4; i++)
						opts[i] = 1;
					if (party[n].equip[1] == 0xff || party[n].items[party[n].equip[1]].kind != 11)
						opts[0] = 0;
					opts[4] = -1;
					if ((arg = pick_option(win, 0xc1c, opts, 3, 1, 9, 2, 5, 0)) == -1)
						redo = 1;
					break;
				case 2:
					break;
				case 3:
					arg = pops_choose_spell(win, n);
					flip_now = -1;
					if (arg == -1)
						redo = 1;
					break;
				case 4:
					if ((arg = choose_item(win, n)) == -1)
						redo = 1;
					break;
				case 5:
					if ((arg = pops_choose_member(0xe1b)) == -1)
						redo = 1;
					break;
				case 6:
					break;
				case 8:
					tgt = pops_pick_group(win, 0xe15, 1, 0);
					arg = 8;
					if (tgt == -1)
						redo = 1;
					else
						groups[0]->m[n].tgroup = tgt;
					break;
				case 7:
					break;
				case 9:
					memset(targeted, 0, sizeof targeted);
					n = stack[nstack - 2] - 1;
					mark_targets(n + 1);
					nstack -= 2;
					back = 1;
					break;
				case 10:
					memset(targeted, 0, sizeof targeted);
					n = -1;
					back = 1;
					nstack = 0;
					break;
				}
			} while (redo == 1);
			if (back == 0) {
				groups[0]->m[n].arg[0] = arg;
				groups[0]->m[n].arg[1] = -1;
				groups[0]->m[n].action = act;
				if ((tgt = groups[0]->m[n].tgroup) >= 1 && tgt <= 5)
					groups[0]->m[n].tmember = pick_target(n, (unsigned char)tgt);
				w1 = party[n].equip[1];
				if (act == 0) {
					if (w1 == 0xff && party[n].equip[0] == 0xff) {
						if ((i = rnd_bit(&party[n].slots[0].ways)) != -1)
							groups[0]->m[n].arg[1] = i;
					} else if (w1 != 0xff) {
						if (party[n].items[w1].kind == 2 || party[n].items[w1].kind == 12
						    || party[n].items[w1].kind == 16)
							groups[0]->m[n].arg[1] = 4;
						else if (party[n].items[w1].kind < 2
						    && (party[n].slots[1].range == 1 || n < 3 && tgt < 3)) {
							tries = 0;
							do {
								i = rnd_bit(&party[n].slots[1].ways);
								tries++;
							} while (i == 4 && tries < 10);
							if (i == 4)
								i = -1;
							if (i != -1)
								groups[0]->m[n].arg[1] = i;
						}
					}
				}
			}
		}
		n++;
		if (n == nparty) {
			draw_groups(foes_win, 0);
			win_fill(win, 0x20, 3, 0);
			get_message(0xdb2, text);
			prompt(text, 0);
			redraw_all();
			for (i = 0; i < 3; i++)
				opts[i] = 1;
			if (nstack == 0) {
				opts[2] = 0;
				opts[1] = 0;
			}
			opts[3] = -1;
			if ((i = pick_option(win, 0xdb3, opts, 3, 1, 14, 4, 5, 0)) == 2) {
				memset(targeted, 0, sizeof targeted);
				n = 0;
				nstack = 0;
			} else if (i == 1) {
				memset(targeted, 0, sizeof targeted);
				n = stack[nstack - 1];
				mark_targets(n);
				nstack--;
			}
		}
	}
	for (n = 0; n < nparty; n++) {
		if (groups[0]->m[n].cond[1] > 0 && rnd(100) > party[n].stats[6] + 80)
			groups[0]->m[n].action = 7;
		if (groups[0]->m[n].action == 1 || groups[0]->m[n].action == 5)
			groups[0]->m[n].init[0] = 1;
		if (groups[0]->m[n].action == 0) {
			if (groups[0]->m[n].arg[1] == -1) {
				groups[0]->m[n].init[1] = 0;
				groups[0]->m[n].init[3] = 0;
			}
		} else
			for (i = 1; i < 4; i++)
				groups[0]->m[n].init[i] = 0;
	}
}

int find_hurt(struct member *m, int g)
{
	int i, most;

	most = 0;
	for (i = 0; i < groups[g]->count; i++)
		if (groups[g]->m[i].maxhp - groups[g]->m[i].hp > most && rnd(2) == 0) {
			m->tgroup = g;
			m->tmember = i;
			most = groups[g]->m[i].maxhp - groups[g]->m[i].hp;
		}
	return most;
}

int pick_attack(int g)
{
	int i;

	i = 0;
	while (mon_recs[g]->att_kind[i] == 0 || rnd(2) == 1)
		i = (i + 1) % 3;
	return i;
}

void group_actions(int g, int target)
{
	int i, j;
	struct member *m;
	int init, step, k, cnt, t, a, n, act, spell, at;

	for (i = 0; i < groups[g]->count; i++) {
		m = &groups[g]->m[i];
		if ((init = rnd(10) + groups[g]->m[i].speed_mod + mon_recs[g]->init) < 1)
			init = 1;
		step = init / mon_recs[g]->attacks;
		if (mon_recs[g]->flags & 2)
			m->blink = 1;
		if (m->blink > 0) {
			at = rnd(init / 2);
			m->blink_at = at + rnd(20) + init / 2;
		}
		m->nact = 0;
		m->hand[0] = pick_attack(g);
		n = 0;
		do {
			m->hand[1] = pick_attack(g);
			n++;
		} while (m->hand[1] == m->hand[0] && n < 3);
		for (k = 0; k < 4; k++)
			if (mon_recs[g]->attacks <= k || m->status >= 2 || m->cond[3] > 0 || m->cond[2] > 0)
				m->init[k] = 0;
			else {
				m->init[k] = init;
				init -= step;
			}
		act = -1;
		m->tgroup = target;
		do
			m->tmember = rnd(groups[target]->count);
		while (groups[m->tgroup]->m[m->tmember].status >= 3);
		if (rnd(100) < mon_recs[g]->cast_pct) {
			act = 3;
			m->action = 3;
			t = rnd(100);
			n = 5;
			cnt = 0;
			spell = -1;
			do {
				if (t < n)
					spell = mon_recs[g]->spells[cnt];
				cnt++;
				if (n < 15)
					n += 5;
				else if (n < 55)
					n += 10;
				else
					n += 15;
			} while (spell == -1);
			if (spells[spell].target == 1) {
				if (g == 6) {
					if (find_hurt(m, 0) == 0 && find_hurt(m, 6) == 0)
						act = -1;
				} else if (find_hurt(m, g) == 0 && find_hurt(m, rnd(ngroups) + 1) == 0)
					act = -1;
			}
			t = m->level - spells[spell].lvl + 1;
			t = t < 1 ? 1 : t > 6 ? 6 : t;
			while (rnd(m->level) + 1 < t)
				t--;
			m->arg[0] = (t << 8) + spell;
		}
		if (act == -1 && rnd(100) < mon_recs[g]->breath_pct) {
			act = 8;
			m->action = 8;
			m->arg[0] = mon_recs[g]->breath;
		}
		if (act == -1) {
			t = 0;
			if (m->status < 2 && m->cond[3] == 0 && m->cond[2] == 0) {
				a = m->hand[0];
				if (g == 6)
					t = 9;
				else if (g < 3 || mon_recs[g]->att[a].range > 1) {
					t = 3;
					if ((g < 3 ? 0 : 2) < mon_recs[g]->att[a].range)
						t = 6;
				}
			}
			if (groups[target]->count < t)
				t = groups[target]->count;
			cnt = 0;
			for (n = 0; n < t; n++)
				if (groups[target]->m[n].status < 3)
					cnt++;
			if (cnt > 0) {
				m->action = 0;
				m->tgroup = target;
				m->tmember = rnd(cnt);
				a = m->hand[0];
				if (mon_recs[g]->att_kind[a] == 2)
					m->arg[0] = 4;
				else if (mon_recs[g]->att_kind[a] == 3)
					m->arg[0] = 8;
				else
					m->arg[0] = rnd_bit(&mon_recs[g]->att[a].ways);
			} else
				m->init[0] = 0;
		}
		m->arg[1] = -1;
		if (m->action == 0) {
			a = m->hand[1];
			if (g < 3 || mon_recs[g]->att[a].range > 1) {
				if (mon_recs[g]->att_kind[a] == 2)
					m->arg[1] = 4;
				else if (mon_recs[g]->att_kind[a] == 3)
					m->arg[1] = 8;
				else
					m->arg[1] = rnd_bit(&mon_recs[g]->att[a].ways);
			} else {
				m->init[1] = 0;
				m->init[3] = 0;
			}
		} else
			for (j = 1; j < 4; j++)
				m->init[j] = 0;
	}
}

void monster_actions(void)
{
	int g;

	groups[0]->count = nparty;
	for (g = 1; g <= ngroups; g++)
		if (groups[6]->count <= 0 || rnd(4) != 1 || mon_recs[g]->type == 0x16)
			group_actions(g, 0);
		else
			group_actions(g, 6);
	if (groups[6]->count > 0) {
		g = 1;
		while (g < ngroups && rnd(3) == 0)
			g++;
		group_actions(6, g);
	}
}

void command_round(void)
{
	flip_now = -1;
	win_show(active_window);
	win_show(bottom_win);
	draw_groups(foes_win, 0);
	win_show(order_win);
	win_show(foes_win);
	win_ornament(active_window, 0);
	win_ornament(bottom_win, 0);
	if (groups[6]->count > 0) {
		close_window(view_win, 0);
		view_win = open_window(9, 4, 0x16, 12, 2, -1, 2, 0);
		ally_win = open_window(9, 0x10, 0x16, 2, 0x10, -1, 0, 0);
		draw_allies();
	}
	party_actions(order_win);
	if (ally_win != 0) {
		close_window(ally_win, 0);
		ally_win = 0;
		close_window(view_win, 0);
		view_win = open_window(9, 4, 0x16, 14, 2, -1, 2, 0);
		draw_step = -2;
		do
			pops_anim_step();
		while (draw_step != -3);
	}
	win_hide(order_win);
	win_hide(foes_win);
	win_pattern(active_window, 0);
	win_pattern(bottom_win, 0);
	win_wipe(msg_win, 0);
	monster_actions();
	win_hide(active_window);
	win_hide(bottom_win);
	game_state = 13;
}
