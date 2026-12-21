#include "game.h"

/* Walking the maze */
int maze_main(void)
{
	if (game_state == 0x17)
		flee(rnd(10) + 4);
	if (game_state == 6)
		enter_map(game_state_arg);
	if (game_state == 5)
		maze_loop();
	return 0;
}

void load_maze(void)
{
	if (maze == 0) {
		maze = calloc(1, sizeof(struct maze));
		reload[1] = 1;
	}
	if (events == 0) {
		events = calloc(1, sizeof(struct mevents));
		reload[0] = 1;
	}
	if (reload[1] == 1)
		memcpy(maze, map_store[game_state_arg], master.recsize[2]);
	if (reload[0] == 1)
		memcpy(events, event_store[game_state_arg], master.recsize[3]);
	reload[1] = 0;
	reload[0] = 0;
	cur_x = maze->ox[cur_region] + cur_lx;
	cur_y = maze->oy[cur_region] + cur_ly;
}

int pick_monster(int a)
{
	int i, r, k;

	i = rnd(100) % 4;
	r = rnd(100);
	k = r < 74 ? 0 : r < 92 ? 1 : 2;
	return maze->mons[a * 12 + i * 3 + k];
}

int maze_pick_group(int a)
{
	int k;

	k = rnd(100) < maze->group_pct[a] ? 0 : 1;
	return get_field(maze->groups, a * 2 + k, 4);
}

void fill_lair(int z, int x, int y, int v)
{
	int i, cell;
	int a, b;

	x = (x + 8) % 8;
	y = (y + 8) % 8;
	cell = z * 64 + y * 8 + x;
	if (get_bit(lairs, cell) == v)
		return;
	set_bit(lairs, cell, v);
	if (v == 0) {
		for (i = 0; i < 5; i++) {
			a = get_field(maze->lair_x, z * 5 + i, 3);
			b = get_field(maze->lair_y, z * 5 + i, 3);
			if (a == x && b == y) {
				set_field(maze->lair_x, z * 5 + i, 3, 0);
				set_field(maze->lair_y, z * 5 + i, 3, 0);
			}
		}
	}
	if (get_field(maze->north, cell, 2) == 0 && y < 7)
		fill_lair(z, x, y + 1, v);
	if (get_field(maze->east, cell, 2) == 0 && x < 7)
		fill_lair(z, x + 1, y, v);
	if (y > 0 && get_field(maze->north, z * 64 + y * 8 + x - 8, 2) == 0)
		fill_lair(z, x, y - 1, v);
	if (x > 0 && get_field(maze->east, z * 64 + y * 8 + x - 1, 2) == 0)
		fill_lair(z, x - 1, y, v);
}

void enter_map(int n)
{
	int i, j;
	int a, b;

	game_state_arg = n;
	if (game_state_arg < 0) {
		game_state = 7;
		return;
	}
	reload[1] = 1;
	reload[0] = 1;
	load_maze();
	memmove(event_bits[game_state_arg], scen_hdr.bits[game_state_arg], 10);
	next_state = 5;
	event_side = -1;
	memset(has_event, 0, 0x60);
	cur_event = events->first[cur_region];
	for (i = 0; i < 12; i++) {
		j = events->first[i];
		while (j < 0x90 && events->z[j] == i) {
			if (events->kind[j] > 0)
				set_bit(has_event, i * 64 + events->y[j] * 8 + events->x[j], 1);
			j++;
		}
	}
	memset(lairs, 0, 0x60);
	for (j = 0; j < 5; j++)
		for (i = 0; i < 12; i++) {
			a = get_field(maze->lair_x, i * 5 + j, 3);
			b = get_field(maze->lair_y, i * 5 + j, 3);
			if (a + b > 0)
				fill_lair(i, a, b, 1);
		}
	if (game_state_arg != 8)
		effects[DIRECTION].power = 0;
	game_state = 5;
}

void init_view(void)
{
	int i;

	get_message(0x7d0, maze_keys);
	get_message(0x7d1, list_keys);
	for (i = 0; i < nparty; i++)
		draw_member(i);
	need_view = 1;
	has_moved = 1;
	idle_count = 0;
	anim_frame = 0;
	door_frame = 0;
}

