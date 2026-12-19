#include "game.h"

/* WMEXE: carries out a combat round (game_state 13 -> 14): spells, items,
   breath and the other actions, and the loop over the initiative count. */
int exec_main(void)
{
	if (game_state == 13)
		run_round();
	return 0;
}

void attack(struct member *m, int hand, int mode)
{
	strike(m, hand, mode);
}

void spend_sp(struct member *m, int n)
{
	m->sp -= n;
	if (m->sp < 0)
		m->sp = 0;
}

void exec_draw_member(int n, int hl)
{
	int status, x, y;
	struct window *win;
	int pic;
	int k, m;

	sync_member(n);
	win = n % 2 == 0 ? left_win : right_win;
	x = 0;
	y = n / 2 * 4;
	set_cursor(win, x, y);
	if (hl == 0)
		puts_font(win, party[n].name, 3);
	else
		win_puts(win, party[n].name, -4);
	for (k = text_len(party[n].name); k < 7; k++)
		putc_font(win, ' ', 3);
	pic = face_slot[n] * 9 + 0x48;
	for (k = 0; k < 3; k++) {
		set_cursor(win, x, y + k + 1);
		for (m = 0; m < 3; m++)
			putc_font(win, (unsigned char)(k * 3 + pic + m), 2);
	}
	status = status_icon[party[n].status];
	status = status == 0 && party[n].cond[2] > 0 ? 1 : status;
	status = status < 2 && party[n].cond[3] > 0 ? 2 : status;
	set_cursor(win, x + 3, y + 3);
	putc_font(win, (unsigned char)(status + 0x25), 1);
	status = -1;
	for (k = 0; k < 10; k++)
		if (party[n].cond[k] > 0 && cond_icon[k] > status)
			status = cond_icon[k];
	if (status != -1)
		putc_font(win, (unsigned char)(status + 0x25), 1);
	else
		putc_font(win, ' ', 3);
	set_cursor(win, x + 3, y + 2);
	for (k = 0; k < 2; k++)
		putc_font(win, (unsigned char)(party[n].klass * 2 + k + 0x3a), 1);
	set_cursor(win, x + 3, y + 1);
	for (k = 0; k < 2; k++) {
		if (party[n].equip[k] != 0xff &&
		    party[n].items[party[n].equip[k]].id > 0)
			putc_font(win, (unsigned char)(party[n].items[party[n].equip[k]].glyph + 1), 4);
		else
			putc_font(win, (unsigned char)(k + 0x25), 4);
	}
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

void exec_anim_step(void)
{
	int r, c;

	switch (draw_step) {
	case -3:
		show_rect(view_win);
		if (puff_sound == 1)
			play_sound(5);
		puff_sound = 0;
		anim_frame = (anim_frame + 1) % 2;
		puff_tick = (puff_tick + 1) % 3;
		break;
	case -2:
		draw_maze();
		for (r = 0; r < 12; r++)
			sprites[r]->key = 0xff;
		nsprites = 0;
		break;
	case -1:
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++) {
				exec_queue_monster(r, c);
				queue_puff(r, c);
			}
		break;
	default:
		draw_sprite(draw_step);
		break;
	}
	if (++draw_step == 12)
		draw_step = -3;
}

void exec_anim_cycle(void)
{
	draw_step = -2;
	do
		exec_anim_step();
	while (draw_step != -2);
}

void exec_pause(int n)
{
	has_paused = 1;
	flush_keys();
	n *= 10;
	while (n > 0) {
		if (any_click())
			return;
		if (key_ready(1) && read_key(1) == '\r')
			return;
		exec_anim_step();
		n--;
	}
}

void clear_msg(int row)
{
	clear_lines(msg_win, 0, row, 0x27, row);
	set_cursor(msg_win, 1, row);
	exec_pause(1);
}

int spell_base(int spell, int power)
{
	return spells[spell].lvl * 3 + power * 3 - 6;
}

void kill_member(int g, int i)
{
	int a, b;

	if (g != 0) {
		if (act_group == 0 && act_member >= 0 && act_member < nparty)
			party[act_member].kills += 1;
		if (mon_recs[g]->flags & 1)
			set_bit(scen_hdr.killed, mon_recs[g]->kill_bit, 1);
		if (groups[g]->m[i].pos != -1) {
			a = groups[g]->m[i].pos / 10;
			b = groups[g]->m[i].pos % 10;
			puff_tick = 0;
			puff_step[a][b] = 0;
			exec_anim_cycle();
			grid[a][b] = 0;
			mon_dx[a][b] = 0;
			mon_dy[a][b] = 0;
		}
	}
	groups[g]->m[i].pos = -1;
	groups[g]->m[i].status = 3;
	groups[g]->m[i].hp = 0;
	groups[g]->m[i].sp = 0;
	groups[g]->m[i].blink = 0;
	groups[g]->m[i].blink_at = 0;
	for (a = 0; a < 4; a++)
		groups[g]->m[i].init[a] = 0;
	if (g >= 1 && g <= 5)
		fight_exp += mon_recs[g]->exp;
}

void announce(int g, int i, int msg, int redraw, int snd)
{
	get_name(who_buf, g, i);
	get_message(msg, verb_buf);
	what_buf[0] = 0;
	if (say_lines == 2) {
		clear_lines(msg_win, 0, 2, 0x27, 4);
		clear_msg(2);
		center(who_buf, g == 0 ? 1 : 6, 2);
		center(verb_buf, 6, 3);
	} else {
		clear_msg(4);
		sentence(who_buf, verb_buf, what_buf, g == 0 ? 1 : 6, 6, 0);
	}
	if (redraw == 1 && g == 0) {
		if (snd > 0)
			play_sound(snd);
		exec_draw_member(i, 1);
	}
	exec_pause(msg_delay / 2);
}

int resist_cut(int g, int v, int res, int bonus)
{
	int n;

	n = v * (mon_recs[g]->resist[res] - bonus) / 100;
	if (n < 0)
		n = 0;
	if (n > v)
		n = v;
	return v - rnd(n + 1);
}

void inflict(int g, int i, int msg, int res, int st, int bonus, int unused1, int unused2, int unused3, int show)
{
	int snd;

	if (groups[g]->m[i].status >= st || groups[g]->m[i].away != 0)
		return;
	if (g == 0)
		memmove(mon_recs[0]->resist, party[i].resist, 14);
	snd = 0;
	if (res == 0 || rnd(100) > mon_recs[g]->resist[res] - bonus) {
		groups[g]->m[i].status = st;
		if (st >= 3) {
			kill_member(g, i);
			if (g == 0)
				snd = party[i].sex + 8;
		}
		announce(g, i, msg, 1, snd);
	} else if (show == 1)
		announce(g, i, 0xd8f, 0, 0);
}

void exec_afflict(int g, int i, int msg, int res, int c, int bonus, int n, int sides, int base, int unused1, int show)
{
	int v;

	if (groups[g]->m[i].status >= 2 || groups[g]->m[i].away != 0)
		return;
	if (g == 0)
		memmove(mon_recs[0]->resist, party[i].resist, 14);
	v = roll(mkdice(n, sides, base));
	v = resist_cut(g, v, res, bonus);
	if (v > 0 && rnd(100) > mon_recs[g]->resist[res] - bonus) {
		if (base == 255)
			groups[g]->m[i].cond[c] = 255;
		else if (groups[g]->m[i].cond[c] + v > 250)
			groups[g]->m[i].cond[c] = 250;
		else
			groups[g]->m[i].cond[c] += (unsigned char)v;
		if (c == 5)
			groups[g]->m[i].poison = base;
		announce(g, i, msg, 1, 0);
	} else if (show == 1)
		announce(g, i, 0xd8f, 0, 0);
}

int spell_damage(int g, int i, int n, int sides, int times, int res, int bonus)
{
	int v, k, j;

	say_lines = 4;
	if (groups[g]->m[i].status >= 3 || groups[g]->m[i].away != 0)
		return 0;
	v = 0;
	k = times;
	while (k > 0) {
		j = n;
		while (j > 0) {
			v = rnd(sides) + v + 1;
			j--;
		}
		k--;
	}
	if (g == 0)
		memmove(mon_recs[0]->resist, party[i].resist, 14);
	if (rnd(100) > mon_recs[g]->resist[res] - bonus)
		v = resist_cut(g, v, res, bonus);
	else
		v = 0;
	clear_lines(msg_win, 0, 2, 0x27, 4);
	set_cursor(msg_win, 1, 2);
	exec_pause(1);
	get_name(who_buf, g, i);
	center(who_buf, g == 0 ? 1 : 6, 2);
	if (v > 0) {
		say_msg(0xce6, 4, 3);
		exec_pause(2);
		int_text(v, who_buf);
		get_message(0xced, verb_buf);
		set_cursor(msg_win, 0, 4);
		what_buf[0] = 0;
		sentence(who_buf, verb_buf, what_buf, 5, 5, 0);
		groups[g]->m[i].hp -= v;
		if (groups[g]->m[i].hp <= 0) {
			exec_pause(msg_delay / 4);
			inflict(g, i, 0xd9e, 0, 3, 0, 6, 6, 0xd50, 0);
		} else {
			if (g == 0) {
				play_sound(2);
				exec_draw_member(i, 1);
			}
			exec_pause(msg_delay / 4);
		}
	} else
		say_msg(0xcee, 14, 3);
	exec_pause(msg_delay / 4);
	return v;
}

