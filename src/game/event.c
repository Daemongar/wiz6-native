#include "game.h"

/* Maze events */
void store_maze(void)
{
	memmove(scen_hdr.bits[game_state_arg], event_bits[game_state_arg], 10);
	memcpy(map_store[game_state_arg], maze, master.recsize[2]);
	memcpy(event_store[game_state_arg], events, master.recsize[3]);
}

int maze_get_key(int n)
{
	while (key_ready(n) == 0) {
		if (idle_count == 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
		} else
			idle_noise();
		idle_count = (idle_count + 1) % 10;
	}
	return (unsigned char)read_key(n);
}

void maze_read_line(struct window *win, char *buf, int max, int color, int numeric)
{
	int c, n, x, y;

	x = win->cx;
	y = win->cy;
	n = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	while ((c = maze_get_key(1)) != 13) {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (n > 0) {
				n--;
				buf[n] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (n >= max)
			play_sound(0);
		else if (numeric == 0 && c >= 0x20 && c <= 0x7f
		    || numeric == 1 && c >= '0' && c <= '9') {
			buf[n] = c;
			n++;
			buf[n] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

void maze_wait_enter(void)
{
	int blink;

	blink = 3;
	flush_keys();
	do {
		while (key_ready(1) == 0) {
			if (any_click())
				return;
			if (idle_count == 0) {
				anim_frame = (anim_frame + 1) % 2;
				show_maze();
				if (blink < 2) {
					set_cursor(text_win, 0x27, 4);
					win_putc(text_win, ' ', 1);
				} else {
					set_cursor(text_win, 0x27, 4);
					putc_font(text_win, 0x7e, 1);
				}
				blink = (blink + 1) % 4;
			} else
				idle_noise();
			idle_count = (idle_count + 1) % 10;
		}
	} while (read_key(1) != 13);
}

void maze_end_page(int f)
{
	if (f == 1)
		anim_pause(text_delay);
	else {
		maze_wait_enter();
		win_wipe(text_win, 1);
		text_row = 0;
	}
}

void maze_print_text(unsigned char *s, int f)
{
	int x, k;

	while ((k = find_char("!%#&]@~", *s)) >= 0) {
		switch (k) {
		case 0:
			s++;
			text_row++;
			break;
		case 1:
			s++;
			anim_pause(text_delay);
			break;
		case 2:
			s++;
			s++;
			break;
		case 3:
			s++;
			break;
		case 4:
			s++;
			win_wipe(text_win, 1);
			text_row = 0;
			break;
		case 5:
			s++;
			maze_end_page(0);
			break;
		case 6:
			s++;
			if (*s >= 14) {
				if (*s != cur_music)
					load_music(*s);
				play_sound(14);
			} else
				play_sound(*s);
			s++;
			break;
		}
	}
	if (text_row > 4)
		maze_end_page(0);
	x = 20 - (text_len(s) + 1) / 2;
	switch (*s) {
	case '$':
		s++;
		x = 0;
		break;
	case '^':
		s++;
		x = text_col;
		break;
	}
	set_cursor(text_win, x, text_row);
	text_col = x;
	text_row++;
	win_puts(text_win, s, event_color);
}

void maze_show_text(int msg, int f)
{
	char buf[80];

	text_col = 0;
	text_row = 0;
	text_shown = 1;
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 1);
	do {
		get_message(msg, buf);
		if (msg_missing == 0) {
			maze_print_text(buf, f);
			msg++;
		}
	} while (msg_missing == 0);
	maze_end_page(f);
	close_window(text_win, 0);
	win_show(active_window);
	win_show(bottom_win);
}

int pick_open(int *open)
{
	int i;

	i = rnd(4);
	while (open[i] == 0)
		i = (i + 1) % 4;
	return i;
}

void spinner(void)
{
	int i, j;
	int open[4];
	int bits, count, dist, turns, dir, spin, step, random, pause;

	if (events->msg[cur_event] > 0) {
		maze_prompt_msg(events->msg[cur_event]);
		anim_pause(text_delay);
		win_pattern(active_window, 1);
	}
	pause = events->delay[cur_event];
	bits = events->bits[cur_event];
	for (i = 0; i < 4; i++)
		open[i] = bits_of(bits, i + 8, 1);
	count = bits_of(bits, 0, 8);
	dist = events->arg[cur_event];
	spin = bits_of(bits, 12, 1);
	step = bits_of(bits, 13, 1) == 1 ? 1 : -1;
	random = bits_of(bits, 14, 1);
	for (i = 0; i < count; i++) {
		dir = pick_open(open);
		if (spin == 1 && dir != cur_facing) {
			if (step == 1)
				turns = (dir - cur_facing + 4) % 4;
			else
				turns = (cur_facing - dir + 4) % 4;
			if (dist == 0)
				turns--;
			for (j = 0; j < turns; j++) {
				anim_pause(pause);
				cur_facing = (cur_facing + step + 4) % 4;
				show_maze();
			}
		}
		anim_pause(pause);
		cur_facing = dir;
		if (dist > 0) {
			old_x = cur_x;
			old_y = cur_y;
			old_lx = cur_lx;
			old_ly = cur_ly;
			old_region = cur_region;
			old_facing = cur_facing;
			if (random == 1)
				move_party(cur_facing, rnd(dist) + 1);
			else
				move_party(cur_facing, dist);
			if (locate(&cur_lx, &cur_ly, &cur_region, cur_x, cur_y) == 1) {
				party_dies(0x7e6);
				return;
			}
			cur_event = events->first[cur_region];
			ev_next = 0;
		}
		show_maze();
	}
	anim_pause(pause);
}

void set_flag(int n)
{
	if (n > 0 && events->flag[cur_event] > 0) {
		set_bit(event_bits[game_state_arg], events->flag[cur_event], 1);
		if (n > 1)
			set_bit(scen_hdr.bits[game_state_arg], events->flag[cur_event], 1);
	}
}

void teleport(void)
{
	int bits, z;

	bits = events->bits[cur_event];
	set_flag(bits_of(bits, 10, 2));
	cur_lx = bits_of(bits, 0, 3);
	cur_ly = bits_of(bits, 3, 3);
	cur_region = bits_of(bits, 6, 4);
	z = events->arg[cur_event];
	if (z == 99)
		z = -1;
	cur_x = maze->ox[cur_region] + cur_lx;
	cur_y = maze->oy[cur_region] + cur_ly;
	cur_event = events->first[cur_region];
	ev_next = 0;
	if (z == game_state_arg)
		show_maze();
	else {
		store_maze();
		enter_map(z);
		if (game_state_arg >= 0)
			show_maze();
		has_moved = 1;
	}
}

void warp_ev(void)
{
	int m;

	m = events->msg[cur_event];
	switch (m) {
	case 0:
	case 1:
		teleport();
		break;
	case 2:
		maze_prompt_msg(0x804);
		play_sound(8);
		anim_pause(text_delay / 4);
		need_clear = 1;
		teleport();
		break;
	case 4:
	case 5:
	case 6:
		play_sound(8);
		teleport();
		break;
	}
}

void ev18_none(void)
{
}

void fight_ev(void)
{
	int bits;

	bits = events->bits[cur_event];
	if (bits_of(bits, 14, 1) == 1) {
		event_side = bits_of(bits, 12, 2);
		if (event_side != cur_facing)
			return;
	}
	if (events->msg[cur_event] > 0)
		maze_show_text(events->msg[cur_event], 0);
	if (bits_of(bits, 8, 1) == 1)
		return;
	loot_rec = events->arg[cur_event];
	game_state = 0x15;
}

void maze_notice(int n)
{
	char buf[80];

	text_shown = 1;
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	redraw_all();
	get_message(0x7f8, buf);
	str_subst(buf, party[n].name, '^');
	set_cursor(text_win, 20 - (text_len(buf) + 1) / 2, 1);
	win_puts(text_win, buf, 5);
	play_sound(0);
	anim_pause(text_delay);
	close_window(text_win, 0);
	win_show(active_window);
	win_show(bottom_win);
}

void search(void)
{
	int i, k;
	int tried[6];

	if (effects[DETECT].time > 0 && rnd(100) < effects[DETECT].power)
		secret_found = 1;
	for (i = 0; i < nparty; i++)
		tried[i] = 0;
	for (i = 0; i < nparty; i++) {
		do
			k = rnd(nparty);
		while (tried[k] != 0);
		tried[k] = 1;
		if (party[k].status != 0 || party[k].cond[2] != 0 || party[k].cond[3] != 0)
			;
		else if (rnd(game_state_arg * 10 + 0x6e) < party[k].skill[0xb]) {
			maze_notice(k);
			return;
		}
	}
}

void wall_ev(void)
{
	int i, any, b;

	if (events->msg[cur_event] > 0)
		maze_show_text(events->msg[cur_event], 0);
	any = 0;
	for (i = 0; i < 4; i++) {
		side_rule[i] = bits_of(events->bits[cur_event], i * 2, 2);
		if (bits_of(events->bits[cur_event], i * 2 + 8, 2) == 2)
			any = 1;
	}
	if (any)
		search();
	b = events->arg[cur_event];
	set_flag(bits_of(b, 5, 2));
}

void ev17_none(void)
{
}

int field2(int bits, int i)
{
	return bits_of(bits, i * 2, 2);
}

void walls_ev(void)
{
	int cell, bits, x, y, z, lx, ly, show, fl;

	bits = events->bits[cur_event];
	lx = bits_of(bits, 0, 3);
	ly = bits_of(bits, 3, 3);
	z = bits_of(bits, 6, 4);
	show = bits_of(bits, 10, 1);
	fl = bits_of(bits, 11, 2);
	x = maze->ox[z] + lx;
	y = maze->oy[z] + ly;
	bits = events->arg[cur_event];
	cell = z * 64 + ly * 8 + lx;
	set_field(maze->north, cell, 2, field2(bits, 0));
	set_field(maze->east, cell, 2, field2(bits, 1));
	if (locate(&lx, &ly, &z, x, y - 1) == 0) {
		cell = z * 64 + ly * 8 + lx;
		set_field(maze->north, cell, 2, field2(bits, 2));
	}
	if (locate(&lx, &ly, &z, x - 1, y) == 0) {
		cell = z * 64 + ly * 8 + lx;
		set_field(maze->east, cell, 2, field2(bits, 3));
	}
	if (show == 1)
		show_maze();
	if (events->msg[cur_event] > 0)
		play_sound(events->msg[cur_event]);
	set_flag(fl);
}

void switch_ev(void)
{
	int bits, flag, want, lvl;

	if (events->arg[cur_event] > 0)
		play_sound(events->arg[cur_event]);
	bits = events->bits[cur_event];
	want = bits_of(bits, 15, 1);
	if (get_bit(event_bits[game_state_arg], events->msg[cur_event]) != want
	    || get_bit(event_bits[game_state_arg], events->delay[cur_event]) != want)
		return;
	flag = bits_of(bits, 0, 8);
	lvl = bits_of(bits, 8, 4);
	switch (bits_of(bits, 12, 2)) {
	case 0:
		set_bit(event_bits[lvl], flag, 0);
		break;
	case 1:
		set_bit(event_bits[lvl], flag, 1);
		break;
	case 2:
		set_bit(event_bits[lvl], flag, (get_bit(event_bits[lvl], flag) + 1) % 2);
		break;
	}
	if (bits_of(bits, 14, 1) == 1)
		set_bit(scen_hdr.bits[lvl], flag, get_bit(event_bits[lvl], flag));
}

void maze_say_line(int n, char *a, char *b, char *c, int cn, int ca, int cb, int cc)
{
	int gaps;

	win_wipe(text_win, 0);
	redraw_all();
	gaps = (*a ? 1 : 0) + (*b ? 1 : 0) + (*c ? 1 : 0) + 1;
	set_cursor(text_win,
	    20 - (text_len(party[n].name) + text_len(a) + text_len(b) + text_len(c) + gaps) / 2, 1);
	win_puts(text_win, party[n].name, cn);
	text_win->cx++;
	if (*a) {
		win_puts(text_win, a, ca);
		text_win->cx++;
	}
	if (*b) {
		win_puts(text_win, b, cb);
		text_win->cx++;
	}
	if (*c) {
		win_puts(text_win, c, cc);
		text_win->cx++;
	}
}

void maze_afflict(int n, int msg, int save, int cond)
{
	char buf[80];
	char s1[5], s2[5];

	if (save == 0 || rnd(100) > party[n].resist[save]) {
		if (party[n].status < cond) {
			party[n].status = cond;
			if (cond >= 3) {
				party[n].hp = 0;
				party[n].sp = 0;
				play_sound(party[n].sex + 8);
			}
			get_message(msg, buf);
			s1[0] = 0;
			s2[0] = 0;
			maze_say_line(n, buf, s1, s2, 1, 6, 0, 0);
			draw_member(n);
			anim_pause(text_delay);
		}
	}
}

void maze_hurt(int n, int cnt, int sides)
{
	int dmg;
	char a[20], b[20], c[20];

	dmg = roll(mkdice(cnt, sides, 0));
	if (dmg == 0 || party[n].status >= 3)
		return;
	int_text(dmg, b);
	get_message(0x146f, a);
	get_message(0x1470, c);
	if (party[n].hp < dmg)
		dmg = party[n].hp;
	party[n].hp -= dmg;
	maze_say_line(n, a, b, c, 1, 5, 5, 5);
	draw_member(n);
	if (party[n].hp <= 0) {
		anim_pause(2);
		maze_afflict(n, 0x1490, 0, 3);
	} else {
		play_sound(2);
		anim_pause(text_delay);
	}
}

void maze_add_cond(int n, int msg, int save, int k, int cnt, int sides, int base)
{
	int amt;
	char buf[80], s1[80], s2[80];

	if (party[n].status >= 2)
		return;
	amt = roll(mkdice(cnt, sides, base));
	if (save == 0 || rnd(100) > party[n].resist[save] - cnt * 3) {
		if (base == 0xff)
			party[n].cond[k] = 0xff;
		else {
			if (party[n].cond[k] + amt > 250)
				amt = 250 - party[n].cond[k];
			party[n].cond[k] += amt;
		}
		if (k == 5)
			party[n].poison = cnt;
		get_message(msg, buf);
		s1[0] = 0;
		s2[0] = 0;
		maze_say_line(n, buf, s1, s2, 1, 6, 0, 0);
		draw_member(n);
		anim_pause(text_delay);
	}
}

void trap_ev(void)
{
	int i, kind, bits, cnt, sides, save, nosave, chk;
	char buf[80];

	bits = events->bits[cur_event];
	if (bits_of(bits, 8, 4) == 4) {
		party_dies(10000);
		return;
	}
	text_shown = 1;
	if (events->arg[cur_event] > 0) {
		if (events->arg[cur_event] >= 14) {
			if (events->arg[cur_event] != cur_music)
				load_music(events->arg[cur_event]);
			play_sound(14);
		} else
			play_sound(events->arg[cur_event]);
	}
	if (events->msg[cur_event] > 0)
		maze_show_text(events->msg[cur_event], 0);
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	kind = bits_of(bits, 8, 4);
	sides = bits_of(bits, 0, 4);
	cnt = bits_of(bits, 4, 4);
	chk = bits_of(bits, 12, 1);
	nosave = bits_of(bits, 15, 1);
	if (chk != 0 && effects[LEVITATE].time > 0) {
		nosave = 1;
		get_message(0x808, buf);
		win_wipe(text_win, 0);
		redraw_all();
		set_cursor(text_win, 20 - (text_len(buf) + 1) / 2, 1);
		win_puts(text_win, buf, 6);
		play_sound(0);
		anim_pause(text_delay);
	}
	save = events->delay[cur_event];
	for (i = 0; i < nparty; i++) {
		if (rnd(0x36) > party[i].stats[4] - cnt) {
			if (nosave == 0 && (save == 0
			    || rnd(100) > party[i].resist[save] - cnt * 3))
				maze_hurt(i, cnt, sides);
			if (kind > 0) {
				if (kind < 6)
					maze_afflict(i, kind + 0x148d, save, kind);
				else
					maze_add_cond(i, kind + 0x147c, save, kind - 6, cnt, 10, cnt);
			}
		}
	}
	set_flag(bits_of(events->bits[cur_event], 13, 2));
	close_window(text_win, 0);
	win_show(active_window);
	win_show(bottom_win);
}

void msg_ev(void)
{
	int bits;

	bits = events->bits[cur_event];
	if (bits_of(bits, 6, 1) == 1) {
		event_side = bits_of(bits, 4, 2);
		if (event_side != cur_facing)
			return;
	}
	maze_show_text(events->msg[cur_event], bits_of(events->bits[cur_event], 2, 1));
	set_flag(bits_of(events->bits[cur_event], 0, 2));
}

void encounter_ev(void)
{
	if (bits_of(events->bits[cur_event], 3, 1) == 1)
		fight_mon = pick_monster(events->arg[cur_event]);
	else
		fight_mon = events->arg[cur_event];
	in_lair = 1;
	no_escape = 1;
	game_state = 10;
	set_flag(bits_of(events->bits[cur_event], 4, 2));
	cur_event++;
}

void npc_ev(void)
{
	int bits;

	bits = events->bits[cur_event];
	if (bits_of(bits, 2, 1) == 1) {
		event_side = bits_of(bits, 0, 2);
		if (event_side != cur_facing)
			return;
	}
	fight_mon = events->arg[cur_event];
	in_lair = 1;
	game_state = 0x12;
	cur_event++;
}

void set_door(int x, int y, int dir, int on, int force)
{
	int cell, lx, ly, z;

	if (locate(&lx, &ly, &z, x, y) == 0) {
		cell = z * 64 + ly * 8 + lx;
		if (on == 0) {
			if (force == 1 || get_field(maze->feature, cell, 4) == 7) {
				set_field(maze->feature, cell, 4, 0);
				set_field(maze->facing, cell, 2, 0);
			}
		} else if (force == 1 || get_field(maze->feature, cell, 4) == 0) {
			set_field(maze->feature, cell, 4, 7);
			set_field(maze->facing, cell, 2, dir);
		}
	}
}

void anim_door(int mode, int side, int k, int snd)
{
	int i, slot, g;
	char str[10];
	int dx, dy;

	if (mode == 1) {
		dx = 0;
		dy = 0 - door_dy[k];
	} else {
		dx = door_dx[k];
		dy = door_dy[k];
	}
	for (i = 0; i < 7; i++) {
		anim_frame = (anim_frame + 1) % 2;
		draw_maze();
		slot = 2;
		g = k + 10;
		str[0] = g;
		str[1] = 0;
		if (k > 0 || side == 1)
			put_frames(slot,
			    front_x[k][side] + frame_x(slot, g, 0) + i * dy - dx,
			    picslots[slot].fy[g],
			    front_x[k][side] + door_clip[k][0],
			    front_x[k][side] + door_clip[k][1], 0, 0, str);
		show_rect(view_win);
		if (snd > 0)
			play_sound(snd);
	}
}

void anim_sounds(int n, int snd)
{
	int i;

	for (i = 0; i < n; i++)
		if (snd > 0) {
			anim_frame = (anim_frame + 1) % 2;
			show_maze();
			play_sound(snd);
			wait_tenth();
		}
}

void door_ev(void)
{
	int cell, bits, x, y, z, lx, ly, val, vis, door, open, snd, rel;
	int b, a, side, face;

	bits = events->bits[cur_event];
	a = events->msg[cur_event] / 256;
	b = events->msg[cur_event] % 256;
	side = events->delay[cur_event] / 256;
	face = events->delay[cur_event] % 256;
	rel = (cur_facing - side + 4) % 4;
	if (rel == 3)
		rel = -1;
	snd = events->arg[cur_event];
	lx = bits_of(bits, 0, 3);
	ly = bits_of(bits, 3, 3);
	z = bits_of(bits, 6, 4);
	door = bits_of(bits, 10, 1);
	open = bits_of(bits, 11, 1);
	vis = bits_of(bits, 12, 1);
	x = maze->ox[z] + lx;
	y = maze->oy[z] + ly;
	val = open == 0 ? 1 : 2;
	cell = z * 64 + ly * 8 + lx;
	if (vis != 0 && door == 1 && rel == 0 && open == 1) {
		if (cur_facing == face)
			anim_door(0, a, b, snd);
		else
			anim_sounds(7, snd);
	}
	switch (side) {
	case 0:
		set_field(maze->north, cell, 2, val);
		if (door == 1) {
			set_door(x, y, 0, open, 0);
			set_door(x, y + 1, 2, open, 0);
		}
		break;
	case 1:
		set_field(maze->east, cell, 2, val);
		if (door == 1) {
			set_door(x, y, 1, open, 0);
			set_door(x + 1, y, 3, open, 0);
		}
		break;
	case 2:
		if (door == 1) {
			set_door(x, y, 2, open, 0);
			set_door(x, y - 1, 0, open, 0);
		}
		if (locate(&lx, &ly, &z, x, y - 1) == 0) {
			cell = z * 64 + ly * 8 + lx;
			set_field(maze->north, cell, 2, val);
		}
		break;
	case 3:
		if (door == 1) {
			set_door(x, y, 3, open, 0);
			set_door(x - 1, y, 1, open, 0);
		}
		if (locate(&lx, &ly, &z, x - 1, y) == 0) {
			cell = z * 64 + ly * 8 + lx;
			set_field(maze->east, cell, 2, val);
		}
		break;
	}
	if (vis != 0) {
		if (door == 1) {
			if (rel == 0 && open == 0) {
				if (cur_facing == face)
					anim_door(1, a, b, snd);
				else
					anim_sounds(7, snd);
			} else if (rel == 1 && open == 0 || rel == -1 && open == 1) {
				draw_maze();
				anim_sounds(1, snd);
				show_rect(view_win);
				anim_sounds(6, snd);
			} else if (rel == 1 && open == 1 || rel == -1 && open == 0) {
				draw_maze();
				anim_sounds(6, snd);
				show_rect(view_win);
				anim_sounds(1, snd);
			} else if (rel == 2)
				anim_sounds(7, snd);
		} else {
			show_maze();
			if (snd > 0)
				play_sound(snd);
		}
	} else {
		if (door == 1)
			anim_sounds(7, 3);
		else
			play_sound(4);
		anim_pause(2);
	}
	if (events->flag[cur_event] > 0)
		set_flag(2);
}

void random_ev(void)
{
	int bits, range, v, thr, flag;

	anim_pause(5);
	bits = events->bits[cur_event];
	range = bits_of(bits, 0, 8);
	v = events->arg[cur_event];
	if (v > 0)
		thr = v;
	else
		thr = rnd(range);
	flag = rnd(range) < thr ? events->msg[cur_event] : events->delay[cur_event];
	set_bit(event_bits[game_state_arg], flag, 0);
	if (bits_of(bits, 8, 1) == 1)
		set_bit(scen_hdr.bits[game_state_arg], flag, 0);
	if (game_state_arg == 7 && flag == 0x18) {
		set_bit(event_bits[game_state_arg], 0x12, 1);
		set_bit(scen_hdr.bits[game_state_arg], 0x12, 1);
	}
	set_flag(bits_of(events->bits[cur_event], 9, 2));
}

void feature_ev(void)
{
	int cell, bits, lx, ly, z;

	bits = events->bits[cur_event];
	lx = bits_of(bits, 0, 3);
	ly = bits_of(bits, 3, 3);
	z = bits_of(bits, 6, 4);
	cell = z * 64 + ly * 8 + lx;
	set_field(maze->feature, cell, 4, events->msg[cur_event]);
	set_field(maze->facing, cell, 2, events->arg[cur_event]);
	if (bits_of(bits, 10, 1) == 1)
		show_maze();
	if (events->delay[cur_event] > 0)
		play_sound(events->delay[cur_event]);
	set_flag(bits_of(bits, 11, 2));
}

void swap_flags(int a, int b, int which)
{
	int off, on;

	off = which == 0 ? a : b;
	on = which == 0 ? b : a;
	if (off) {
		set_bit(event_bits[game_state_arg], off, 0);
		set_bit(scen_hdr.bits[game_state_arg], off, 0);
	}
	if (on) {
		set_bit(event_bits[game_state_arg], on, 1);
		set_bit(scen_hdr.bits[game_state_arg], on, 1);
	}
}

void puzzle_ev(void)
{
	int i, pos, sel, bits, msg, n, len, snd, anyorder, single, once, wrong;
	int done, abort;
	unsigned char buf[80];
	char text[80];
	int avail[16];
	int flag;

	if (events->arg[cur_event] > 0)
		maze_show_text(events->msg[cur_event] + events->arg[cur_event], 0);
	bits = events->bits[cur_event];
	n = bits_of(bits, 0, 4);
	len = bits_of(bits, 4, 4);
	snd = bits_of(bits, 8, 4);
	anyorder = bits_of(bits, 12, 1);
	single = bits_of(bits, 13, 1);
	once = bits_of(bits, 14, 1);
	abort = bits_of(bits, 15, 1);
	text_shown = 1;
	msg = events->msg[cur_event];
	win_pattern(active_window, 0);
	win_hide(active_window);
	if (single == 1)
		get_message(0x7f6, buf);
	else {
		get_message(msg, buf);
		msg++;
	}
	set_cursor(active_window, 20 - (text_len(buf) + 1) / 2, 0);
	puts_font(active_window, buf, 3);
	win_show(active_window);
	text_win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	win_fill(text_win, 0x20, 3, 0);
	win_pattern(bottom_win, 0);
	redraw_all();
	get_message(msg, buf);
	msg++;
	for (i = 0; i < n; i++)
		avail[i] = 1;
	avail[n] = -1;
	if (single == 1) {
		get_message(msg, text);
		sel = maze_menu(text_win, msg, avail, 20 - (text_len(text) + 1) / 2, 1, 0x14, 4, 5, 0);
		flag = buf[sel * 2] * 10 + buf[sel * 2 + 1] - 528;
		if (flag > 0 && flag < 80)
			set_bit(event_bits[game_state_arg], flag, 0);
	} else {
		wrong = 0;
		done = 0;
		for (i = 0; i < len; i++) {
			win_fill(text_win, 0x20, 3, 0);
			win_draw(text_win);
			get_message(msg, text);
			sel = maze_menu(text_win, msg, avail, 20 - (text_len(text) * 2 + 4) / 2, 1,
			    text_len(text) + 3, (n - 1) / 2 + 1, 5, 0);
			if (once == 1)
				avail[sel] = 0;
			if (n - 1 == sel) {
				i = len;
				if (wrong == 0)
					done = 1;
			} else {
				if (snd > 0)
					play_sound(snd);
				pos = find_char(buf, (unsigned char)(sel + '0'));
				if (pos == -1 || anyorder == 0 && buf[i] - '0' != sel) {
					wrong = 1;
					if (abort == 1)
						i = len;
				}
			}
		}
		if (done == 0) {
			bits = events->delay[cur_event];
			swap_flags(bits_of(bits, 0, 8), bits_of(bits, 8, 8), wrong);
		}
	}
	win_pattern(active_window, 0);
	close_window(text_win, 0);
	win_ornament(bottom_win, 0);
}

void item_ev(void)
{
	int i, j, id, ok;

	ok = 1;
	id = events->msg[cur_event];
	for (i = 0; i < nparty; i++)
		for (j = 0; j < party[i].nitems; j++)
			if (party[i].items[j].id == id
			    && (party[i].items[j].flags & 1))
				ok = 0;
	swap_flags(events->delay[cur_event], events->arg[cur_event], ok);
	if (ok == 0)
		set_flag(bits_of(events->bits[cur_event], 0, 2));
}

void riddle_ev(void)
{
	int bits, msg;
	char answer[80], text[80];
	int ok, fl;

	bits = events->bits[cur_event];
	if (bits_of(bits, 11, 1) == 1
	    && (event_side = bits_of(bits, 9, 2)) != cur_facing)
		return;
	maze_show_text(events->msg[cur_event], 0);
	fl = bits_of(bits, 8, 1);
	msg = bits_of(bits, 0, 8) + events->msg[cur_event];
	win_hide(active_window);
	win_hide(bottom_win);
	text_win = open_window(0, 0x13, 0x28, 5, 0x14, -1, 0, 0);
	redraw_all();
	set_cursor(text_win, 2, 0);
	print_message(0x7f7, text_win, 1);
	maze_read_line(text_win, answer, 20, 6, 0);
	ok = 1;
	get_message(msg, text);
	while (msg_missing == 0) {
		if (text[0] == '$') {
			memmove(text, text + 1, text_len(text));	/* with the 0 */
			if (find_str(answer, text) != -1)
				ok = 0;
		} else if (strcmp(answer, text) == 0)
			ok = 0;
		msg++;
		get_message(msg, text);
	}
	swap_flags(events->delay[cur_event], events->arg[cur_event], ok);
	if (ok == 0)
		set_flag(fl + 1);
	close_window(text_win, 0);
	win_show(active_window);
	win_show(bottom_win);
}

void flag_ev(void)
{
	int v;

	v = get_bit(scen_hdr.killed, events->msg[cur_event]);
	swap_flags(events->delay[cur_event], events->arg[cur_event], v);
	set_flag(bits_of(events->bits[cur_event], 0, 2));
}

int clamp(int v, int lo, int hi)
{
	return lo > v ? lo : v > hi ? hi : v;
}

void banner(int msg)
{
	char text[80];

	win_hide(active_window);
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	get_message(msg, text);
	set_cursor(active_window, 10 - (text_len(text) + 1) / 2, 0);
	puts_font(active_window, text, 3);
	win_show(active_window);
	win_draw(active_window);
	play_sound(0);
	anim_pause(text_delay);
}

void fountain_ev(void)
{
	int i, j, who, bits, n, sides, amt, good, bad;

	if ((event_side = events->arg[cur_event]) != cur_facing)
		return;
	if (events->msg[cur_event] > 0)
		maze_show_text(events->msg[cur_event], 0);
	bits = events->bits[cur_event];
	n = events->delay[cur_event] / 16;
	sides = events->delay[cur_event] % 16;
	while ((who = maze_choose_member(0x7ff, 1)) != -1) {
		good = 0;
		bad = 0;
		if (party[who].status < 3) {
			amt = roll(mkdice(n, sides, n));
			for (i = 0; i < 16; i++) {
				if (bits_of(bits, i, 1) != 1)
					continue;
				if (i < 7)
					good = 1;
				if (i > 7 && i < 15)
					bad = 2;
				switch (i) {
				case 0:
					party[who].sp = clamp(party[who].sp + amt, 0, party[who].maxsp);
					break;
				case 1:
					for (j = 0; j < 6; j++)
						party[who].mana[j].cur = clamp(roll(mkdice(n, sides, n))
						    + party[who].mana[j].cur, 0, party[who].mana[j].max);
					break;
				case 2:
					party[who].hp = clamp(party[who].hp + amt, 0, party[who].maxhp);
					break;
				case 3:
					party[who].poison = 0;
					party[who].cond[5] = 0;
					break;
				case 4:
					party[who].cond[3] = 0;
					break;
				case 5:
					if (party[who].status == 2)
						party[who].status = 0;
					break;
				case 6:
					for (j = 1; j <= 9; j++)
						if (j == 1 || j == 2 || j == 4 || j == 8 || j == 9)
							party[who].cond[j] = 0;
					break;
				case 8:
					party[who].sp = clamp(party[who].sp - amt, 0, party[who].maxsp);
					if (party[who].sp <= 0)
						party[who].cond[2] += rnd(6) + 6;
					break;
				case 9:
					for (j = 0; j < 6; j++)
						party[who].mana[j].cur = clamp(party[who].mana[j].cur
						    - roll(mkdice(n, sides, n)), 0, party[who].mana[j].max);
					break;
				case 10:
					party[who].hp = clamp(party[who].hp - amt, 0, party[who].maxhp);
					if (party[who].hp <= 0) {
						party[who].status = 3;
						party[who].hp = 0;
						party[who].sp = 0;
						play_sound(party[who].sex + 8);
					}
					break;
				case 11:
					if (party[who].poison < n)
						party[who].poison = n;
					if (party[who].cond[5] < amt)
						party[who].cond[5] = amt;
					break;
				case 12:
					if (party[who].cond[3] < amt)
						party[who].cond[3] = amt;
					break;
				case 13:
					if (party[who].status < 2)
						party[who].status = 2;
					break;
				case 14:
					if (party[who].cond[2] < amt)
						party[who].cond[2] = amt;
					break;
				}
			}
		}
		draw_member(who);
		banner(good + bad + 0x800);
	}
	redraw_all();
}

void run_events(void)
{
	event_side = -1;
	text_shown = 0;
	while ((cur_event = find_event(cur_lx, cur_ly, cur_region, cur_event)) != -1) {
		ev_next = 1;
		switch (events->kind[cur_event]) {
		case 1:
			warp_ev();
			break;
		case 2:
			if (has_moved)
				spinner();
			break;
		case 3:
			fight_ev();
			break;
		case 4:
			encounter_ev();
			break;
		case 5:
			npc_ev();
			break;
		case 6:
			item_ev();
			break;
		case 7:
			wall_ev();
			break;
		case 8:
			if (events->msg[cur_event] > 0)
				maze_show_text(events->msg[cur_event], 0);
			else
				search();
			break;
		case 9:
			trap_ev();
			break;
		case 10:
			walls_ev();
			break;
		case 11:
			switch_ev();
			break;
		case 12:
			puzzle_ev();
			break;
		case 13:
			riddle_ev();
			break;
		case 14:
		case 15:
			break;
		case 16:
			msg_ev();
			break;
		case 17:
			ev17_none();
			break;
		case 18:
			ev18_none();
			break;
		case 19:
			break;
		case 20:
			break;
		case 21:
			door_ev();
			break;
		case 22:
			random_ev();
			break;
		case 23:
			feature_ev();
			break;
		case 24:
			flag_ev();
			break;
		case 25:
			fountain_ev();
			break;
		}
		if (game_state != 5)
			return;
		if (ev_next == 1)
			cur_event++;
	}
	if (text_shown == 1)
		redraw_all();
}

void open_wall(int ev)
{
	int nx, ny, z, x, y, cell;

	x = cur_lx;
	y = cur_ly;
	z = cur_region;
	nx = maze->ox[z] + x;
	ny = maze->oy[z] + y;
	cell = z * 64 + y * 8 + x;
	switch (cur_facing) {
	case 0:
		set_field(maze->north, cell, 2, 1);
		break;
	case 1:
		set_field(maze->east, cell, 2, 1);
		break;
	case 2:
		if (locate(&x, &y, &z, nx, ny - 1) == 0) {
			cell = z * 64 + y * 8 + x;
			set_field(maze->north, cell, 2, 1);
		}
		break;
	case 3:
		if (locate(&x, &y, &z, nx - 1, ny) == 0) {
			cell = z * 64 + y * 8 + x;
			set_field(maze->east, cell, 2, 1);
		}
		break;
	}
	set_door(nx, ny, 0, 0, 1);
	show_maze();
	play_sound(4);
	clear_bits(&events->bits[ev], cur_facing * 2 + 8);
}

int use_switch(int ev)
{
	int bits, fl, on;

	bits = events->bits[ev];
	if (bits_of(bits, 14, 1) == 1 && bits_of(bits, 12, 2) != cur_facing)
		return 0;
	fl = bits_of(bits, 0, 8);
	on = bits_of(bits, 10, 1);
	set_bit(event_bits[game_state_arg], fl, on);
	cur_event = ev;
	fl = bits_of(bits, 8, 2);
	set_flag(fl);
	cur_event = ev + 1;
	has_moved = 1;
	return 1;
}

void use_wall(void)
{
	int cell, ev, fail;

	cell = cur_region * 64 + cur_ly * 8 + cur_lx;
	if (get_field(maze->feature, cell, 4) == 5
	    && get_field(maze->facing, cell, 2) == cur_facing) {
		maze_prompt_msg(0x7fc);
		play_sound(4);
		anim_pause(2);
		fail = 0;
	} else {
		maze_prompt_msg(0x7fb);
		anim_pause(text_delay);
		fail = 1;
	}
	ev = events->first[cur_region];
	while ((ev = find_event(cur_lx, cur_ly, cur_region, ev)) != -1) {
		if (events->kind[ev] == 7
		    && bits_of(events->bits[ev], cur_facing * 2 + 8, 2) == 2) {
			open_wall(ev);
			return;
		}
		if (events->kind[ev] == 8 && use_switch(ev) == 1)
			return;
		ev++;
	}
	if (fail == 1) {
		maze_prompt_msg(0x7fd);
		play_sound(0);
		anim_pause(text_delay / 2);
	}
	win_pattern(active_window, 1);
}

void set_bits(int ev)
{
	int b;
	char *p;

	p = (char *)&events->bits[ev];
	b = cur_facing * 2;
	p[b / 8] &= ~(1 << b % 8);
	p[(b + 1) / 8] |= 1 << (b + 1) % 8;
}

/* Force it open, by strength (the name is wrong). */
int pick_lock(int who, int ev)
{
	int i, bits, chance, lvl, delay;
	struct window *win;
	char text[40];
	int result, target, got, locked, again;

	clear_click();
	win = open_window(0x14, 0x13, 0x14, 5, 0x14, -1, 0, 0);
	win_fill(win, 0x20, 1, 0);
	put_cell(win, 0, 0, 0x11);
	put_cell(win, 0x13, 0, 0x13);
	put_cell(win, 0, 1, 4);
	put_cell(win, 0x13, 1, 5);
	put_cell(win, 0, 2, 9);
	put_cell(win, 0x13, 2, 10);
	put_cell(win, 0, 3, 4);
	put_cell(win, 0x13, 3, 5);
	put_cell(win, 0, 4, 6);
	put_cell(win, 0x13, 4, 8);
	for (i = 1; i < 0x13; i++) {
		put_cell(win, i, 0, 0x12);
		put_cell(win, i, 2, 0xc);
		put_cell(win, i, 4, 7);
	}
	delay = events->delay[ev];
	bits = events->arg[ev];
	lvl = bits_of(bits, 0, 5);
	locked = 0;
	bits = events->bits[ev];
	if (bits_of(bits, cur_facing * 2, 2) == 2)
		locked = 1;
	get_message(0x840, text);
	set_cursor(active_window, 0x15, 0);
	puts_font(active_window, text, 3);
	target = 0x12 - ((unsigned char)party[who].stats[0] - lvl) + lvl;
	if (target < 1)
		target = 1;
	if (target > 0x12)
		target = 0x12;
	if (locked)
		target = 0x12;
	win_hide(win);
	set_cursor(win, 1, 3);
	for (i = 0; i < target; i++)
		win_putc(win, 'a', 0xc);
	win_show(win);
	again = 1;
	do {
		win_hide(win);
		chance = party[who].sp * 100 / party[who].maxsp
		    * (unsigned char)party[who].stats[0] / 100;
		if (chance <= 0 || rnd(50) == 0) {
			party[who].sp--;
			if (chance <= 0 || party[who].sp <= 0) {
				party[who].cond[2] = rnd(6) + 6;
				party[who].sp = 0;
				draw_member(who);
				close_window(win, 0);
				return locked + 1;
			}
			draw_member(who);
		}
		got = (rnd(chance) + rnd(chance) + rnd(chance) + rnd(chance)) / 4;
		if (got < 1)
			got = 1;
		if (got > 0x12)
			got = 0x12;
		set_cursor(win, 1, 1);
		for (i = 0; i < got; i++)
			win_putc(win, 'a', locked == 1 ? 4 : 6);
		clear_lines(win, win->cx, 1, 0x12, 1);
		win_show(win);
		win_draw(win);
		wait_gauge();
		if (key_ready(1) && read_key(1) == '\r')
			again = 0;
	} while (again == 1 && any_click() == 0);
	result = got >= target ? 0 : 1;
	if (locked)
		result = 2;
	if (result) {
		if (rnd(3) == 0)
			set_bits(ev);
	} else
		close_wall(ev);
	win_pattern(active_window, 1);
	get_message(result + 0x841, text);
	set_cursor(active_window, 20 - (text_len(text) + 1) / 2, 0);
	puts_font(active_window, text, 3);
	anim_pause(text_delay);
	close_window(win, 0);
	return result;
}

/* Pick the lock, by skill. */
int force_lock(int who, int ev)
{
	int i, bits, skill, lvl, delay;
	struct window *win;
	char text[40];
	int result;
	int vals[6];
	int n, locked, color, again;

	clear_click();
	win = open_window(0x14, 0x13, 0x14, 5, 0x14, -1, 0, 0);
	win_fill(win, 0x20, 1, 0);
	put_cell(win, 0, 0, 0x11);
	put_cell(win, 0x12, 0, 0x13);
	put_cell(win, 0, 1, 4);
	put_cell(win, 0x12, 1, 5);
	put_cell(win, 0, 2, 9);
	put_cell(win, 0x12, 2, 10);
	put_cell(win, 0, 3, 4);
	put_cell(win, 0x12, 3, 5);
	put_cell(win, 0, 4, 6);
	put_cell(win, 0x12, 4, 8);
	for (i = 1; i < 0x12; i++) {
		put_cell(win, i, 0, 0x12);
		put_cell(win, i, 2, 0xc);
		put_cell(win, i, 4, 7);
	}
	for (i = 3; i < 0x12; i += 3) {
		put_cell(win, i, 0, 0x22);
		put_cell(win, i, 1, 0xd);
		put_cell(win, i, 2, 0x10);
		put_cell(win, i, 3, 0xd);
		put_cell(win, i, 4, 0xb);
	}
	win_hide(win);
	for (i = 0; i < 5; i++) {
		set_cursor(win, 0x13, i);
		putc_font(win, 0x20, 3);
	}
	win_show(win);
	delay = events->delay[ev];
	bits = events->arg[ev];
	lvl = bits_of(bits, 0, 5);
	skill = party[who].level + party[who].skill[15];
	if (skill > 0x5f)
		skill = 0x5f;
	n = lvl / 3 + 1;
	if (n > 6)
		n = 6;
	locked = 0;
	bits = events->bits[ev];
	if (bits_of(bits, cur_facing * 2, 2) == 2) {
		tumblers[(cur_x + cur_y) % n] = 100;
		locked = 1;
	}
	get_message(0x83f, text);
	set_cursor(active_window, 0x15, 0);
	puts_font(active_window, text, 3);
	text[0] = 'c';
	text[1] = 'c';
	text[2] = 0;
	again = 1;
	do {
		result = 0;
		win_hide(win);
		for (i = 0; i < n; i++) {
			vals[i] = rnd(skill);
			set_cursor(win, i * 3 + 1, 3);
			print_int(win, vals[i], 2, 1);
			set_cursor(win, i * 3 + 1, 1);
			if (vals[i] > tumblers[i])
				color = 6;
			else {
				color = 0xc;
				result = locked + 1;
			}
			win_puts(win, text, color);
		}
		win_show(win);
		win_draw(win);
		wait_gauge();
		if (key_ready(1) && read_key(1) == '\r')
			again = 0;
	} while (again == 1 && any_click() == 0);
	if (result) {
		if (result == 1 && (party[who].klass == 3 || party[who].klass == 6
		    || party[who].klass == 13))
			skill_up(who, 0xf, 1);
		if (rnd(3) == 0)
			set_bits(ev);
	} else {
		close_wall(ev);
		if (party[who].klass == 3 || party[who].klass == 6
		    || party[who].klass == 13)
			skill_up(who, 0xf, 4);
	}
	win_pattern(active_window, 1);
	get_message(result + 0x841, text);
	set_cursor(active_window, 20 - (text_len(text) + 1) / 2, 0);
	puts_font(active_window, text, 3);
	anim_pause(text_delay);
	close_window(win, 0);
	return result;
}

void lock_menu(int ev)
{
	int i, who;
	struct window *win;
	int avail[10];
	int sel, bits, lvl, delay;

	delay = events->delay[ev];
	bits = events->arg[ev];
	lvl = bits_of(bits, 0, 5);
	for (i = 0; i < 6; i++)
		tumblers[i] = rnd(lvl * 5);
	for (i = 0; i <= 2; i++)
		avail[i] = 1;
	avail[3] = -1;
	win_hide(cmd_win);
	win = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	do {
		win_fill(win, 0x20, 3, 0);
		win_pattern(active_window, 0);
		win_ornament(active_window, 0);
		set_cursor(active_window, 3, 0);
		win_hide(active_window);
		print_message(0x7d2, active_window, 0x12);
		win_show(active_window);
		redraw_all();
		sel = maze_menu(win, 0x834, avail, 1, 1, 7, 1, 5, 0);
		switch (sel) {
		case 0:
			if ((who = maze_choose_member(0x83e, 1)) != -1 && can_act(who)
			    && pick_lock(who, ev) == 0)
				sel = 2;
			break;
		case 1:
			if ((who = maze_choose_member(0x83e, 1)) != -1 && can_act(who)
			    && force_lock(who, ev) == 0)
				sel = 2;
			break;
		}
	} while (sel != 2);
	close_window(win, 0);
	win_show(cmd_win);
	win_pattern(active_window, 0);
}

int fight_here(int ev)
{
	int bits;

	bits = events->bits[ev];
	if (bits_of(bits, 14, 1) == 1 && bits_of(bits, 12, 2) != cur_facing)
		return 0;
	if (bits_of(bits, 8, 1) == 0)
		return 0;
	cur_event = ev;
	loot_rec = events->arg[ev];
	game_state = 0x15;
	return 1;
}

void open_ev(void)
{
	int ev;

	ev = events->first[cur_region];
	while ((ev = find_event(cur_lx, cur_ly, cur_region, ev)) != -1) {
		if (events->kind[ev] == 3 && fight_here(ev) == 1)
			return;
		if (events->kind[ev] == 7
		    && (bits_of(events->bits[ev], cur_facing * 2, 2) == 1
		    || bits_of(events->bits[ev], cur_facing * 2, 2) == 2)) {
			lock_menu(ev);
			return;
		}
		ev++;
	}
}