int maze_choose_member(int msg, int cancel)
{
	int c;
	struct window *win;
	int sel;
	char lbl1[10];
	char lbl2[10];
	char prompt[80];
	int px, py, x, y;
	int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	redraw_all();
	get_message(msg, prompt);
	set_cursor(active_window, 10 - (text_len(prompt) + (cancel == 1 ? 5 : 0) + 1) / 2, 0);
	puts_font(active_window, prompt, 3);
	if (cancel == 1) {
		active_window->cx++;
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (mouse_on == 1)
			puts_font(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, -5);
	}
	for (i = 0; i < nparty; i++) {
		x = i % 2 * 9 + 2;
		y = i / 2 + 1;
		set_cursor(win, x, y);
		puts_font(win, party[i].name, 3);
		set_rect(i, win->x + x, win->y + y,
		    text_len(party[i].name) + win->x + x - 1, win->y + y);
	}
	set_rect(nparty, 0xff, 0, 0, 0);
	if (cancel == 1) {
		set_rect(nparty, active_window->x + px, active_window->y + py,
		    text_len(lbl2) + active_window->x + px - 1, active_window->y + py);
		set_rect(nparty + 1, 0xff, 0, 0, 0);
	}
	sel = cancel == 1 ? -1 : 0;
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
		c = maze_get_choice(list_keys, click_rects);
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
					if (sel - 2 >= 0) {
						member_name(win, sel);
						sel -= 2;
					} else if (cancel == 1) {
						member_name(win, sel);
						sel = -1;
					}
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
	win_pattern(active_window, 0);
	close_window(win, 0);
	return sel;
}

