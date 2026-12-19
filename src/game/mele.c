#include "game.h"

/* WMELE overlay: combat */
int mele_main(void)
{
	say_approach = 0;
	npc_fight = 0;
	no_advance = 0;
	if (game_state == 10)
		combat_start();
	if (game_state == 14)
		round_end();
	if (game_state == 11)
		approach();
	return 0;
}

void mele_anim_delay(int n)
{
	flush_keys();
	n *= 10;
	while (n > 0) {
		if (any_click())
			return;
		if (key_ready(1) && read_key(1) == '\r')
			return;
		mele_anim_step();
		n--;
	}
}

void clear_groups(void)
{
	int i;

	get_message(0xf3c, fight_keys);
	memset(grid, 0, sizeof grid);
	for (i = 0; i < 7; i++)
		memset(groups[i], 0, sizeof(struct group));
	for (i = 0; i < 7; i++)
		groups[i]->count = 0;
	ngroups = 0;
	fight_over = 0;
	draw_step = -2;
}

int pic_slot(int mon)
{
	int i, j, found, w, ok, free;

	w = 0;
	switch (mon) {
	case 9: case 13: case 27: case 28: case 32:
	case 34: case 45: case 47: case 50: case 54:
		w = 1;
		break;
	}
	found = -1;
	for (i = 4; i < 7 - w; i++) {
		ok = 1;
		for (j = 0; j <= w; j++)
			if (slot_pic[i + j] != mon || slot_busy[i + j] != 1)
				ok = 0;
		if (ok == 1)
			return i;
		free = 1;
		for (j = 0; j <= w; j++)
			if (slot_busy[i + j] != 0)
				free = 0;
		if (free == 1)
			found = i;
	}
	if (found != -1) {
		slot_pic[found] = 0xff;
		load_pic(mon, found);
	}
	return found;
}

void roll_group(int mon, int g)
{
	int i, chance;

	ngroups++;
	db_io(4, mon_recs[g], mon, 0);
	groups[g]->mon = mon;
	groups[g]->slot = pic_slot(mon_recs[g]->pic);
	if (g == 1) {
		if (mon_recs[g]->music > 0)
			load_music(mon_recs[g]->music);
		else
			cur_music = -1;
	}
	switch (scen_hdr.difficulty) {
	case 1:
		if (mon_recs[g]->num.base > 0)
			mon_recs[g]->num.base--;
		break;
	case 2:
		mon_recs[g]->num.base++;
		break;
	}
	groups[g]->count = roll(mon_recs[g]->num);
	if (groups[g]->count < 1)
		groups[g]->count = 1;
	if (groups[g]->count > 9)
		groups[g]->count = 9;
	groups[g]->vague = 1;
	for (i = 0; i < 6; i++)
		groups[g]->wards[i] = 0;
	for (i = 0; i < 4; i++)
		groups[g]->clouds[i] = 0;
	if (scen_hdr.difficulty == 2)
		mon_recs[g]->hp.n++;
	for (i = 0; i < groups[g]->count; i++) {
		groups[g]->m[i].level = mon_recs[g]->hp.n;
		groups[g]->m[i].maxhp = roll(mon_recs[g]->hp);
		groups[g]->m[i].hp = groups[g]->m[i].maxhp;
		groups[g]->m[i].maxsp = roll(mon_recs[g]->sp);
		groups[g]->m[i].sp = groups[g]->m[i].maxsp;
		groups[g]->m[i].pos = 0xff;
		switch (scen_hdr.difficulty) {
		case 1:
			groups[g]->m[i].ac_mod = 2;
			groups[g]->m[i].hit_mod = 2;
			groups[g]->m[i].speed_mod = -5;
			break;
		case 2:
			groups[g]->m[i].ac_mod = -2;
			groups[g]->m[i].hit_mod = -2;
			groups[g]->m[i].speed_mod = 5;
			break;
		}
	}
	i = (game_state_arg + 1) / 2 + 1;
	if (in_lair > 0)
		i++;
	i = i < 5 ? i : 5;
	chance = scen_hdr.difficulty == 1 ? 150 : scen_hdr.difficulty == 2 ? 75 : 100;
	if (g < i) {
		i = 0;
		mon = -1;
		do {
			if (mon_recs[g]->ally_pct[i] > 0
			    && rnd(chance) < mon_recs[g]->ally_pct[i])
				mon = mon_recs[g]->ally[i];
			i++;
		} while (i < 2 && mon == -1);
		if (mon != -1)
			roll_group(mon, g + 1);
	}
}