void exec_show_msg(int msg)
{
	clear_msg(2);
	say_msg(msg, 5, 2);
	exec_pause(msg_delay / 2);
}

int shield_cut(int g, int k, int v, int range)
{
	int s, n;

	s = groups[g]->wards[k];
	if (rnd(range) < s) {
		n = s * v / 100;
		while (n > 0) {
			v -= rnd(2);
			n--;
		}
	}
	if (v < 1)
		v = 1;
	return v;
}

int ward_cut(int g, int res, int v)
{
	switch (res) {
	case 1:
		v = shield_cut(g, 0, v, 10);
		break;
	case 3:
		v = shield_cut(g, 1, v, 10);
		break;
	case 5:
		v = shield_cut(g, 3, v, 10);
		break;
	}
	v = shield_cut(g, 4, v, 10);
	return v;
}

void exec_hurt(int g, int i, int n, int sides, int times, int res, int bonus)
{
	int k, cnt, num, start, n1, sides1;

	if (n > 0)
		n1 = ward_cut(g, res, n);
	else
		n1 = n;
	if (sides > 0)
		sides1 = ward_cut(g, res, sides);
	else
		sides1 = sides;
	if (n1 != n || sides1 != sides)
		exec_show_msg(0xc8d);
	if (i >= 0) {
		spell_damage(g, i, n1, sides1, times, res, bonus);
		if (g == 0)
			exec_draw_member(i, 0);
	} else {
		cnt = groups[g]->count;
		num = abs(i);
		if (num > cnt)
			num = cnt;
		start = rnd(cnt - num);
		for (k = start; k < start + num; k++) {
			spell_damage(g, k, n1, sides1, times, res, bonus);
			if (g == 0)
				exec_draw_member(k, 0);
		}
	}
}

void hex(int g, int i, int msg, int res, int c, int bonus, int mode, int n, int sides, int base, int u1, int u2)
{
	int k, cnt, num, start, n1, sides1;

	say_lines = 2;
	if (n > 0)
		n1 = ward_cut(g, res, n);
	else
		n1 = n;
	if (sides > 0)
		sides1 = ward_cut(g, res, sides);
	else
		sides1 = sides;
	if (n1 != n || sides1 != sides)
		exec_show_msg(0xc8d);
	if (i >= 0) {
		if (mode == 1)
			inflict(g, i, msg, res, c, bonus, u1, u2, 0xd4a, 1);
		else
			exec_afflict(g, i, msg, res, c, bonus, n1, sides1, base, 0xd4a, 1);
		if (g == 0)
			exec_draw_member(i, 0);
	} else {
		cnt = groups[g]->count;
		num = abs(i);
		if (num > cnt)
			num = cnt;
		start = rnd(cnt - num);
		for (k = start; k < start + num; k++) {
			if (mode == 1)
				inflict(g, k, msg, res, c, bonus, u1, u2, 0xd4a, 1);
			else
				exec_afflict(g, k, msg, res, c, bonus, n1, sides1, base, 0xd4a, 1);
			if (g == 0)
				exec_draw_member(k, 0);
		}
	}
}

void hurt_hex(int g, int i, int msg, int res, int times, int bonus, int n, int sides, int c, int mode, int n2, int sides2, int base, int u1, int u2)
{
	int k, cnt, num, start, n1, sides1, n3, sides3;

	say_lines = 4;
	if (n > 0)
		n1 = ward_cut(g, res, n);
	else
		n1 = n;
	if (sides > 0)
		sides1 = ward_cut(g, res, sides);
	else
		sides1 = sides;
	if (n2 > 0)
		n3 = ward_cut(g, res, n2);
	else
		n3 = n2;
	if (sides2 > 0)
		sides3 = ward_cut(g, res, sides2);
	else
		sides3 = sides2;
	if (n1 != n || sides1 != sides || n3 != n2 || sides3 != sides2)
		exec_show_msg(0xc8d);
	if (i >= 0) {
		if (spell_damage(g, i, n1, sides1, times, res, bonus) > 0) {
			if (mode == 1)
				inflict(g, i, msg, res, c, bonus, u1, u2, 0xd50, 0);
			else
				exec_afflict(g, i, msg, res, c, bonus, n3, sides3, base, 0xd50, 0);
		}
		if (g == 0)
			exec_draw_member(i, 0);
	} else {
		cnt = groups[g]->count;
		num = abs(i);
		if (num > cnt)
			num = cnt;
		start = rnd(cnt - num);
		for (k = start; k < start + num; k++) {
			if (spell_damage(g, k, n1, sides1, times, res, bonus) > 0) {
				if (mode == 1)
					inflict(g, k, msg, res, c, bonus, u1, u2, 0xd50, 0);
				else
					exec_afflict(g, k, msg, res, c, bonus, n3, sides3, base, 0xd50, 0);
			}
			if (g == 0)
				exec_draw_member(k, 0);
		}
	}
}

void hurt_all(int g, int n, int sides, int times, int res, int bonus)
{
	int k;

	if (g > 0 && g < 6)
		for (k = 1; k <= ngroups; k++)
			exec_hurt(k, -10, n, sides, times, res, bonus);
	else {
		exec_hurt(0, -10, n, sides, times, res, bonus);
		if (groups[6]->count > 0)
			exec_hurt(6, -10, n, sides, times, res, bonus);
	}
}

void hex_group(int g, int msg, int res, int c, int bonus, int mode, int n, int sides, int base, int u1, int u2)
{
	int k, lim, b;

	say_lines = 2;
	lim = 0;
	if (c == 3 && mode == 1) {
		if (res == 5 && groups[g]->wards[3] / 5 > n) {
			clear_msg(2);
			say_msg(0xc8c, 5, 2);
			exec_pause(msg_delay / 2);
			return;
		}
		if (res == 5)
			lim = 2;
		if (res == 11)
			lim = 3;
	}
	for (k = 0; k < groups[g]->count; k++) {
		b = bonus;
		if (lim > 0 && groups[g]->m[k].level > n * lim)
			b = -100;
		hex(g, k, msg, res, c, b, mode, n, sides, base, u1, u2);
	}
}

void hex_all(int g, int msg, int res, int c, int bonus, int mode, int n, int sides, int base, int u1, int u2)
{
	int k;

	say_lines = 2;
	if (g > 0 && g < 6)
		for (k = 1; k <= ngroups; k++)
			hex_group(k, msg, res, c, bonus, mode, n, sides, base, u1, u2);
	else {
		hex_group(0, msg, res, c, bonus, mode, n, sides, base, u1, u2);
		if (groups[6]->count > 0)
			hex_group(6, msg, res, c, bonus, mode, n, sides, base, u1, u2);
	}
}

void weaken(int g, int i, int bonus, int amt, int kind)
{
	int k, v, n, j, num, start, msg;

	j = groups[g]->count;
	num = abs(i);
	if (num > j)
		num = j;
	start = rnd(j - num);
	for (k = start; k < start + num; k++) {
		if (groups[g]->m[k].status < 3 && groups[g]->m[k].away == 0) {
			clear_lines(msg_win, 0, 2, 0x27, 4);
			set_cursor(msg_win, 1, 2);
			exec_pause(1);
			get_name(who_buf, g, k);
			center(who_buf, g == 0 ? 1 : 6, 2);
			n = resist_cut(g, amt, 3, bonus);
			if (n > 0 && rnd(100) > mon_recs[g]->resist[3] - bonus) {
				if (kind == 1) {
					groups[g]->m[k].dmg_mod = adjust((n - 1) / 2 + 1, groups[g]->m[k].dmg_mod, 1);
					groups[g]->m[k].hit_mod = adjust((n - 1) / 2 + 1, groups[g]->m[k].hit_mod, 0);
					v = groups[g]->m[k].level - n;
					if (v < 1)
						v = 1;
					groups[g]->m[k].level = v;
					msg = 0xda3;
				} else {
					groups[g]->m[k].speed_mod = adjust(n * 3, groups[g]->m[k].speed_mod, 1);
					for (j = 0; j < 4; j++)
						groups[g]->m[k].init[j] = groups[g]->m[k].init[j] / 2;
					if (groups[g]->m[k].speed_mod < 0) {
						j = abs(groups[g]->m[k].speed_mod) / 10;
						if (j > 3)
							j = 3;
						while (j > 0) {
							groups[g]->m[k].init[4 - j] = 0;
							j--;
						}
					}
					msg = 0xda6;
				}
				say_msg(msg, 5, 3);
				if (g == 0)
					exec_draw_member(k, 0);
				exec_pause(msg_delay / 2);
			} else {
				say_msg(0xd8f, 14, 3);
				exec_pause(msg_delay / 2);
			}
		}
	}
}