void anim_pause(int n)
{
	flush_keys();
	n *= 5;
	while (n > 0) {
		if (any_click()) {
			skipped = 1;
			return;
		}
		if (key_ready(1) && read_key(1) == 13) {
			skipped = 1;
			return;
		}
		if (idle_count == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			idle_noise();
		idle_count = (idle_count + 1) % 10;
		n--;
	}
}

void maze_prompt_msg(int msg)
{
	char buf[80];

	get_message(msg, buf);
	prompt_text(buf);
}

void party_dies(int msg)
{
	int i;

	show_maze();
	maze_prompt_msg(msg);
	for (i = 0; i < nparty; i++) {
		if (party[i].status < 3)
			play_sound(party[i].sex + 8);
		party[i].status = 3;
		party[i].hp = 0;
		party[i].sp = 0;
		draw_member(i);
		anim_pause(2);
	}
	anim_pause(text_delay * 2);
	win_pattern(active_window, 1);
	game_state = 8;
}

int wall_at(int kind, int z, int x, int y, int a, int b)
{
	switch (kind) {
	case 0:
		return get_field(maze->north, z * 64 + y * 8 + x, 2);
	case 1:
		return get_field(maze->east, z * 64 + y * 8 + x, 2);
	case 2:
		return south_wall(a, b, x, y, z);
	case 3:
		return west_wall(a, b, x, y, z);
	}
	return 0;
}

int maze_get_choice(char *keys, struct rect *rects)
{
	int r;

	by_mouse = 0;
	for (;;) {
		while (key_ready(1) == 0) {
			r = mouse_rect(rects);
			if (mouse_click == 1) {
				by_mouse = 1;
				return r - 1;
			}
			if (idle_count == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
			} else
				idle_noise();
			idle_count = (idle_count + 1) % 10;
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

void age_effects(int n)
{
	int i;

	for (i = 0; i < 6; i++) {
		effects[i].time -= n;
		if (effects[i].time <= 0) {
			effects[i].time = 0;
			if (i != 0)
				effects[i].power = 0;
		}
	}
}

void move_party(int dir, int n)
{
	has_moved = 1;
	memset(side_rule, 0, sizeof side_rule);
	secret_found = 0;
	switch (dir) {
	case 0:
		cur_y += n;
		break;
	case 1:
		cur_x += n;
		break;
	case 2:
		cur_y -= n;
		break;
	case 3:
		cur_x -= n;
		break;
	}
}

void save_pos(void)
{
	old_x = cur_x;
	old_y = cur_y;
	old_lx = cur_lx;
	old_ly = cur_ly;
	old_region = cur_region;
	last_map = game_state_arg;
	old_facing = cur_facing;
}

void bump(int msg, int snd, int t)
{
	maze_prompt_msg(msg);
	flush_keys();
	play_sound(snd);
	anim_pause(t);
	win_pattern(active_window, 1);
}

void restore_pos(void)
{
	cur_x = old_x;
	cur_y = old_y;
	cur_lx = old_lx;
	cur_ly = old_ly;
	cur_region = old_region;
	cur_facing = old_facing;
	locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y);
	bump_msg = 0x805;
	has_moved = 0;
}

int step(int dir)
{
	int a, b, c;
	int cell;

	save_pos();
	cell = cur_region * 64 + cur_ly * 8 + cur_lx;
	need_view = 1;
	c = get_field(maze->feature, cell, 4);
	if ((c == 1 || c == 2) && get_field(maze->facing, cell, 2) == dir)
		need_view = 0;
	move_party(dir, 1);
	if (locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y)) {
		if (game_state_arg == 10 || game_state_arg == 12) {
			restore_pos();
			return 0;
		}
		party_dies(0x7e6);
		return 1;
	}
	cell = cur_region * 64 + cur_ly * 8 + cur_lx;
	a = get_bit(maze->pit, cell);
	b = get_bit(maze->noceil, cell);
	if (effects[DIRECTION].power == 1 && a == 0)
		effects[DIRECTION].power = 0;
	if (a == 1) {
		switch (game_state_arg) {
		case 0:
		case 2:
		case 3:
		case 4:
		case 6:
		case 11:
			party_dies(10000);
			return 1;
		case 1:
			if (cur_region == 10) {
				show_maze();
				play_sound(8);
				if (cur_lx < 4) {
					cur_region = 4;
					cur_lx += 4;
					cur_ly += 3;
				} else {
					cur_region = 5;
					cur_lx -= 4;
					cur_ly += 3;
				}
				cur_x = maze->ox[cur_region] + cur_lx;
				cur_y = maze->oy[cur_region] + cur_ly;
				locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y);
				a = 0;
				b = 0;
				save_pos();
			} else {
				party_dies(10000);
				return 1;
			}
			break;
		case 5:
			break;
		case 8:
		case 10:
		case 12:
			if ((game_state_arg != 12 || cur_region < 9) && effects[DIRECTION].power == 0) {
				restore_pos();
				return 0;
			}
			break;
		}
	}
	if (b == 1) {
		switch (game_state_arg) {
		case 2:
			party_dies(0x7e6);
			return 1;
		}
	}
	cur_event = events->first[cur_region];
	return 0;
}

void try_move(int rel)
{
	int k, dir;

	bump_msg = 0x7e4;
	dir = (cur_facing + rel + 4) % 4;
	k = wall_at(dir, cur_region, cur_lx, cur_ly, cur_x, cur_y);
	switch (side_rule[dir]) {
	case 0:
		if (k < 2) {
			if (step(dir))
				return;
		} else if (k == 3 && dir == cur_facing) {
			play_sound(4);
			door_frame = 1;
			show_maze();
			play_sound(13);
			delay(2);
			door_frame = 2;
			show_maze();
			delay(2);
			door_frame = 0;
			if (step(dir))
				return;
		}
		if (has_moved == 0)
			bump(bump_msg, bump_msg == 0x7e4 ? 2 : 0, 2);
		break;
	case 1:
	case 2:
		if (k == 3 && dir == cur_facing)
			bump(0x7e5, 2, text_delay / 2);
		else
			bump(bump_msg, 2, 2);
		break;
	case 3:
		if (k == 2) {
			if (step(dir))
				return;
		} else
			bump(bump_msg, 2, 2);
		break;
	}
}

/* New here: a click on a member's panel beside the view opens their review screen. The rectangles
 * go behind those of the menu, from k on. */
#define CAMP_MENU 0x7d5	/* its first message */
#define PORTRAIT 100	/* maze_menu returns this + the member */

static void portrait_rects(int k)
{
#ifndef ORIGINAL_BUGS
	struct window *win;
	int i, y;

	for (i = 0; i < nparty; i++) {
		win = i % 2 == 0 ? left_win : right_win;
		y = win->y + i / 2 * 4;
		set_rect(k + i, win->x, y, win->x + 6, y + 3);
	}
	set_rect(k + nparty, 0xff, 0, 0, 0);
#endif
}

static void review(int n)
{
	cur_member = n;
	age_effects(1);
	game_state = 0x11;
	next_state = 5;
}

int maze_menu(struct window *win, int first, int *avail, int x0, int y0, int colw, int rows, int hilite, int cancel)
{
	int i, n, sel;
	int map[15];
	char text[15][40];
	char lbl1[10];
	char lbl2[10];
	int px, py, cx, cy;

	if (cancel == 1) {
		px = active_window->cx;
		py = active_window->cy;
		get_message(0x7eb, lbl1);
		get_message(0x7ec, lbl2);
		if (mouse_on == 1)
			puts_font(active_window, lbl1, 3);
		else
			win_puts(active_window, lbl2, 0 - hilite);
	}
	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			if (mouse_on == 0 && cancel == 0 && n == 0)
				win_puts(win, text[n], 0 - hilite);
			else
				puts_font(win, text[n], 3);
			map[n] = i;
			set_rect(n, win->x + cx, win->y + cy,
			    text_len(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	set_rect(n, 0xff, 0, 0, 0);
	if (cancel == 1) {
		set_rect(n, active_window->x + px, active_window->y + py,
		    text_len(lbl2) + active_window->x + px - 1, active_window->y + py);
		set_rect(n + 1, 0xff, 0, 0, 0);
	}
	if (first == CAMP_MENU)
		portrait_rects(n);
	sel = cancel == 1 ? -1 : 0;
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, 0 - hilite);
			} else {
				set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
				win_puts(win, text[sel], 0 - hilite);
			}
		}
		i = maze_get_choice(list_keys, click_rects);
		if (by_mouse == 1) {
			if (first == CAMP_MENU && i >= n)
				return PORTRAIT + i - n;
			sel = i < n ? i : -1;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel != -1 && sel - rows >= 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel -= rows;
				}
				break;
			case 2:
				if (sel != -1) {
					if (sel % rows > 0) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel--;
					} else if (cancel == 1) {
						draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
						sel = -1;
					}
				}
				break;
			case 3:
				if (sel != -1 && sel + rows < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel += rows;
				}
				break;
			case 4:
				if (sel == -1) {
					set_cursor(active_window, px, py);
					puts_font(active_window, lbl1, 3);
					sel = 0;
				} else if (sel % rows < rows - 1 && sel + 1 < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel++;
				}
				break;
			}
	} while (i != 5);
	if (sel == -1)
		return -1;
	return map[sel];
}