void party_group(void)
{
	int i, g;

	g = 0;
	groups[g]->count = nparty;
	for (i = 0; i < 6; i++)
		groups[g]->wards[i] = 0;
	if (effects[SCREEN].time > 0)
		groups[g]->wards[4] = effects[SCREEN].power;
	for (i = 0; i < 4; i++)
		groups[g]->clouds[i] = 0;
	for (i = 0; i < nparty; i++) {
		groups[g]->m[i].level = party[i].level;
		groups[g]->m[i].maxhp = party[i].maxhp;
		groups[g]->m[i].hp = party[i].hp;
		groups[g]->m[i].maxsp = party[i].maxsp;
		groups[g]->m[i].sp = party[i].sp;
		groups[g]->m[i].status = party[i].status;
		memmove(groups[g]->m[i].cond, party[i].cond, 10);
		groups[g]->m[i].poison = party[i].poison;
		groups[g]->m[i].pos = 0xff;
	}
}

void mele_pick_frames(int g, int row)
{
	int a, b;
	int s, j;

	s = groups[g]->slot;
	for (j = 0; j < picslots[s].nparts; j++) {
		if (picslots[s].fixed > 0 && picslots[s].fixed != 0xff
		    && slot_pic[s] != 0x2e && slot_pic[s] != 0x24) {
			a = picslots[s].fixed / 25;
			b = picslots[s].fixed % 25;
			if (slot_pic[s] == 0x36 && j == 0) {
				a = 0;
				b = 0;
			}
		} else {
			a = rnd(picslots[s].nanims[j]) + picslots[s].anim[j];
			b = rnd(cel_count(s, a)) + picslots[s].cel[a];
		}
		anim_state[row][j].anim = a;
		anim_state[row][j].cel = b;
		anim_state[row][j].ticks = rnd(picslots[s].cels[b].range) + picslots[s].cels[b].base;
	}
}

void close_ranks(int g)
{
	int i, pos, row, col, nrow, ncol;

	for (i = 0; i < groups[g]->count; i++) {
		if ((pos = groups[g]->m[i].pos) == -1)
			continue;
		row = pos / 10;
		col = pos % 10;
		grid[row][col] = 0;
		mon_dx[row][col] = 0;
		mon_dy[row][col] = 0;
		groups[g]->m[i].pos = 0xff;
		nrow = step_to[row][col] / 10;
		ncol = step_to[row][col] % 10;
		if (row == 1 && col == 0) {
			nrow = 1;
			ncol = rnd(2) + 1;
			if (grid[nrow][ncol] != 0)
				ncol = ncol % 2 + 1;
		}
		if (step_to[row][col] != -1 && grid[nrow][ncol] == 0) {
			grid[nrow][ncol] = g;
			groups[g]->m[i].pos = nrow * 10 + ncol;
			if (nrow == 0)
				mele_pick_frames(g, ncol);
		}
	}
	mele_anim_cycle();
	mele_anim_delay(4);
}

int damage(int g, int i, int a, int b)
{
	int t;
	struct member *m;
	int d, j, dead, row, col;

	m = &groups[g]->m[i];
	dead = 0;
	if (m->cond[2] > 0) {
		t = m->maxsp * 5 / 100;
		m->sp += rnd(t) + 1;
		if (m->sp > m->maxsp)
			m->sp = m->maxsp;
	}
	if (m->sp <= 0) {
		m->sp = 0;
		m->cond[2] = rnd(6) + 6;
	}
	d = a - b - m->poison;
	m->hp += d;
	if (m->hp > m->maxhp)
		m->hp = m->maxhp;
	if (m->hp <= 0) {
		m->hp = 0;
		m->sp = 0;
		m->status = 3;
		dead = 1;
		if (g != 0) {
			if (m->pos != -1) {
				row = m->pos / 10;
				col = m->pos % 10;
				mon_dx[row][col] = 0;
				mon_dy[row][col] = 0;
				grid[row][col] = 0;
				m->pos = 0xff;
			}
			if (mon_recs[g]->flags & 1)
				set_bit(scen_hdr.killed, mon_recs[g]->kill_bit, 1);
		}
	}
	for (j = 0; j < 10; j++)
		if (m->cond[j] > 0 && m->cond[j] != 0xff)
			m->cond[j]--;
	if (m->cond[5] == 0)
		m->poison = 0;
	j = m->speed_mod;
	m->speed_mod = j < 0 ? j + 1 : j > 0 ? j - 1 : j;
	if (m->blink > 0)
		m->blink--;
	if (m->away == 3)
		m->away = 0;
	return dead;
}