void chaos(int g, int i, int power, int bonus)
{
	int k, cnt, num, start;

	cnt = groups[g]->count;
	num = abs(i);
	if (num > cnt)
		num = cnt;
	start = rnd(cnt - num);
	for (k = start; k < start + num; k++) {
		if (rnd(100) > mon_recs[g]->resist[2] - bonus) {
			switch (rnd(10)) {
			case 0:
				spell_damage(g, k, 4, 7, power, 12, bonus);
				break;
			case 1:
				hex(g, k, 0xd94, 2, 4, bonus, 0, power * 2, 4, power, 0, 0);
				break;
			case 2:
				hex(g, k, 0xd92, 9, 2, bonus, 0, power, 2, 0, 0, 0);
				break;
			case 3:
				hex(g, k, 0xd93, 4, 3, bonus, 0, power * 2, 1, power, 0, 0);
				break;
			case 4:
				hex(g, k, 0xd98, 5, 8, bonus, 0, power, 4, power, 0, 0);
				break;
			case 5:
				hex(g, k, 0xda1, 11, 3, bonus - 25, 1, 0, 0, 0, 14, 6);
				break;
			case 6:
				spell_damage(g, k, power * 2, 4, power * 2, 0, bonus);
				break;
			case 7:
				hex(g, k, 0xd97, 10, 7, bonus, 0, power, 2, power, 0, 0);
				break;
			case 8:
				hex(g, k, 0xd9d, 11, 2, bonus - 25, 1, 0, 0, 0, 14, 6);
				break;
			case 9:
				spell_damage(g, k, 4, 7, power, 1, bonus);
				break;
			}
		} else if (groups[g]->m[k].status < 3 && groups[g]->m[k].away == 0) {
			clear_lines(msg_win, 0, 2, 0x27, 4);
			set_cursor(msg_win, 1, 2);
			exec_pause(1);
			get_name(who_buf, g, k);
			center(who_buf, g == 0 ? 1 : 6, 2);
			say_msg(0xd8f, 14, 3);
			exec_pause(msg_delay / 2);
		}
	}
}

void start_fx(int g, int i, int kind, int puff)
{
	int row;
	int c;

	if (backfired == 1)
		return;
	if (g == 0 || g == 6) {
		if (groups[act_group]->m[act_member].pos == -1)
			row = act_group == 1 ? 0 : 1;
		else
			row = groups[act_group]->m[act_member].pos / 10;
	} else {
		row = 1;
		for (c = 0; c < 5; c++)
			if (grid[0][c] == g)
				row = 0;
	}
	if (back_row == 0)
		row = 0;
	show_bolt(act_group, act_member, kind, row, g, i, puff);
}

void summon(int a, int b, int c, int d, int e, int f, int n)
{
	int i, g;
	int mon, cnt;

	exec_pause(msg_delay / 4);
	has_paused = 0;
	if (act_group == 0 || act_group == 6) {
		g = 6;
		if (groups[g]->count > 0) {
			say_msg(0xc91, 6, 2);
			return;
		}
	} else if (n > 0 && ngroups < 5) {
		ngroups++;
		g = ngroups;
	} else {
		say_msg(0xc91, 6, 2);
		return;
	}
	memset(groups[g], 0, sizeof(struct group));
	cnt = 0;
	do {
		cnt++;
		n--;
	} while (n > 0 && rnd(3) == 0 && cnt < 3);
	switch (n) {
	case 0:
		mon = a;
		break;
	case 1:
		mon = b;
		break;
	case 2:
		mon = c;
		break;
	case 3:
		mon = d;
		break;
	case 4:
		mon = e;
		break;
	case 5:
		mon = f;
		break;
	default:
		mon = a;
		break;
	}
	db_io(4, mon_recs[g], mon, 0);
	groups[g]->mon = mon;
	mon_recs[g]->num.n = cnt;
	mon_recs[g]->num.base = cnt - 1;
	groups[g]->count = roll(mon_recs[g]->num);
	if (groups[g]->count < 1)
		groups[g]->count = 1;
	if (groups[g]->count > 9)
		groups[g]->count = 9;
	for (i = 0; i < 6; i++)
		groups[g]->wards[i] = 0;
	for (i = 0; i < 4; i++)
		groups[g]->clouds[i] = 0;
	groups[g]->vague = 0;
	for (i = 0; i < groups[g]->count; i++) {
		groups[g]->m[i].level = mon_recs[g]->hp.n;
		groups[g]->m[i].maxhp = roll(mon_recs[g]->hp);
		groups[g]->m[i].hp = groups[g]->m[i].maxhp;
		groups[g]->m[i].maxsp = roll(mon_recs[g]->sp);
		groups[g]->m[i].sp = groups[g]->m[i].maxsp;
		groups[g]->m[i].pos = -1;
		groups[g]->m[i].action = 10;
		groups[g]->m[i].nact = 0;
		groups[g]->m[i].init[0] = 0;
	}
	int_text(groups[g]->count, who_buf);
	strcpy(verb_buf, mon_recs[g]->name[0][groups[g]->count == 1 ? 0 : 1]);
	get_message(groups[g]->count == 1 ? 0xc8f : 0xc90, what_buf);
	set_cursor(msg_win, 20 - (text_len(who_buf) + text_len(verb_buf) + text_len(what_buf) + 3) / 2, 2);
	sentence(who_buf, verb_buf, what_buf, 1, 6, 6);
}