void swap_order(struct window *win, int a, int b, int *order)
{
	int t;

	t = order[a];
	order[a] = order[b];
	order[b] = t;
	set_cursor(win, a % 2 * 9 + 2, a / 2 + 1);
	puts_font(win, party[order[a]].name, 3);
	set_cursor(win, b % 2 * 9 + 2, b / 2 + 1);
	puts_font(win, party[order[b]].name, 3);
}

void reorder(void)
{
	int j;
	struct pc tmp[6];
	int a[6], b[6];
	int i, n;

	n = nparty;
	for (i = 0; i < n - 1; i++) {
		cur_member = maze_choose_member(0x7f5, 0);
		tmp[i] = party[cur_member];
		a[i] = roster_id[cur_member];
		b[i] = face_slot[cur_member];
		nparty--;
		for (j = cur_member; j < nparty; j++) {
			party[j] = party[j + 1];
			roster_id[j] = roster_id[j + 1];
			face_slot[j] = face_slot[j + 1];
		}
	}
	tmp[n - 1] = party[0];
	a[n - 1] = roster_id[0];
	b[n - 1] = face_slot[0];
	nparty = n;
	for (j = 0; j < nparty; j++) {
		party[j] = tmp[j];
		roster_id[j] = a[j];
		face_slot[j] = b[j];
		draw_member(j);
	}
}