void drop_dead(int g)
{
	int n, i;

	n = 0;
	for (i = 0; i < groups[g]->count; i++) {
		if (groups[g]->m[i].status < 3)
			if (damage(g, i, mon_recs[g]->regen, 0) == 1)
				;
		if (groups[g]->m[i].status < 3) {
			groups[g]->m[n] = groups[g]->m[i];
			n++;
		}
	}
	groups[g]->count = n;
}

void spot_check(void)
{
	int g, i, r;

	for (g = 1; g <= ngroups; g++)
		for (i = 0; i < nparty; i++) {
			r = rnd(100);
			if (groups[g]->vague == 1
			    && (party[i].skill[23] - game_state_arg * 3 > r
				|| party[i].stats[1] > r)) {
				groups[g]->vague = 0;
				skill_up(i, 23, 0);
			}
		}
}

void reload_pics(void)
{
	int g, i;

	for (i = 0; i < 3; i++)
		slot_busy[i + 4] = 0;
	for (g = 1; g <= ngroups; g++)
		groups[g]->slot = pic_slot(mon_recs[g]->pic);
	if (mon_recs[1]->music > 0 && mon_recs[1]->music != cur_music)
		load_music(mon_recs[1]->music);
}

void tidy_groups(void)
{
	int g, i, n;

	n = 0;
	for (g = 1; g <= ngroups; g++) {
		drop_dead(g);
		if (groups[g]->count > 0) {
			n++;
			if (n != g) {
				*groups[n] = *groups[g];
				*mon_recs[n] = *mon_recs[g];
				close_ranks(n);
				groups[g]->count = 0;
			} else
				for (i = 0; i < groups[n]->count; i++) {
					if (groups[n]->m[i].pos == 11 && grid[0][3] == 0) {
						grid[1][1] = 0;
						grid[0][3] = n;
						groups[n]->m[i].pos = 3;
						mele_pick_frames(n, 3);
					}
					if (groups[n]->m[i].pos == 12 && grid[0][4] == 0) {
						grid[1][2] = 0;
						grid[0][4] = n;
						groups[n]->m[i].pos = 4;
						mele_pick_frames(n, 4);
					}
				}
		}
	}
	ngroups = n;
	if (ngroups == 0) {
		if (next_state != 8)
			next_state = 15;
		fight_over = 1;
	}
	reload_pics();
	spot_check();
}