void cast_spell(struct member *m, int spell, int power)
{
	int a, b, g, i, bonus;

	g = m->tgroup;
	i = m->tmember;
	has_paused = 0;
	/* patched: 0x941b-0x9452 by hand, it seems: the game leaves the level
	   difference out if g is 0xff (no target). This is the likely original, which
	   reads past the end of groups then; a game built to play has the fix in C. */
#ifndef PLAY
	bonus = spell_base(spell, power) + (m->level - groups[g]->m[i].level);
#else
	bonus = spell_base(spell, power);
	if (g != 0xff)
		bonus += m->level - groups[g]->m[i].level;
#endif
	switch (spell) {
	case 0:
		start_fx(g, i, 2, 1);
		exec_hurt(g, i, 1, 7, power, 1, bonus);
		break;
	case 1:
		start_fx(g, i, 3, 0);
		hex(g, 0 - (power + 1), 0xd94, 2, 4, bonus, 0, power, 2, power, 0, 0);
		break;
	case 2:
		start_fx(g, 0, 0, 1);
		exec_hurt(g, 0 - (power + 3), 2, 5, power, 1, bonus);
		break;
	case 3:
		groups[act_group]->wards[0] = adjust(power * 15, groups[act_group]->wards[0], 0);
		break;
	case 4:
		start_fx(g, 0, 0, 1);
		exec_hurt(g, 0 - (power + 4), 3, 3, power, 1, bonus);
		break;
	case 5:
		start_fx(g, 0, 2, 1);
		exec_hurt(g, 0 - (power + 3), 1, 10, power, 1, bonus);
		break;
	case 6:
		start_fx(g, 0, 2, 1);
		chaos(g, 0 - (power + 3), power, bonus);
		break;
	case 7:
		start_fx(g, 0, 0, 1);
		exec_hurt(g, -10, 2, 4, power, 1, bonus);
		a = groups[g]->clouds[0];
		if (a < power)
			a = power;
		groups[g]->clouds[0] = a + 1;
		groups[g]->cloud_init[0] = init_count + 1;
		break;
	case 8:
		start_fx(act_group == 0 ? 1 : 0, 0, 0, 1);
		hurt_all(act_group == 0 || act_group == 6 ? 1 : 0, 5, 5, power, 1, bonus);
		break;
	case 9:
		start_fx(g, i, 1, 1);
		exec_hurt(g, i, 1, 6, power, 3, bonus);
		break;
	case 11:
		start_fx(g, 0, 16, 0);
		hex(g, -10, 0xd91, 10, 1, bonus, 0, power, 3, power, 0, 0);
		break;
	case 12:
		start_fx(g, 0, 16, 0);
		weaken(g, 0 - (power + 3), bonus, power, 1);
		break;
	case 13:
		start_fx(g, 0, 16, 0);
		weaken(g, 0 - (power + 3), bonus, power, 0);
		break;
	case 14:
		for (a = 0; a < groups[act_group]->count; a++)
			if (groups[act_group]->m[a].status < 3)
				groups[act_group]->m[a].speed_mod = adjust(power * 2, groups[act_group]->m[a].speed_mod, 0);
		break;
	case 16:
		groups[act_group]->wards[1] = adjust(power * 15, groups[act_group]->wards[1], 0);
		break;
	case 17:
		start_fx(g, 0, 1, 1);
		exec_hurt(g, 0 - (power + 4), 3, 4, power, 3, bonus);
		break;
	case 18:
		start_fx(g, i, 16, 0);
		hex(g, i, 0xd93, 4, 3, bonus, 0, power * 2, 1, power, 0, 0);
		break;
	case 19:
		start_fx(g, i, 1, 1);
		exec_hurt(g, i, 3, 10, power, 3, bonus);
		break;
	case 20:
		start_fx(g, i, 3, 0);
		hurt_hex(g, i, 0xd95, 6, power, bonus, 1, 5, 5, 0, power * 10, 2, power, 0, 0);
		break;
	case 21:
		groups[act_group]->wards[2] = adjust(power * 15, groups[act_group]->wards[2], 0);
		break;
	case 22:
		start_fx(g, 0, 3, 1);
		hurt_hex(g, -3, 0xd98, 5, power, bonus, 1, 6, 8, 0, power, 4, power, 0, 0);
		break;
	case 23:
		groups[act_group]->wards[3] = adjust(power * 15, groups[act_group]->wards[3], 0);
		break;
	case 24:
		start_fx(g, 0, 16, 0);
		hex(g, 0 - (power + 3), 0xd90, 12, 0, bonus, 0, power, 2, 0, 0, 0);
		break;
	case 25:
		start_fx(g, 0, 3, 0);
		hurt_hex(g, -10, 0xd95, 6, power, bonus, 1, 4, 5, 0, power * 10, 2, power, 0, 0);
		a = groups[g]->clouds[1];
		if (a < power)
			a = power;
		groups[g]->clouds[1] = a + 1;
		groups[g]->cloud_init[1] = init_count + 1;
		break;
	case 27:
		start_fx(g, 0, 4, 0);
		exec_hurt(g, 0 - (power + 3), 1, 7, power, 5, bonus);
		break;
	case 28:
		clear_msg(3);
		say_msg(0xc98, 3, 3);
		exec_pause(msg_delay / 2);
		for (a = 0; a < 4; a++) {
			b = groups[act_group]->clouds[a] - power;
			if (b < 0)
				b = 0;
			groups[act_group]->clouds[a] = b;
		}
		if (groups[act_group]->wards[3] > 0) {
			b = groups[act_group]->wards[3] - power * 10;
			if (b < 0)
				b = 0;
			groups[act_group]->wards[3] = b;
			clear_msg(3);
			say_msg(b == 0 ? 0xc99 : 0xc9a, 3, 3);
		}
		break;
	case 29:
		start_fx(g, i, 3, 0);
		if (rnd(100) < power * 5)
			hex(g, i, 0xda1, 6, 3, bonus, 1, 0, 0, 0, 14, 6);
		else
			hurt_hex(g, i, 0xd95, 6, power, bonus, 3, 5, 5, 0, power * 10, 4, power * 10, 0, 0);
		break;
	case 31:
		start_fx(g, 0, 3, 0);
		hurt_hex(g, -10, 0xd98, 5, power, bonus, 2, 3, 8, 0, power, 4, power, 0, 0);
		a = groups[g]->clouds[2];
		if (a < power)
			a = power;
		groups[g]->clouds[2] = a + 1;
		groups[g]->cloud_init[2] = init_count + 1;
		break;
	case 32:
		start_fx(g, 0, 3, 1);
		hurt_hex(g, 0 - (power + 3), 0xd98, 5, power, bonus, 1, 6, 8, 0, power, 4, power, 0, 0);
		break;
	case 33:
		start_fx(g, 0, 4, 0);
		hex_all(act_group == 0 || act_group == 6 ? 1 : 0, 0xda2, 5, 3, bonus, 1, power, power, power, 14, 6);
		break;
	case 34:
		start_fx(act_group == 0 ? 1 : 0, 0, 4, 0);
		hurt_all(act_group == 0 || act_group == 6 ? 1 : 0, 4, 4, power, 5, bonus);
		break;
	case 35:
		start_fx(g, i, 3, 1);
		exec_hurt(g, i, 1, 7, power, 8, bonus);
		break;
	case 36:
		start_fx(g, i, 3, 0);
		hex(g, -3, 0xd9f, 8, 9, bonus, 0, power, 2, power, 0, 0);
		break;
	case 37:
		groups[g]->m[i].ac_mod = adjust(power, groups[g]->m[i].ac_mod, 1);
		break;
	case 40:
		start_fx(g, 0, 15, 0);
		exec_hurt(g, 0 - (power + 3), 2, 4, power, 7, bonus);
		break;
	case 42:
		start_fx(g, i, 2, 0);
		hex(g, i, 0xda0, 4, 3, bonus, 0, power * 2, 1, power, 0, 0);
		break;
	case 43:
		start_fx(g, 0, 3, 1);
		exec_hurt(g, -10, 1, 6, power, 8, bonus);
		a = groups[g]->clouds[3];
		if (a < power)
			a = power;
		groups[g]->clouds[3] = a + 1;
		groups[g]->cloud_init[3] = init_count + 1;
		break;
	case 44:
		start_fx(g, i, 4, 1);
		b = resist_cut(g, power, 0, bonus);
		for (a = 0; a < groups[g]->count; a++)
			groups[g]->m[a].ac_mod = adjust(b, groups[g]->m[a].ac_mod, 0);
		break;
	case 45:
		if (act_group == 0 || act_group == 6)
			summon(0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, power);
		else
			switch (game_state_arg) {
			case 10:
				summon(0xd6, 0xd6, 0xd6, 0xd6, 0xd6, 0xd6, power);
				break;
			case 11:
				summon(0xd6, 0xd6, 0xd7, 0xd7, 0xd8, 0xd8, power);
				break;
			case 12:
				summon(0xd6, 0xd6, 0xd6, 0xd7, 0xd7, 0xd9, power);
				break;
			default:
				summon(0, 0, 0, 0, 0, 0, 0);
				break;
			}
		break;
	case 47:
		start_fx(g, i, 16, 1);
		hurt_hex(g, i, 0xd97, 10, power, bonus, 1, 7, 7, 0, power, 1, power, 0, 0);
		break;
	case 48:
		start_fx(g, 0, 16, 0);
		hex(g, 0 - (power + 3), 0xd92, 9, 2, bonus, 0, power, 2, 0, 0, 0);
		break;
	case 49:
		b = (power - 1) / 2 + 1;
		for (a = 0; a < groups[act_group]->count; a++) {
			groups[act_group]->m[a].ac_mod = adjust(b, groups[act_group]->m[a].ac_mod, 1);
			groups[act_group]->m[a].hit_mod = adjust(b, groups[act_group]->m[a].hit_mod, 1);
		}
		break;
	case 50:
		start_fx(g, i, 16, 0);
		hex(g, i, 0xda8, 9, 3, bonus, 0, power * 2, 1, power, 0, 0);
		break;
	case 54:
		for (a = 1; a <= ngroups; a++)
			if (rnd(100) < power * 10 + 80 - game_state_arg * 5)
				groups[a]->vague = 0;
		break;
	case 55:
		start_fx(g, i, 16, 0);
		hex(g, 0 - (power + 3), 0xda4, 9, 3, bonus, 0, power, 2, 0, 0, 0);
		break;
	case 58:
		start_fx(g, 0, 16, 1);
		hurt_hex(g, 0 - (power + 3), 0xd97, 10, power, bonus, 1, 7, 7, 0, power * 2, 2, power, 0, 0);
		break;
	case 59:
		if (act_group == 0 || act_group == 6)
			summon(0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, power);
		else
			switch (game_state_arg) {
			case 9:
				summon(0xda, 0xda, 0xdb, 0xdb, 0xdb, 0xde, power);
				break;
			case 10:
				summon(0xdb, 0xdb, 0xdb, 0xde, 0xde, 0xdf, power);
				break;
			case 11:
				summon(0xd6, 0xd6, 0xd2, 0xd8, 0xd2, 0xd8, power);
				break;
			case 12:
				summon(0xdb, 0xdb, 0xdb, 0xde, 0xde, 0xdf, power);
				break;
			default:
				summon(0, 0, 0, 0, 0, 0, 0);
				break;
			}
		break;
	case 61:
		start_fx(g, i, 16, 0);
		hex(g, i, 0xd9a, 11, 3, bonus - 35, 1, 0, 0, 0, 14, 6);
		break;
	case 63:
		start_fx(g, 0, 16, 1);
		hurt_all(act_group == 0 || act_group == 6 ? 1 : 0, 4, 4, power, 10, bonus);
		break;
	case 65:
		start_fx(g, i, 15, 0);
		exec_hurt(g, i, 1, 8, power, 12, bonus);
		break;
	case 66:
		start_fx(g, 0, 2, 1);
		exec_hurt(g, 0 - (power + 1), 1, 7, power, 12, bonus);
		break;
	case 67:
		start_fx(g, 0, 2, 1);
		if (mon_recs[g]->type != 0x14)
			bonus = -100;
		else
			bonus += (m->level - groups[g]->m[i].level) * 3;
		hex(g, 0 - power, 0xda5, 11, 3, bonus, 1, 0, 0, 0, 14, 6);
		break;
	case 69:
		if (groups[act_group]->m[act_member].blink == 0)
			groups[act_group]->m[act_member].blink_at = rnd(init_count / 2) + init_count / 2;
		groups[act_group]->m[act_member].blink = groups[act_group]->m[act_member].blink + power * 3;
		break;
	case 71:
		if (act_group == 0 || act_group == 6) {
			if (rnd(2) == 0)
				summon(0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, power);
			else
				summon(0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, power);
		} else if (groups[act_group]->mon == 0x96 || groups[act_group]->mon == 0x99)
			summon(0xd3, 0xd3, 0xd3, 0xd3, 0xd3, 0xd3, 1);
		else
			switch (game_state_arg) {
			case 9:
				summon(0xc8, 0xcf, 0xca, 0xd0, 0xcb, 0xd1, power);
				break;
			case 10:
				summon(0xc9, 0xc9, 0xd0, 0xd0, 0xd0, 0xd0, power);
				break;
			case 11:
				summon(0xca, 0xca, 0xd0, 0xcb, 0xcb, 0xd2, power);
				break;
			case 12:
				summon(0xce, 0xce, 0xd0, 0xd0, 0xd1, 0xd1, power);
				break;
			default:
				summon(0, 0, 0, 0, 0, 0, 0);
				break;
			}
		break;
	case 72:
		groups[g]->wards[5] = adjust(power * 2, groups[g]->wards[5], 0);
		break;
	case 75:
		start_fx(g, 0, 2, 1);
		if (mon_recs[g]->type != 0x15)
			bonus = -100;
		else
			bonus += (m->level - groups[g]->m[i].level) * 3;
		hex(g, 0 - power, 0xda9, 11, 3, bonus, 1, 0, 0, 0, 14, 6);
		break;
	case 76:
		start_fx(g, 0, 4, 0);
		hurt_all(act_group == 0 || act_group == 6 ? 1 : 0, 4, 4, power, 11, bonus);
		break;
	case 78:
		start_fx(g, 0, 16, 0);
		hex_all(act_group == 0 || act_group == 6 ? 1 : 0, 0xd9e, 11, 3, bonus, 1, power, power, power, 14, 6);
		break;
	case 79:
		start_fx(g, i, 4, 0);
		if ((mon_recs[g]->type != 0x16 || hit_ghosts == 0) && mon_recs[g]->type != 0x14
		    && mon_recs[g]->type != 0x15)
			bonus = -100;
		b = groups[g]->m[i].hp * 8 / groups[g]->m[i].maxhp;
		if (b < 2)
			b = 2;
		exec_hurt(g, i, 1, b, power, 0, bonus);
		break;
	case 10:
		a = roll(mkdice(power * 2, 8, power));
		groups[g]->m[i].sp += a;
		if (groups[g]->m[i].sp > groups[g]->m[i].maxsp)
			groups[g]->m[i].sp = groups[g]->m[i].maxsp;
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 15:
		a = groups[g]->m[i].cond[3] - power * 25;
		if (a < 0)
			a = 0;
		groups[g]->m[i].cond[3] = a;
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 26:
		a = groups[g]->m[i].poison - power;
		if (a <= 0) {
			a = 0;
			groups[g]->m[i].cond[5] = 0;
		}
		groups[g]->m[i].poison = a;
		a = groups[g]->m[i].cond[5] - power * 5;
		if (a <= 0) {
			a = 0;
			groups[g]->m[i].poison = 0;
		}
		groups[g]->m[i].cond[5] = a;
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 57:
		a = groups[g]->m[i].cond[7] - power * 25;
		if (a < 0)
			a = 0;
		groups[g]->m[i].cond[7] = a;
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 51:
		for (b = 1; b <= 9; b++)
			if (b == 1 || b == 2 || b == 4 || b == 8 || b == 9) {
				a = groups[g]->m[i].cond[b] - power * 2;
				if (a < 0)
					a = 0;
				groups[g]->m[i].cond[b] = a;
			}
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 74:
		start_fx(g, 0, 4, 0);
		a = spell_damage(g, i, power * 4, 4, power * 4, 11, bonus);
		if (g == 0)
			exec_draw_member(i, 0);
		g = act_group;
		i = act_member;
		power = a / 7;
		/* and heal the caster */
	case 64:
		a = roll(mkdice(power, 7, power));
		groups[g]->m[i].hp += a;
		if (groups[g]->m[i].hp > groups[g]->m[i].maxhp)
			groups[g]->m[i].hp = groups[g]->m[i].maxhp;
		if (g == 0)
			exec_draw_member(i, 0);
		break;
	case 80:
		a = roll(mkdice(power, 8, power));
		groups[act_group]->m[act_member].sp += a;
		if (groups[act_group]->m[act_member].sp > groups[act_group]->m[act_member].maxsp)
			groups[act_group]->m[act_member].sp = groups[act_group]->m[act_member].maxsp;
		a = roll(mkdice(power, 2, 0));
		groups[act_group]->m[act_member].hp += a;
		if (groups[act_group]->m[act_member].hp > groups[act_group]->m[act_member].maxhp)
			groups[act_group]->m[act_member].hp = groups[act_group]->m[act_member].maxhp;
		if (act_group == 0)
			exec_draw_member(act_member, 0);
		break;
	case 81:
		if (act_group == 0)
			for (a = 0; a < 6; a++) {
				b = roll(mkdice(power, 10, 0));
				party[act_member].mana[a].cur += b;
				if (party[act_member].mana[a].cur > party[act_member].mana[a].max)
					party[act_member].mana[a].cur = party[act_member].mana[a].max;
			}
		break;
	case 53:
		effects[DETECT].time += power * 50;
		effects[DETECT].power = adjust(power * 5 + 70, effects[DETECT].power, 0);
		break;
	case 68:
		effects[ARMORPLATE].time += power * 35;
		effects[ARMORPLATE].power = adjust((power - 1) / 2 + 1, effects[ARMORPLATE].power, 0);
		break;
	case 41:
		effects[BLADE].time += power * 50;
		effects[BLADE].power = adjust((power - 1) / 2 + 1, effects[BLADE].power, 0);
		break;
	case 30:
		effects[LEVITATE].time += power * 5;
		break;
	case 38:
		effects[DIRECTION].time += power * 100;
		break;
	case 70:
		groups[act_group]->wards[4] = adjust(power * 10, groups[act_group]->wards[4], 0);
		if (act_group == 0) {
			effects[SCREEN].time += power * 50;
			effects[SCREEN].power = adjust(power * 10, effects[SCREEN].power, 0);
		}
		break;
	}
	if (has_paused == 0)
		exec_pause(msg_delay / 2);
}