void recover(int n, int r, int s, int d, int k)
{
	int i, t;

	if (party[n].status < 3) {
		party[n].hp += rnd(r) + party[n].heal * d - party[n].drain * d - party[n].poison * d;
		if (party[n].hp > party[n].maxhp)
			party[n].hp = party[n].maxhp;
		if (party[n].hp <= 0) {
			party[n].hp = 0;
			party[n].sp = 0;
			party[n].status = 3;
			play_sound(party[n].sex + 8);
		} else {
			if (party[n].sp <= 0) {
				party[n].sp = 0;
				party[n].cond[2] = rnd(6) + 6;
			}
			if (s > 0) {
				t = party[n].maxsp * s / 100;
				party[n].sp += rnd(t / 2) + t / 2 + 1;
				if (party[n].sp > party[n].maxsp)
					party[n].sp = party[n].maxsp;
			}
			for (i = 0; i < 10; i++) {
				t = party[n].cond[i];
				if (t > 0 && t != 0xff) {
					t -= d;
					if (t < 0)
						t = 0;
					party[n].cond[i] = t;
				}
			}
			if (party[n].cond[5] == 0 || party[n].poison == 0) {
				party[n].cond[5] = 0;
				party[n].poison = 0;
			}
			if (k > 0) {
				for (i = 0; i < 6; i++) {
					if (party[n].mana_regen[i] < 1)
						party[n].mana_regen[i] = 1;
					party[n].mana[i].cur += rnd(party[n].mana_regen[i] + 1);
					if (party[n].mana[i].cur > party[n].mana[i].max)
						party[n].mana[i].cur = party[n].mana[i].max;
				}
			}
		}
		draw_member(n);
	}
}

int rest(void)
{
	int i, left, t, k, chance;

	maze_prompt_msg(0x7f4);
	skipped = 0;
	left = 8;
	rested += game_time - last_rest;
	t = rested / 60;
	k = 0;
	while (t >= 4) {
		k++;
		t -= 4;
		rested -= 240;
	}
	last_rest = game_time;
	while (left > 0 && skipped == 0 && game_state == 5) {
		for (i = 0; i < nparty; i++) {
			party[i].cond[2] = 10;
			draw_member(i);
		}
		anim_pause(10);
		left--;
		game_time += 60;
		age_effects(60);
		for (i = 0; i < nparty; i++) {
			recover(i, k > 0 ? party[i].rest_hp + 1 : 0, party[i].rest_sp, 6, 1);
			party[i].cond[2] = rnd(5);
			if (party[i].poison > 0)
				party[i].poison--;
		}
		k--;
		party[rnd(nparty)].cond[2] = 0;
		chance = scen_hdr.difficulty == 1 ? 0x3de : 0x3cf;
		if (rnd(1000) >= chance)
			return 1;
		if (key_ready(1) && read_key(1) == 13)
			skipped = 1;
	}
	for (i = 0; i < nparty; i++) {
		if (party[i].sp > party[i].maxsp * 3 / 4)
			party[i].cond[2] = 0;
		draw_member(i);
	}
	return 0;
}

void maze_error_text(char *str)
{
	prompt_text(str);
	play_sound(0);
	anim_pause(text_delay);
}

int save_game(void)
{
	int i, j, fd;
	struct savestate st;
	struct pc rec;
	char buf1[0x542];
	char buf2[0x6cc];
	int n;
	char errmsg[40];
	char msg[40];

	get_message(0x8d1, msg);
	get_message(0x8d2, errmsg);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
	win_show(cmd_win);
	redraw_all();
	if ((fd = file_create("SAVEGAME.DBS")) == -1) {
		maze_error_text(errmsg);
		return -1;
	}
	file_seek(fd, 0, 0);
	prompt_text(msg);
	memcpy(map_store[game_state_arg], maze, master.recsize[2]);
	memcpy(event_store[game_state_arg], events, master.recsize[3]);
	memmove(scen_hdr.bits[game_state_arg], event_bits[game_state_arg], 10);
	if ((n = file_write(fd, &scen_hdr, 0x19e)) <= 0)
		goto failed;
	for (j = 0; j < master.count[2]; j++) {
		if (j < 14) {
			memcpy(buf1, map_store[j], master.recsize[2]);
			memcpy(buf2, event_store[j], master.recsize[3]);
		} else {
			memset(buf1, 0, 0x542);
			memset(buf2, 0, 0x6cc);
		}
		if ((n = file_write(fd, buf1, master.recsize[2])) <= 0)
			goto failed;
		if ((n = file_write(fd, buf2, master.recsize[3])) <= 0)
			goto failed;
	}
	st.x = cur_x;
	st.y = cur_y;
	st.lx = cur_lx;
	st.ly = cur_ly;
	st.region = cur_region;
	st.facing = cur_facing;
	st.map = game_state_arg;
	st.old_x = old_x;
	st.old_y = old_y;
	st.old_lx = old_lx;
	st.old_ly = old_ly;
	st.old_region = old_region;
	st.old_facing = old_facing;
	st.last_map = last_map;
	for (i = 0; i < 6; i++) {
		st.effects[i].time = effects[i].time;
		st.effects[i].power = effects[i].power;
	}
	st.clock = game_time;
	st.last_rest = last_rest;
	st.rested = rested;
	st.nparty = nparty;
	if ((n = file_write(fd, &st, 0x42)) <= 0)
		goto failed;
	for (i = 0; i < nparty; i++) {
		rec = party[i];
		if ((n = file_write(fd, &rec, 0x1b0)) <= 0)
			goto failed;
	}
	if (file_close(fd) == -1) {	/* a full disk may only be noticed here */
		maze_error_text(errmsg);
		return -1;
	}
	return 0;

failed:
	maze_error_text(errmsg);
	file_close(fd);
	return -1;
}