void advance(void)
{
	int g, i, row, col, j, sum, power[7];

	win_hide(active_window);
	win_hide(bottom_win);
	for (g = 1; g <= ngroups; g++) {
		power[g] = 0;
		for (i = 0; i < groups[g]->count; i++) {
			if (groups[g]->m[i].status == 0 && groups[g]->m[i].cond[2] == 0
			    && groups[g]->m[i].cond[3] == 0) {
				sum = 0;
				for (j = 0; j < 10; j++)
					if (groups[g]->m[i].cond[j] > 0)
						sum += groups[g]->m[i].hp / 4;
				if (groups[g]->m[i].hp > sum)
					power[g] += groups[g]->m[i].hp - sum;
			}
		}
		if (mon_recs[g]->cast_pct > 0)
			power[g] /= mon_recs[g]->cast_pct / 10 + 1;
		if (mon_recs[g]->breath_pct > 0)
			power[g] = power[g] * mon_recs[g]->breath_pct / 100 + power[g];
		if (mon_recs[g]->power_pct > 0)
			power[g] = power[g] * mon_recs[g]->power_pct / 100 + power[g];
		if (picslots[groups[g]->slot].fixed != 0)
			power[g] = 0;
	}
	for (g = ngroups; g >= 2; g--) {
		sum = rnd(power[g]);
		if (sum > rnd(power[g - 1])) {
			win_wipe(msg_win, 0);
			redraw_all();
			mele_anim_delay(1);
			strcpy(name_buf, mon_recs[g]->name[0][0] + ((groups[g]->count == 1 ? 0 : 1) * 16
			    + groups[g]->vague * 32));
			get_message(groups[g]->count == 1 ? 0xdb6 : 0xdb7, text_buf);
			set_cursor(msg_win, 20 - (text_len(name_buf) + text_len(text_buf) + 1) / 2, 0);
			win_puts(msg_win, name_buf, 6);
			win_puts(msg_win, text_buf, 14);
			play_sound(0);
			for (i = 0; i < groups[g - 1]->count; i++)
				if (groups[g - 1]->m[i].pos != -1) {
					row = groups[g - 1]->m[i].pos / 10;
					col = groups[g - 1]->m[i].pos % 10;
					sliding[row][col] = 1;
				}
			slide_monsters(1);
			for (i = 0; i < groups[g - 1]->count; i++)
				if (groups[g - 1]->m[i].pos != -1) {
					row = groups[g - 1]->m[i].pos / 10;
					col = groups[g - 1]->m[i].pos % 10;
					grid[row][col] = 0;
					groups[g - 1]->m[i].pos = 0xff;
				}
			mele_anim_cycle();
			row = power[g];
			power[g] = power[g - 1];
			power[g - 1] = row;
			swap_bytes(groups[g], groups[g - 1], sizeof(struct group));
			swap_bytes(mon_recs[g], mon_recs[g - 1], 0xde);
			reload_pics();
			close_ranks(g - 1);
			deploy();
			slide_monsters(0);
		}
	}
}

void party_tick(void)
{
	int i, j;
	int t, flag;

	for (i = 0; i < nparty; i++) {
		if (groups[0]->m[i].status < 3) {
			if (damage(0, i, party[i].heal, party[i].drain) == 1) {
				mele_draw_member(i);
				play_sound(party[i].sex + 8);
				set_cursor(i % 2 == 0 ? left_win : right_win, 0, i / 2 * 4);
				win_puts(i % 2 == 0 ? left_win : right_win, party[i].name, -4);
			}
		}
	}
	for (i = 0; i < nparty; i++)
		sync_member(i);
	for (i = 0; i < nparty - 1; i++)
		for (j = i + 1; j < nparty; j++)
			if (party[i].status > party[j].status) {
				swap_bytes(&party[i], &party[j], sizeof(struct pc));
				swap_bytes(&groups[0]->m[i], &groups[0]->m[j], sizeof(struct member));
				t = roster_id[i];
				roster_id[i] = roster_id[j];
				roster_id[j] = t;
				t = face_slot[i];
				face_slot[i] = face_slot[j];
				face_slot[j] = t;
			}
	j = 0;
	flag = 0;
	for (i = 0; i < nparty; i++) {
		if (party[i].status >= 2)
			j++;
		if (groups[0]->m[i].away == 2)
			flag = 1;
	}
	if (j == nparty) {
		next_state = 8;
		fight_over = 1;
	} else if (flag > 0) {
		next_state = 0x17;
		fight_over = 1;
	}
}

void mele_gauge(struct window *win, int x, int y, int cur, int max, int base)
{
	int n;
	unsigned char g[3];

	n = (int)(cur * 100 / max / 10) + 1;
	if (n > 10)
		n = 10;
	if (cur == 0)
		n = 0;
	g[0] = base + 9;
	g[1] = base + 4;
	g[2] = base;
	if (n <= 3)
		g[2] = base + n;
	else {
		g[2] = base + 3;
		n -= 3;
		if (n <= 4)
			g[1] = base + n + 4;
		else {
			g[1] = base + 8;
			n -= 4;
			g[0] = base + n + 9;
		}
	}
	set_cursor(win, x, y);
	putc_font(win, g[0], 1);
	set_cursor(win, x, y + 1);
	putc_font(win, g[1], 1);
	set_cursor(win, x, y + 2);
	putc_font(win, g[2], 1);
}

void mele_draw_member(int n)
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
	puts_font(win, party[n].name, 3);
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
	mele_gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	mele_gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