int do_cast(struct member *m)
{
	int power, spell, g, i, voice, chance;

	groups[0]->count = nparty;
	g = m->tgroup;
	i = m->tmember;
	power = m->arg[0] / 256;
	spell = m->arg[0] % 256;
	get_name(who_buf, act_group, act_member);
	get_message(0xcec, verb_buf);
	get_message(spell + 0xfa0, what_buf);
	sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14,
	    school_colors[spells[spell].school]);
	backfired = 0;
	fizzled = 0;
	if (rnd(groups[act_group]->wards[5] + m->level + 1) < groups[act_group]->wards[5])
		fizzled = 1;
	if (act_group == 0) {
		if (party[act_member].klass == 5 || party[act_member].klass == 4
		    || party[act_member].klass == 13)
			chance = party[act_member].skill[0x19] / 3 + 90 - spells[spell].lvl * power;
		else {
			chance = party[act_member].skill[13] / 3 + 90 - spells[spell].lvl * power;
			skill_up(act_member, 13, 2);
		}
		if (rnd(100) > chance) {
			if (scen_hdr.difficulty != 1 && rnd(36) > party[act_member].stats[7] + 18) {
				fizzled = 0;
				backfired = 1;
			} else
				fizzled = 1;
		}
	} else {
		chance = groups[act_group]->m[act_member].level * 3 + 88 - spells[spell].lvl * power;
		if (rnd(100) > chance) {
			if (scen_hdr.difficulty != 2 && rnd(7) == 0) {
				fizzled = 0;
				backfired = 1;
			} else
				fizzled = 1;
		}
	}
	voice = 1;
	if (act_group == 0) {
		if (party[act_member].klass == 5 || party[act_member].klass == 4
		    || party[act_member].klass == 13)
			voice = 0;
	} else if (mon_recs[act_group]->type == 5 || mon_recs[act_group]->type == 4
	    || mon_recs[act_group]->type == 13)
		voice = 0;
	if (backfired == 1 && (spells[spell].flags & 2) == 0) {
		backfired = 0;
		fizzled = 1;
	}
	if (fizzled == 1 && (spells[spell].flags & 1) == 0)
		fizzled = 0;
	if (voice == 1 && m->cond[0] > 0) {
		exec_pause(2);
		say_msg(0xc80, 3, 2);
		exec_pause(msg_delay / 2);
	} else if (fizzled == 1) {
		exec_pause(2);
		say_msg(0xc81, 5, 2);
		exec_pause(msg_delay / 2);
	} else {
		if (backfired == 1) {
			exec_pause(2);
			say_msg(0xc82, 4, 2);
			exec_pause(msg_delay / 2);
			m->tgroup = act_group;
			m->tmember = act_member;
		}
		cast_spell(m, spell, power);
	}
	if (act_group == 0)
		party[act_member].mana[spells[spell].school].cur -= spells[spell].cost * power;
	return rnd(power) + spells[spell].lvl + power;
}