void disk_menu(void)
{
	int i;
	int avail[15];
	struct window *win;

	win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(active_window, 0);
	win_pattern(bottom_win, 0);
	redraw_all();
	need_redraw = 1;
	maze_prompt_msg(0x898);
	for (i = 0; i <= 5; i++)
		avail[i] = 1;
	avail[3] = 0;
	avail[6] = -1;
	i = maze_menu(win, 0x899, avail, 1, 1, 0x14, 3, 5, 0);
	close_window(win, 0);
	switch (i) {
	case 0:
		save_game();
		break;
	case 1:
		if (save_game() != -1)
			game_state = 7;
		break;
	case 2:
		game_state = 7;
		break;
	case 3:
		break;
	case 4:
		game_state = 0x18;
		next_state = 0x19;
		break;
	case 5:
		break;
	}
	win_ornament(bottom_win, 0);
}

void camp_menu(void)
{
	int i;
	int avail[15];
	struct window *win;

	win_hide(cmd_win);
	win = open_window(0, 0x13, 0x13, 5, 0x14, -4, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	redraw_all();
	need_redraw = 1;
	set_cursor(active_window, 3, 0);
	print_message(0x7d2, active_window, 0x12);
	active_window->cx++;
	for (i = 0; i <= 8; i++)
		avail[i] = 1;
	if (nparty < 2)
		avail[5] = 0;
	avail[9] = -1;
	i = maze_menu(win, CAMP_MENU, avail, 1, 1, 7, 3, 5, 0);
	close_window(win, 0);
	switch (i) {
	case 0:
		use_wall();
		age_effects(1);
		break;
	case 1:
		if ((cur_member = maze_choose_member(0x7ea, 1)) != -1)
			review(cur_member);
		break;
	case 2:
		if ((cur_member = maze_choose_member(0x7ed, 1)) != -1 && can_act(cur_member)) {
			age_effects(1);
			game_state = 0x13;
			next_state = 5;
		}
		break;
	case 3:
		if ((cur_member = maze_choose_member(0x7ef, 1)) != -1 && can_act(cur_member)
		    && party[cur_member].nitems > 0) {
			age_effects(1);
			game_state = 0x14;
			next_state = 5;
		}
		break;
	case 4:
		open_ev();
		age_effects(1);
		break;
	case 5:
		reorder();
		break;
	case 6:
		if (rest() == 1) {
			fight_mon = pick_monster(maze_pick_group(cur_region));
			in_lair = 0;
			no_escape = 0;
			game_state = 10;
		}
		break;
	case 7:
		disk_menu();
		break;
	case 8:
		break;
	default:
		review(i - PORTRAIT);
		break;
	}
	win_show(cmd_win);
	win_pattern(active_window, 0);
}

void maze_loop(void)
{
	int c, i, t, hit, alive, out;

	if (cur_event >= 0 && events->first[cur_region] > cur_event)
		cur_event = events->first[cur_region];
	if (next_state != 0x17)
		fill_lair(cur_region, cur_lx, cur_ly, 0);
	init_view();
	redraw_all();
	next_state = 5;
	game_state = 5;
	need_clear = 1;
	do {
		if (need_view == 1)
			show_maze();
		hit = get_bit(lairs, cur_region * 64 + cur_ly * 8 + cur_lx);
		if (hit == 1) {
			fight_mon = pick_monster(maze_pick_group(cur_region));
			in_lair = hit;
			no_escape = 0;
			game_state = 10;
			return;
		}
		if (get_bit(has_event, cur_region * 64 + cur_ly * 8 + cur_lx) == 1
		    && has_moved == 1) {
			run_events();
			if (game_state != 5)
				return;
		}
		game_time++;
		if (game_time % 10 == 5) {
			for (i = 0; i < nparty; i++) {
				if (party[i].status < 3) {
					t = game_time % 60 / 10 == i ? 1 : 0;
					if (t) {
						party[i].sp -= party[i].tiring + 1;
						if (party[i].sp < 0)
							party[i].sp = 0;
					}
					recover(i, 0, 0, 1, t);
				}
			}
		}
		alive = 0;
		out = 0;
		for (i = 0; i < nparty; i++) {
			if (party[i].status == 0)
				alive++;
			if (party[i].cond[2] > 0 || party[i].cond[3] > 0)
				out++;
		}
		if (alive == 0) {
			game_state = 8;
			return;
		}
		if (out == nparty && rest() == 1) {
			fight_mon = pick_monster(maze_pick_group(cur_region));
			in_lair = 0;
			no_escape = 0;
			game_state = 10;
			return;
		}
		need_view = 0;
		has_moved = 0;
		if (rnd(1000) >= 995) {
			fight_mon = pick_monster(maze_pick_group(cur_region));
			in_lair = 0;
			no_escape = 0;
			game_state = 10;
			return;
		}
		if (need_redraw == 1) {
			redraw_all();
			need_redraw = 0;
		}
		if ((game_state_arg == 5 || game_state_arg == 12 && cur_region > 8)
		    && get_bit(maze->pit, cur_region * 64 + cur_ly * 8 + cur_lx) == 1) {
			win_pattern(active_window, 1);
			wait_tenth();
			maze_prompt_msg(0x7e7);
			need_clear = 1;
		} else if (game_state_arg == 8 && effects[DIRECTION].power == 1) {
			win_pattern(active_window, 1);
			wait_tenth();
			maze_prompt_msg(0x806);
			need_clear = 1;
		} else if (need_clear == 1) {
			win_pattern(active_window, 1);
			need_clear = 0;
		}
		set_rect(0, 0x21, 0x14, 0x22, 0x15);
		set_rect(1, 0x24, 0x16, 0x25, 0x17);
		set_rect(2, 0x20, 0x16, 0x23, 0x17);
		set_rect(3, 0x1e, 0x16, 0x1f, 0x17);
		set_rect(4, 0x15, 0x14, 0x1b, 0x17);
		set_rect(5, 0xff, 0, 0, 0);
		portrait_rects(5);
		c = maze_get_choice(maze_keys, click_rects);
		switch (c) {
		case 0:
			idle_count = 0;
			try_move(0);
			age_effects(1);
			break;
		case 1:
		case 3:
			idle_count = 0;
			if (sidestep == 0) {
				cur_facing = (cur_facing + c) % 4;
				need_view = 1;
				if (cur_facing == event_side) {
					has_moved = 1;
					cur_event = events->first[cur_region];
				}
			} else
				try_move(c == 3 ? -1 : 1);
			age_effects(1);
			break;
		case 2:
			sidestep = (sidestep + 1) % 2;
			win_hide(cmd_win);
			if (sidestep == 0) {
				put_2x2(cmd_win, 0xd, 1, 5, 6, 7, 8);
				put_2x2(cmd_win, 0xa, 3, 1, 0xd, 3, 0xe);
				put_4x2(cmd_win, 0xc, 3, 0x11);
				put_2x2(cmd_win, 0x10, 3, 0xf, 0xa, 0x10, 0xc);
			} else {
				put_2x2(cmd_win, 0xd, 1, 5, 6, 7, 8);
				put_2x2(cmd_win, 0xa, 3, 1, 2, 3, 4);
				put_4x2(cmd_win, 0xc, 3, 0x19);
				put_2x2(cmd_win, 0x10, 3, 9, 0xa, 0xb, 0xc);
			}
			win_show(cmd_win);
			win_draw(cmd_win);
			need_view = 1;
			break;
		case 4:
			camp_menu();
			break;
		default:
			if (by_mouse == 1)
				review(c - 5);
			break;
		}
	} while (game_state == 5);
}

void move_to(int x, int y)
{
	cur_x = x;
	cur_y = y;
	locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y);
}