void encounter(void)
{
	fight_exp = 0;
	if (fight_mon == 0x80 || fight_mon == 0x97 || fight_mon == 0x99)
		no_escape = 1;
	clear_groups();
	roll_group(fight_mon, 1);
	loot_rec = mon_recs[1]->treasure[in_lair];
	spot_check();
	party_group();
}

void mele_queue_monster(int row, int col, int dx)
{
	int g, s, h, x0, lim;
	unsigned char buf[12];
	int k, key, f, xx;

	buf[0] = 0;
	g = grid[row][col];
	if (g < 1 || g > 3 || row > back_row)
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
	if (picslots[s].fixed != 0)
		dx = 0;
	key = picslots[s].cels[k].key;
	if (key == 0)
		key = draw_key[row][col] - g;
	xx = picslots[s].off[row][col][0] + mon_dx[row][col] + dx + f;
	if (xx < 0)
		xx = 0;
	else if (xx >= lim)
		return;
	add_sprite(key, s, xx, picslots[s].off[row][col][1] + mon_dy[row][col]
	    + picslots[s].fy[k], x0, lim, h, buf);
}

int place_member(int g, int row, int col)
{
	int i;

	if (g > ngroups)
		return -1;
	if (row == 1 && picslots[groups[g]->slot].back_frame == 0)
		return -1;
	for (i = 0; i < groups[g]->count; i++)
		if (groups[g]->m[i].pos == -1) {
			sliding[row][col] = 1;
			grid[row][col] = g;
			groups[g]->m[i].pos = row * 10 + col;
			if (row == 0)
				mele_pick_frames(g, col);
			return 0;
		}
	return -1;
}

void place_any(int g, int row, int col)
{
	for (; g <= 3; g++)
		if (place_member(g, row, col) == 0)
			return;
}

void deploy(void)
{
	int j, used[5];
	int row, col;

	for (row = 0; row <= back_row; row++) {
		for (j = 0; j < 5; j++) {
			sliding[row][j] = 0;
			used[j] = 0;
		}
		for (j = 0; j < 5; j++) {
			do
				col = rnd(5);
			while (used[col] == 1);
			if (used[0] == 0 && npc_fight == 1)
				col = 0;
			used[col] = 1;
			if (grid[row][col] == 0)
				switch (row) {
				case 0:
					if (col < 3 || ngroups == 1)
						place_any(1, row, col);
					else if (col == 3 || back_row == 1 || ngroups == 2)
						place_any(2, row, col);
					else
						place_any(3, row, col);
					break;
				case 1:
					if (ngroups == 1)
						place_any(1, row, col);
					else if (col == 1 || col == 2 || ngroups == 2)
						place_any(2, row, col);
					else
						place_any(3, row, col);
					break;
				}
		}
	}
}

void mele_anim_step(void)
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
				mele_queue_monster(r, c, 0);
		break;
	default:
		draw_sprite(draw_step);
		break;
	}
	if (++draw_step == 12)
		draw_step = -3;
}

void mele_anim_cycle(void)
{
	draw_step = -2;
	do
		mele_anim_step();
	while (draw_step != -2);
}

void slide_monsters(int dir)
{
	int step, r, c, snd, dx;

	if (say_approach == 1) {
		get_message(0x7e9, name_buf);
		win_pattern(active_window, 1);
		center_text(active_window, name_buf, 0, 0x12);
		say_approach = 0;
	}
	snd = rnd(4);
	for (step = 0; step < 4; step++) {
		if ((rnd(8) == 0 || step == snd) && mon_recs[1]->music > 0)
			play_sound(14);
		draw_step = -2;
		mele_anim_step();
		for (r = 0; r < 2; r++)
			for (c = 0; c < 5; c++) {
				dx = c % 2 == 1 || c == 0 ? 0 - slide_dx[dir][step] : slide_dx[dir][step];
				dx = sliding[r][c] == 1 ? dx : 0;
				if (r == 0 && c == 0 && npc_fight == 1)
					dx = 0;
				mele_queue_monster(r, c, dx);
			}
		draw_step = 0;
		do
			mele_anim_step();
		while (draw_step != -2);
	}
	for (r = 0; r < 2; r++)
		for (c = 0; c < 5; c++)
			sliding[r][c] = 0;
	npc_fight = 0;
}