void do_item(struct member *m)
{
	int power, spell, k, g, i, chance, skill;
	struct itemrec rec;

	g = m->tgroup;
	i = m->tmember;
	get_name(who_buf, act_group, act_member);
	power = 0;
	spell = 0;
	skill = -1;
	if (act_group == 0) {
		k = m->arg[0];
		db_io(1, &rec, party[act_member].items[k].id, 0);
		strcpy(what_buf, rec.name);
		if (rec.spell != 0) {
			power = rec.spell / 256;
			spell = rec.spell % 256;
			switch (rec.kind) {
			case 12:
				get_message(0xcf1, verb_buf);
				break;
			case 13:
				get_message(0xcf2, verb_buf);
				skill = 0x18;
				break;
			case 16:
				get_message(0xcf3, verb_buf);
				break;
			default:
				if (spell >= 0x50)
					get_message(0xcf6, verb_buf);
				else if (power == 0) {
					if (party[act_member].klass == 6) {
						power = party[act_member].skill[12] / 15 + 2 - spells[spell].lvl;
						skill_up(act_member, 12, 1);
						if (power < 0)
							power = 0;
						if (power > 6)
							power = 6;
					}
					if (power == 0)
						get_message(0xce9, verb_buf);
					else
						get_message(0xce8, verb_buf);
				} else {
					get_message(0xcf0, verb_buf);
					skill = 0x16;
				}
				break;
			}
			exec_use_charge(k);
		} else if (rec.kind == 2 || rec.kind == 4)
			get_message(0xcf5, verb_buf);
		else
			get_message(0xcf4, verb_buf);
		if (rec.use == 7) {
			hit_ghosts = 1;
			skill = -1;
			get_message(0xcf0, verb_buf);
		}
		sentence(who_buf, verb_buf, what_buf, 1, 14, 11);
	} else
		;
	if (power != 0) {
		backfired = 0;
		fizzled = 0;
		chance = rnd(spells[spell].lvl * 10 + power * 5) - 10;
		if (act_group == 0) {
			if (skill != -1) {
				skill_up(act_member, skill, 3);
				if (party[act_member].skill[skill] < chance) {
					if (scen_hdr.difficulty != 1 && rnd(36) > party[act_member].stats[7] + 18)
						backfired = 1;
					else
						fizzled = 1;
				}
			}
		} else if (groups[act_group]->m[act_member].level * 5 - 2 < chance) {
			if (scen_hdr.difficulty != 2 && rnd(7) == 0)
				backfired = 1;
			else
				fizzled = 1;
		}
		if (backfired == 1 && (spells[spell].flags & 2) == 0) {
			backfired = 0;
			fizzled = 1;
		}
		if (fizzled == 1 && (spells[spell].flags & 1) == 0)
			fizzled = 0;
		if (fizzled == 1) {
			exec_pause(2);
			say_msg(0xc81, 5, 2);
			exec_pause(msg_delay / 2);
		} else {
			if (backfired == 1) {
				exec_pause(2);
				say_msg(0xc82, 4, 2);
				exec_pause(msg_delay / 2);
				m->tgroup = act_group;
				m->tmember = act_member;
			}
			cast_spell(m, spell, power);
		}
	} else
		exec_pause(msg_delay / 2);
}

int say_action(int msg1, int msg2, int color, int silent)
{
	get_name(who_buf, act_group, act_member);
	get_message(msg1, verb_buf);
	what_buf[0] = 0;
	if (msg2 >= 0)
		get_message(msg2, what_buf);
	sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, color, color);
	if (silent == 1) {
		exec_pause(2);
		say_msg(0xc80, 3, 2);
		exec_pause(msg_delay / 2);
		return 1;
	}
	if (act_group != 0 && mon_recs[1]->music > 0 && mon_recs[1]->music != 6
	    && mon_recs[act_group]->music == mon_recs[1]->music)
		bolt_sound = 14;
	return 0;
}

int breathe(struct member *m)
{
	int g, i, n, bonus, k, lim, cost;

	has_paused = 0;
	g = m->tgroup;
	i = m->tmember;
	lim = 25;
	n = 1;
	for (k = 0; k < 6; k++) {
		if (m->hp > lim)
			n++;
		lim *= 2;
	}
	n = (int)(n * m->sp / m->maxsp) + 1;
	if (n < 1)
		n = 1;
	if (n > 6)
		n = 6;
	bonus = n * 4;
	cost = 0;
	switch (m->arg[0]) {
	case 1:
		say_action(0xd0c, 0xe74, 12, 0);
		start_fx(g, 0, 0, 1);
		exec_hurt(g, 0 - n, 2, 5, n, 1, bonus);
		cost = rnd(4) + m->maxsp / 6;
		break;
	case 2:
		say_action(0xd0d, 0xe79, 9, 0);
		start_fx(g, 0, 9, 0);
		exec_hurt(g, 0 - n, 2, 5, n, 7, bonus);
		cost = rnd(2) + m->maxsp / 20;
		break;
	case 3:
		say_action(0xd0c, 0xe75, 2, 0);
		start_fx(g, 0, 1, 1);
		exec_hurt(g, 0 - n, 3, 4, n, 3, bonus);
		cost = rnd(4) + m->maxsp / 6;
		break;
	case 8:
		say_action(0xd0c, 0xe7a, 6, 0);
		start_fx(g, 0, 3, 1);
		exec_hurt(g, 0 - n, 1, 7, n, 8, bonus);
		cost = rnd(6) + m->maxsp / 4;
		break;
	case 10:
		if (say_action(0xd11, -1, 6, m->cond[0] > 0 ? 1 : 0) == 0) {
			start_fx(g, 0, 16, 0);
			exec_hurt(g, 0 - (n + 1), 2, 4, n, 10, bonus);
		}
		cost = rnd(4) + m->maxsp / 10;
		break;
	case 12:
		if (say_action(0xd12, -1, 5, m->cond[0] > 0 ? 1 : 0) == 0) {
			start_fx(g, 0, 16, 0);
			hurt_hex(g, 0 - (n + 1), 0xd97, 10, n, bonus, 1, 4, 7, 0, n * 10, 2, n * 10, 0, 0);
		}
		cost = rnd(4) + m->maxsp / 10;
		break;
	case 4:
		say_action(0xd0d, 0xe76, 15, 0);
		start_fx(g, 0, 16, 0);
		hex(g, 0 - n, 0xd93, 4, 3, bonus, 0, n * 2, 1, n, 0, 0);
		cost = rnd(4) + m->maxsp / 10;
		break;
	case 5:
		say_action(0xd0e, 0xe77, 14, 0);
		start_fx(g, 0, 3, 0);
		hurt_hex(g, 0 - (n + 1), 0xd98, 5, n, bonus, 1, 6, 8, 0, n, 4, n, 0, 0);
		cost = rnd(4) + m->maxsp / 6;
		break;
	case 6:
		say_action(0xd0c, 0xe78, 11, 0);
		start_fx(g, 0, 3, 0);
		hurt_hex(g, 0 - n, 0xd95, 6, n, bonus, 1, 5, 5, 0, n * 10, 2, n, 0, 0);
		cost = rnd(3) + m->maxsp / 8;
		break;
	case 7:
		say_action(0xd0f, -1, 5, 0);
		start_fx(g, 0, 16, 0);
		hex(g, i, 0xdaa, 13, 6, 15, 0, 5, 5, 5, 5, 5);
		cost = rnd(2) + m->maxsp / 20;
		break;
	case 9:
		say_action(0xd10, 0xe7b, 7, 0);
		start_fx(g, 0, 16, 0);
		hex(g, 0 - (n + 1), 0xd92, 9, 2, bonus, 0, n, 2, n, 0, 0);
		cost = rnd(3) + m->maxsp / 10;
		break;
	case 11:
		if (say_action(0xd13, -1, 3, m->cond[0] > 0 ? 1 : 0) == 0) {
			start_fx(g, 0, 16, 0);
			hex(g, -10, 0xd91, 10, 1, bonus, 0, n, 1, n, 0, 0);
		}
		cost = rnd(3) + m->maxsp / 8;
		break;
	}
	if (has_paused == 0)
		exec_pause(msg_delay / 2);
	return cost;
}