int flee_step(int dir, char *visited)
{
	int a, b, c, ox, oy;
	int cell;

	cell = cur_region * 64 + cur_ly * 8 + cur_lx;
	c = get_field(maze->feature, cell, 4);
	if ((c == 1 || c == 2) && get_field(maze->facing, cell, 2) == dir)
		return 1;
	ox = cur_x;
	oy = cur_y;
	move_party(dir, 1);
	if (locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y)) {
		move_to(ox, oy);
		return 1;
	}
	cell = cur_region * 64 + cur_ly * 8 + cur_lx;
	if (get_bit(visited, cell) == 1 || get_bit(lairs, cell) == 1) {
		move_to(ox, oy);
		return 1;
	}
	a = get_bit(maze->pit, cell);
	b = get_bit(maze->noceil, cell);
	if (a == 1) {
		switch (game_state_arg) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 6:
		case 8:
		case 10:
		case 12:
			if (game_state_arg != 12 || cur_region < 9) {
				move_to(ox, oy);
				return 1;
			}
			break;
		}
	}
	if (b == 1) {
		switch (game_state_arg) {
		case 2:
			move_to(ox, oy);
			return 1;
		}
	}
	cur_event = events->first[cur_region];
	return 0;
}

int flee_ahead(char *visited)
{
	int k;

	k = wall_at(cur_facing, cur_region, cur_lx, cur_ly, cur_x, cur_y);
	if (k < 2)
		return flee_step(cur_facing, visited);
	return 1;
}