void end_combat(void)
{
	int i, j;

	close_window(order_win, 0);
	close_window(foes_win, 0);
	win_show(active_window);
	win_show(bottom_win);
	win_show(cmd_win);
	win_pattern(active_window, 0);
	win_hide(msg_win);
	win_fill(msg_win, 0x1a, 3, 0);
	for (i = 0; i < 5; i++) {
		set_cursor(msg_win, 0x13, i);
		putc_font(msg_win, 0x1b, 3);
	}
	win_show(msg_win);
	win_ornament(bottom_win, 0);
	for (i = 0; i < 7; i++) {
		free(mon_recs[i]);
		free(groups[i]);
	}
	for (i = 0; i < 12; i++)
		free(sprites[i]);
	for (j = 0; j < 3; j++)
		slot_busy[j + 4] = 0;
}

void approach(void)
{
	int i;

	for (i = 0; i < nparty; i++)
		mele_draw_member(i);
	deploy();
	slide_monsters(0);
	if (no_advance == 0)
		advance();
	no_advance = 0;
	game_state = 12;
}

void wear_off(void)
{
	int g, i, d, v;

	for (g = 0; g < 7; g++) {
		for (i = 0; i < 6; i++) {
			if ((v = groups[g]->wards[i]) > 0) {
				switch (i) {
				case 0:
					d = v / 10;
					break;
				case 1:
					d = v / 10;
					break;
				case 2:
					d = v / 12;
					break;
				case 3:
					d = v / 12;
					break;
				case 4:
					d = v / 20;
					break;
				case 5:
					d = 1;
					break;
				}
				if (d < 1)
					d = 1;
				v -= d;
				if (v < 0)
					v = 0;
				groups[g]->wards[i] = v;
			}
		}
		for (i = 0; i < 4; i++)
			if (groups[g]->clouds[i] > 0)
				groups[g]->clouds[i]--;
	}
	if (effects[SCREEN].time > 0)
		effects[SCREEN].power = groups[0]->wards[4];
	if (effects[SCREEN].power <= 0) {
		effects[SCREEN].time = 0;
		effects[SCREEN].power = 0;
	}
}

void round_end(void)
{
	int i;

	party_tick();
	tidy_groups();
	drop_dead(6);
	wear_off();
	win_fill(order_win, 0x20, 3, 0);
	win_wipe(foes_win, 0);
	win_wipe(msg_win, 0);
	if (fight_over == 1) {
		for (i = 0; i < nparty; i++)
			mele_draw_member(i);
		end_combat();
		game_state = next_state;
	} else {
		game_state = 11;
		redraw_all();
	}
}

void combat_start(void)
{
	int i, j;

	no_advance = 1;
	hit_ghosts = 0;
	for (i = 0; i < 7; i++) {
		mon_recs[i] = calloc(1, sizeof(struct monster));
		groups[i] = calloc(1, sizeof(struct group));
	}
	for (i = 0; i < 12; i++) {
		sprites[i] = calloc(1, sizeof(struct sprite));
		sprites[i]->key = 0xff;
	}
	for (i = 0; i < 3; i++)
		slot_busy[i + 4] = 0;
	for (i = 0; i < 1; i++)
		for (j = 0; j < 5; j++) {
			mon_dx[i][j] = 0;
			mon_dy[i][j] = 0;
		}
	win_hide(cmd_win);
	order_win = open_window(0, 0x13, 0x13, 5, 0xb, -4, 0, 0);
	foes_win = open_window(0x14, 0x13, 0x14, 5, 10, -1, 0, 0);
	ally_win = 0;
	win_hide(foes_win);
	win_hide(order_win);
	win_wipe(msg_win, 0);
	encounter();
	say_approach = next_state == 0x12 ? 0 : 1;
	npc_fight = next_state == 0x12 ? 1 : 0;
	if (next_state == 0x12 && ngroups > 1) {
		win_hide(active_window);
		win_hide(bottom_win);
		win_wipe(msg_win, 0);
		redraw_all();
		mele_anim_delay(1);
		strcpy(name_buf, mon_recs[1]->name[0][0]);
		get_message(0xdb8, text_buf);
		set_cursor(msg_win, 20 - (text_len(name_buf) + text_len(text_buf) + 1) / 2, 0);
		win_puts(msg_win, name_buf, 6);
		win_puts(msg_win, text_buf, 14);
		play_sound(0);
	}
	party_tick();
	game_state = 11;
}