void run_away(void)
{
	get_name(who_buf, act_group, act_member);
	get_message(0xcef, verb_buf);
	what_buf[0] = 0;
	sentence(who_buf, verb_buf, what_buf, 1, 15, 0);
	exec_pause(msg_delay / 2);
}

void hide(struct member *m)
{
	int k, n, chance;

	if (act_group == 0) {
		chance = party[act_member].level + party[act_member].skill[0x10] + 50;
		for (k = 1; k <= ngroups; k++)
			chance -= groups[k]->count + mon_recs[k]->hp.n + mon_recs[k]->stats[1];
	} else {
		chance = m->level * 5 + 50;
		n = nparty > 3 ? 3 : nparty;
		for (k = 0; k < n; k++)
			chance -= party[k].level + party[k].stats[1];
	}
	get_name(who_buf, act_group, act_member);
	get_message(0xdbb, verb_buf);
	what_buf[0] = 0;
	sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14, 0);
	exec_pause(msg_delay / 4);
	if (rnd(100) < chance) {
		m->away = 1;
		skill_up(act_member, 0x10, 1);
		say_msg(0xdc0, 6, 2);
	} else
		say_msg(0xdc1, 6, 2);
	exec_pause(msg_delay / 4);
}

void slip_off(struct member *m)
{
	int k, chance;

	chance = m->level + 90;
	for (k = 1; k <= ngroups; k++)
		chance = chance - mon_recs[k]->hp.n * groups[k]->count
		    - (mon_recs[k]->stats[3] - mon_recs[act_group]->stats[3]) * 2;
	if (no_escape == 1)
		chance = 0;
	get_name(who_buf, act_group, act_member);
	get_message(0xdbd, verb_buf);
	what_buf[0] = 0;
	sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14, 0);
	exec_pause(msg_delay / 4);
	if (rnd(100) < chance) {
		m->away = 2;
		say_msg(0xdc2, 6, 2);
	} else
		say_msg(0xdc3, 6, 2);
	exec_pause(msg_delay / 4);
}

void swap_members(int a, int b)
{
	int t;

	swap_bytes(&party[b], &party[a], sizeof(struct pc));
	swap_bytes(&groups[0]->m[b], &groups[0]->m[a], sizeof(struct member));
	t = roster_id[b];
	roster_id[b] = roster_id[a];
	roster_id[a] = t;
	t = face_slot[b];
	face_slot[b] = face_slot[a];
	face_slot[a] = t;
	exec_draw_member(a, 0);
	exec_draw_member(b, 0);
	exec_pause(3);
}

void move_member(int a, int b)
{
	int step, side, c;

	if (a == b)
		return;
	if (a % 2 == b % 2)
		side = 0;
	else if (b % 2 == 0)
		side = 1;
	else
		side = -1;
	get_name(who_buf, act_group, act_member);
	if (a > b) {
		get_message(0xdb9, verb_buf);
		step = -2;
	} else {
		get_message(0xdba, verb_buf);
		step = 2;
	}
	what_buf[0] = 0;
	sentence(who_buf, verb_buf, what_buf, 1, 14, 0);
	exec_pause(3);
	while (b + side != a) {
		c = a + step;
		swap_members(a, c);
		a += step;
	}
	if (side != 0)
		swap_members(b + side, b);
	exec_pause(msg_delay / 2);
}

int near_member(int n)
{
	int k, a;

	a = n > 0 ? n - 1 : n;
	for (k = 0; k < 2; k++) {
		if (groups[0]->m[a].status < 3 && groups[0]->m[a].away == 0)
			return a;
		a = n < nparty - 1 ? n + 1 : n;
	}
	return n;
}

int near_monster(int g, int i)
{
	int row, c, k;

	for (row = 0; row < 2; row++)
		for (c = 0; c < 5; c++)
			if (grid[row][reach_cols[act_member % 6][c]] == g)
				for (k = 0; k < groups[g]->count; k++)
					if (row * 10 + reach_cols[act_member % 6][c] == groups[g]->m[k].pos)
						return k;
	for (k = 0; k < groups[g]->count; k++)
		if (groups[g]->m[k].status < 3)
			return k;
	return i;
}