void glance_back(void)
{
	int x, y, a, b, c;

	x = cur_x;
	y = cur_y;
	a = cur_lx;
	b = cur_ly;
	c = cur_region;
	cur_x = old_x;
	cur_y = old_y;
	cur_lx = old_lx;
	cur_ly = old_ly;
	cur_region = old_region;
	show_maze();
	anim_pause(2);
	cur_x = x;
	cur_y = y;
	cur_lx = a;
	cur_ly = b;
	cur_region = c;
}

int say_running(void)
{
	redraw_all();
	maze_prompt_msg(0x7f9);
	return 1;
}

void flee(int n)
{
	int back, turn, shown, dir, moved;
	char visited[0x60];

	memset(visited, 0, 0x60);
	next_state = 0x17;
	game_state = 5;
	win_pattern(active_window, 0);
	shown = 0;
	set_bit(visited, cur_region * 64 + cur_ly * 8 + cur_lx, 1);
	back = cur_facing;
	if (game_state_arg == last_map)
		back = (old_facing + 2) % 4;
	turn = (cur_facing + 3) % 4 == back ? 3 : 1;
	while (cur_facing != back) {
		cur_facing = (cur_facing + turn) % 4;
		show_maze();
		if (shown == 0)
			shown = say_running();
		anim_pause(2);
	}
	dir = -1;
	do {
		moved = 0;
		save_pos();
		if (dir != -1 && rnd(4) == 0) {
			cur_facing = (cur_facing + dir) % 4;
			if (flee_ahead(visited) == 0) {
				if (shown == 0)
					shown = say_running();
				glance_back();
				moved = 1;
			} else {
				cur_facing = (cur_facing + 2) % 4;
				if (flee_ahead(visited) == 0) {
					if (shown == 0)
						shown = say_running();
					glance_back();
					moved = 1;
				} else
					cur_facing = old_facing;
			}
		}
		if (moved == 0 && flee_ahead(visited) == 1) {
			cur_facing = ((rnd(2) == 0 ? 1 : 3) + cur_facing) % 4;
			if (flee_ahead(visited) == 0)
				glance_back();
			else {
				cur_facing = (cur_facing + 2) % 4;
				if (flee_ahead(visited) == 0)
					glance_back();
				else {
					cur_facing = old_facing;
					win_pattern(active_window, 1);
					return;
				}
			}
		}
		set_bit(visited, cur_region * 64 + cur_ly * 8 + cur_lx, 1);
		show_maze();
		if (shown == 0)
			shown = say_running();
		anim_pause(2);
		dir = rnd(2) ? 1 : 3;
		n--;
	} while (n > 0 && find_event(cur_lx, cur_ly, cur_region, cur_event) == -1);
	age_effects(2);
	anim_pause(text_delay / 4);
	win_pattern(active_window, 1);
}