void act(void)
{
	struct member *m;
	int msg, berserk, leave, h, mode, a, b;

	mon_recs[0]->flags = 0;
	bolt_sound = 6;
	backfired = 0;
	fizzled = 0;
	m = &groups[act_group]->m[act_member];
	if (m->status >= 2 || m->cond[3] > 0 || m->cond[2] > 0)
		return;
	win_wipe(msg_win, 1);
	msg = 0;
	berserk = 0;
	leave = 0;
	if (msg == 0 && m->cond[1] > 0 && rnd(100) > 80 && m->action != 7)
		msg = 0xc89;
	if (msg == 0 && m->cond[7] > 0 && rnd(100) > 40) {
		msg = rnd(3) + 0xc85;
		if (rnd(100) > 80) {
			msg = 0xc88;
			berserk = 1;
		}
	}
	if (msg == 0 && m->cond[6] > 0) {
		msg = 0xc8a;
		if (rnd(100) > 25)
			berserk = 1;
	}
	if (msg == 0 && m->cond[4] > 0 && rnd(100) > 80) {
		msg = 0xc84;
		berserk = 0;
	}
	if (msg == 0 && m->cond[8] > 0 && rnd(100) > 75) {
		msg = 0xc83;
		berserk = 0;
	}
	if ((mon_recs[act_group]->flags & 4) && groups[m->tgroup]->m[m->tmember].cond[6] > 0) {
		msg = 0xc92;
		if (groups[act_group]->mon == 0x97) {
			m->away = 3;
			m->blink = 1;
			leave = 2;
		} else
			leave = 1;
	}
	if (msg > 0) {
		exec_pause(2);
		get_name(who_buf, act_group, act_member);
		get_message(msg, verb_buf);
		what_buf[0] = 0;
		sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14, 0);
		if (leave > 0) {
			if (groups[act_group]->m[act_member].pos != -1) {
				a = groups[act_group]->m[act_member].pos / 10;
				b = groups[act_group]->m[act_member].pos % 10;
				puff_tick = 0;
				puff_step[a][b] = 1;
				exec_anim_cycle();
				grid[a][b] = 0;
				mon_dx[a][b] = 0;
				mon_dy[a][b] = 0;
			}
			groups[act_group]->m[act_member].pos = -1;
			if (leave == 1) {
				groups[act_group]->m[act_member].status = 3;
				groups[act_group]->m[act_member].hp = 0;
			}
			for (a = 0; a < 4; a++)
				groups[act_group]->m[act_member].init[a] = 0;
			exec_pause(msg_delay);
			return;
		}
		exec_pause(msg_delay / 2);
		if (berserk == 0) {
			m->cond[2]++;
			return;
		}
		/* attack one of its own group with whatever it can */
		m->action = 0;
		m->nact = 0;
		m->arg[1] = -1;
		m->arg[0] = 0xff;
		if (act_group == 0) {
			for (msg = 7; msg >= 0; msg--)
				if (get_bit(&party[act_member].slots[0].ways, msg) == 1)
					m->arg[0] = msg;
		} else
			for (msg = 7; msg >= 0; msg--)
				if (get_bit(&mon_recs[act_group]->att[0].ways, msg) == 1)
					m->arg[0] = msg;
		if (m->arg[0] == 0xff)
			m->arg[0] = 8;
		m->hand[0] = 0;
		m->tgroup = act_group;
		m->tmember = rnd(groups[act_group]->count);
		win_wipe(msg_win, 1);
		exec_pause(2);
		get_name(who_buf, act_group, act_member);
		get_message(0xc8b, verb_buf);
		what_buf[0] = 0;
		sentence(who_buf, verb_buf, what_buf, act_group == 0 ? 1 : 6, 14, 0);
		play_sound(0);
		exec_pause(msg_delay / 2);
		win_wipe(msg_win, 1);
	}
	if (m->tgroup < 7 && (groups[m->tgroup]->m[m->tmember].status >= 3 || groups[m->tgroup]->m[m->tmember].away != 0)) {
		if (m->tgroup == 0)
			m->tmember = near_member(m->tmember);
		else
			m->tmember = near_monster(m->tgroup, m->tmember);
	}
	if (berserk == 1 && m->tmember == act_member) {
		m->cond[2]++;
		return;
	}
	/* group 0's monster record stands for the party member involved */
	if (act_group == 0) {
		mon_recs[0]->stats[0] = party[act_member].stats[0];
		mon_recs[0]->stats[1] = party[act_member].stats[1];
		mon_recs[0]->stats[2] = party[act_member].stats[4];
		mon_recs[0]->stats[3] = party[act_member].stats[5];
		memmove(mon_recs[0]->resist, party[act_member].resist, 14);
		memmove(mon_recs[0]->ac, party[act_member].ac, 8);
		mon_recs[0]->ac[0] = mon_recs[0]->ac[0] + mon_recs[0]->ac[1] + mon_recs[0]->ac[2];
		mon_recs[0]->init = party[act_member].init;
		mon_recs[0]->attacks = party[act_member].attacks;
		mon_recs[0]->swings = party[act_member].swings;
		mon_recs[0]->sex = party[act_member].sex;
		mon_recs[0]->type = party[act_member].klass;
	} else if (m->tgroup == 0) {
		mon_recs[0]->stats[0] = party[m->tmember].stats[0];
		mon_recs[0]->stats[1] = party[m->tmember].stats[1];
		mon_recs[0]->stats[2] = party[m->tmember].stats[4];
		mon_recs[0]->stats[3] = party[m->tmember].stats[5];
		memmove(mon_recs[0]->resist, party[m->tmember].resist, 14);
		memmove(mon_recs[0]->ac, party[m->tmember].ac, 8);
		for (msg = 0; msg < 8; msg++)
			if (msg != 1 && msg != 2)
				mon_recs[0]->ac[msg] = mon_recs[0]->ac[msg] + mon_recs[0]->ac[1]
				    + mon_recs[0]->ac[2];
		mon_recs[0]->init = party[m->tmember].init;
		mon_recs[0]->attacks = party[m->tmember].attacks;
		mon_recs[0]->swings = party[m->tmember].swings;
		mon_recs[0]->sex = party[m->tmember].sex;
		mon_recs[0]->type = party[m->tmember].klass;
	}
	switch (m->action) {
	case 0:
		if (groups[m->tgroup]->m[m->tmember].status < 3 && groups[m->tgroup]->m[m->tmember].away == 0) {
			h = m->hand[m->nact % 2];
			if (act_group == 0 && party[act_member].equip[h] == 0xff)
				h = 0;
			mode = m->arg[m->nact % 2];
			exec_pause(2);
			attack(m, h, mode);
			if (mode == 3 || mode == 6)
				spend_sp(m, rnd(4) + 3);
			else
				spend_sp(m, rnd(3) + 2);
		}
		break;
	case 3:
		exec_pause(2);
		spend_sp(m, do_cast(m));
		break;
	case 8:
		exec_pause(2);
		spend_sp(m, breathe(m));
		break;
	case 1:
		if (m->arg[0] == 3) {
			msg = m->maxsp * 5 / 100;
			m->sp += rnd(msg) + 1;
			if (m->sp > m->maxsp)
				m->sp = m->maxsp;
		}
		break;
	case 2:
		exec_pause(2);
		run_away();
		spend_sp(m, rnd(4) + 3);
		exec_anim_cycle();
		win_wipe(msg_win, 0);
		game_state = 17;
		next_state = 13;
		cur_member = act_member;
		return;
	case 4:
		exec_pause(2);
		do_item(m);
		spend_sp(m, rnd(3) + 1);
		break;
	case 5:
		exec_pause(2);
		move_member(act_member, m->arg[0]);
		spend_sp(m, rnd(4) + 3);
		break;
	case 6:
		exec_pause(2);
		hide(m);
		spend_sp(m, rnd(3) + 1);
		break;
	case 7:
		exec_pause(2);
		slip_off(m);
		spend_sp(m, rnd(5) + 5);
		break;
	}
	if (act_group == 0)
		exec_draw_member(act_member, 0);
}

void clear_fx(void)
{
	int i, j;

	for (i = 0; i < 2; i++)
		for (j = 0; j < 5; j++)
			puff_step[i][j] = -1;
}

void say_cloud(int msg, int color)
{
	say_msg(msg, color, 0);
	if (act_group != 0 && act_group != 6) {
		puff_tick = 0;
		puff_step[act_group < 3 ? 0 : 1][0] = 1;
		exec_anim_cycle();
	}
	exec_pause(msg_delay / 4);
}

void run_round(void)
{
	struct member *m;
	int k, v;

	clear_fx();
	redraw_all();
	for (init_count = 100; init_count > 0; init_count--)
		for (act_group = 0; act_group < 7; act_group++) {
			for (act_member = 0; act_member < groups[act_group]->count; act_member++) {
				m = &groups[act_group]->m[act_member];
				if (m->blink > 0 && m->blink_at == init_count) {
					if (m->away == 0) {
						if (m->init[m->nact] != init_count) {
							m->away = 3;
							win_wipe(msg_win, 1);
							exec_pause(2);
							say_action(0xdbe, -1, 6, 0);
							exec_pause(msg_delay / 2);
						}
						v = init_count - rnd(10) - 5;
						if (v < 1)
							v = 1;
						m->blink_at = v;
					} else if (m->away == 3) {
						m->away = 0;
						m->blink_at = 0;
						win_wipe(msg_win, 1);
						exec_pause(2);
						say_action(0xdbf, -1, 6, 0);
						exec_pause(msg_delay / 2);
					}
				}
				if (m->init[m->nact] == init_count) {
					if (m->blink > 0 && m->away == 3) {
						m->away = 0;
						m->blink_at = 0;
						win_wipe(msg_win, 1);
						exec_pause(2);
						say_action(0xdbf, -1, 6, 0);
						exec_pause(msg_delay / 2);
					}
					act();
					m->nact++;
					if (game_state != 13)
						return;
				} else if (m->init[m->nact] == 0)
					m->nact++;
				if (m->nact > 3)
					m->nact = 3;
			}
			if (groups[act_group]->count > 0)
				for (k = 0; k < 4; k++) {
					v = groups[act_group]->clouds[k];
					if (groups[act_group]->cloud_init[k] == init_count && v > 0) {
						win_wipe(msg_win, 1);
						exec_pause(2);
						switch (k) {
						case 0:
							say_cloud(0xc94, 4);
							exec_hurt(act_group, -10, 2, 4, v, 1, v * 5 + 25);
							break;
						case 1:
							say_cloud(0xc95, 3);
							hurt_hex(act_group, -10, 0xd95, 6, v, v * 5 + 25, 1, 4, 5, 0,
							    v * 10, 2, v, 0, 0);
							break;
						case 2:
							say_cloud(0xc96, 6);
							hurt_hex(act_group, -10, 0xd98, 5, v, v * 5 + 25, 2, 3, 8, 0,
							    v, 4, v, 0, 0);
							break;
						case 3:
							say_cloud(0xc97, 6);
							exec_hurt(act_group, -10, 1, 6, v, 8, v * 5 + 25);
							break;
						}
					}
				}
		}
	exec_pause(8);
	game_state = 14;
}
