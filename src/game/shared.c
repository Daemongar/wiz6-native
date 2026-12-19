#include "game.h"

/* What several parts of the game use: monsters on the screen, the party's panels, menus, items. */


void load_music(int n)
{
	char name[20];
	struct sound tmp;
	int fd;

	cur_music = n;
	db_io(9, &sounds[14], n, 0);
	if (sounds[14].len == 0) {
		n = sounds[14].data;
		db_io(9, &tmp, n, 0);
		sounds[14].len = tmp.len;
	}
	strcpy(name, "SOUND00.SND");
	name[5] = n / 10 + '0';
	name[6] = n % 10 + '0';
	if ((fd = file_open(name, 0)) == -1)
		die(15);
	if (read_sound(fd, sounds[14].len, 14))
		die(16);
	file_close(fd);
}

void pcfile_io(void *buf, int index, int mode)
{
	int fd;

	fd = file_open("PCFILE.DBS", 2);
	file_seek(fd, index * pcfile.recsize + pcfile.base, 0);
	if (mode == 0)
		file_read(fd, buf, pcfile.recsize);
	else if (mode == 1)
		file_write(fd, buf, pcfile.recsize);
	file_close(fd);
}

void draw_menu_item(struct window *win, int i, int colw, int rows, int x0, int y0, char *str)
{
	set_cursor(win, i / rows * colw + x0, i % rows + y0);
	puts_font(win, str, 3);
}

void put_2x2(struct window *win, int x, int y, unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
	set_cursor(win, x, y);
	putc_font(win, a, 2);
	putc_font(win, b, 2);
	set_cursor(win, x, y + 1);
	putc_font(win, c, 2);
	putc_font(win, d, 2);
}

void put_4x2(struct window *win, int x, int y, unsigned char base)
{
	int i;

	set_cursor(win, x, y);
	for (i = 0; i < 4; i++)
		putc_font(win, (unsigned char)(base + i), 2);
	set_cursor(win, x, y + 1);
	for (i = 0; i < 4; i++)
		putc_font(win, (unsigned char)(base + i + 4), 2);
}

void load_pic(int mon, int slot)
{
	int i;
	char name[20];

	if (slot_pic[slot] != mon) {
		db_io(8, &picslots[slot], mon, 0);
		strcpy(name, "MON00.PIC");
		name[3] = mon / 10 + '0';
		name[4] = mon % 10 + '0';
		if ((pic_fd = file_open(name, 0)) == -1)
			die(0x15);
		unpack_pic(pic_fd, slot);
		file_close(pic_fd);
		for (i = 0; i <= picslots[slot].n; i++) {
			slot_pic[slot + i] = mon;
			slot_busy[slot + i] = 1;
		}
	}
}

void load_portrait(int n, int slot)
{
	int fd;
	char name[20];
	int size;
	char buf[289];

	strcpy(name, "WPORT1.EGA");
	size = 32;
	name[5] = n / 14 + '1';
	n = n % 14;
	if ((fd = file_open(name, 0)) == -1)
		die(0xe);
	file_seek(fd, (n * size * 9), 0);
	file_read(fd, buf, size * 9);
	file_close(fd);
	set_glyphs(buf, 2, slot * 9 + 0x48, 9);
}

void prompt_text(char *str)
{
	win_pattern(active_window, 1);
	center_text(active_window, str, 0, 0x12);
	flush_keys();
}

void put_glyph1(struct window *win, int x, int y, unsigned char ch)
{
	set_cursor(win, x, y);
	putc_font(win, ch, 1);
}

void gauge(struct window *win, int x, int y, int cur, int max, int base)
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
	for (n = 0; n < 3; n++) {
		set_cursor(win, x, y + n);
		putc_font(win, g[n], 1);
	}
}

void draw_member(int n)
{
	int status, x, y;
	struct window *win;
	int pic;
	int k, m;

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
	gauge(win, x + 5, y + 1, party[n].hp, party[n].maxhp, 0x56);
	gauge(win, x + 6, y + 1, party[n].sp, party[n].maxsp, 0x63);
}

void glyph_at(struct window *win, int x, int y, unsigned char ch)
{
	set_cursor(win, x, y);
	putc_font(win, ch, 2);
}

void member_name(struct window *win, int n)
{
	set_cursor(win, n % 2 * 9 + 2, n / 2 + 1);
	puts_font(win, party[n].name, 3);
}

int menu_pos(int *avail, int idx)
{
	int i, n;

	i = 0;
	n = 0;
	while (i != idx) {
		if (avail[i] == -1)
			return 0;
		if (avail[i] == 1)
			n++;
		i++;
	}
	return n;
}

void read_line(struct window *win, char *buf, int max, int color, int mode)
{
	int c, len, x, y;

	x = win->cx;
	y = win->cy;
	len = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	while ((c = (unsigned char)read_key(1)) != '\r') {
		set_cursor(win, x, y);
		win_putc(win, ' ', 1);
		set_cursor(win, x, y);
		if (c == 8) {
			if (len > 0) {
				len--;
				buf[len] = 0;
				x--;
				set_cursor(win, x, y);
				win_putc(win, ' ', 1);
				set_cursor(win, x, y);
			} else
				play_sound(0);
		} else if (len >= max)
			play_sound(0);
		else if (mode == 0 && c >= ' ' && c <= 0x7f ||
		    mode == 1 && c >= '0' && c <= '9') {
			buf[len] = c;
			len++;
			buf[len] = 0;
			win_putc(win, (unsigned char)c, color);
			x++;
		}
		win_putc(win, 'a', 1);
	}
	set_cursor(win, x, y);
	win_putc(win, ' ', 1);
}

void idle_noise(void)
{
	if (rnd(40) > 0) {
		wait_short();
		wait_short();
	} else
		play_sound(rnd(3) + 10);
}

int can_act(int n)
{
	int ok;

	ok = 1;
	if (party[n].status != 0)
		ok = 0;
	if (party[n].cond[2] > 0 || party[n].cond[3] > 0)
		ok = 0;
	if (ok == 0)
		play_sound(0);
	return ok;
}

void skill_up(int n, int k, int mult)
{
	if (party[n].skill[k] < 100
	    && rnd(party[n].skill[k]) - party[n].level * mult <= 0)
		party[n].skill[k]++;
}

int roll(struct dice d)
{
	int r;

	r = d.base;
	while (d.n > 0) {
		r = rnd(d.sides) + r + 1;
		d.n--;
	}
	return r;
}

struct dice mkdice(int n, int sides, int base)
{
	struct dice d;

	d.n = n;
	d.sides = sides;
	d.base = base;
	return d;
}

void clear_bits(void *field, int start)
{
	int i;

	for (i = start; i < start + 2; i++)
		((unsigned char *)field)[i / 8] &= ~(1 << i % 8);
}

void close_wall(int ev)
{
	side_rule[cur_facing] = 0;
	clear_bits(&events->bits[ev], cur_facing * 2);
	play_sound(4);
}

void put_cell(struct window *win, int x, int y, char c)
{
	win->cells[win->w * y + x][0] = c;
}

void sync_member(int n)
{
	party[n].hp = groups[0]->m[n].hp;
	party[n].sp = groups[0]->m[n].sp;
	party[n].status = groups[0]->m[n].status;
	memmove(party[n].cond, groups[0]->m[n].cond, 10);
	party[n].poison = groups[0]->m[n].poison;
}

void step_anim(int g, int row, char *buf)
{
	int a, b, c, i, found, n;
	int s, j;

	s = groups[g]->slot;
	found = 0;
	for (i = 0; i < groups[g]->count; i++)
		if (groups[g]->m[i].pos == row)
			found = i;
	n = 0;
	for (j = 0; j < picslots[s].nparts; j++) {
		if (groups[g]->m[found].status == 2 || groups[g]->m[found].cond[3] > 0
		    || groups[g]->m[found].cond[2] > 0) {
			a = anim_state[row][j].anim;
			b = picslots[s].cel[a];
		} else {
			b = anim_state[row][j].cel;
			c = anim_state[row][j].ticks;
			if (--c <= 0) {
				a = anim_state[row][j].anim;
				b++;
				if (picslots[s].cel[a] + cel_count(s, a) - 1 < b) {
					a = rnd(picslots[s].nanims[j]) + picslots[s].anim[j];
					anim_state[row][j].anim = a;
					b = picslots[s].cel[a];
				}
				anim_state[row][j].cel = b;
				c = rnd(picslots[s].cels[b].range) + picslots[s].cels[b].base;
			}
			anim_state[row][j].ticks = c;
		}
		buf[n] = picslots[s].cels[b].glyph;
		if (slot_pic[s] == 0x28 && j == 4)
			buf[n] = 0;
		if (buf[n] != 0)
			n++;
	}
	buf[n] = 0;
}

void add_sprite(int key, int slot, int x, int y, int c, int d, int e, char *str)
{
	int i, k;

	if (nsprites >= 12)
		return;
	i = 0;
	while (i < nsprites && sprites[i]->key <= key)
		i++;
	for (k = nsprites; k > i; k--)
		*sprites[k] = *sprites[k - 1];
	sprites[i]->key = key;
	sprites[i]->slot = slot;
	sprites[i]->x = x;
	sprites[i]->y = y;
	sprites[i]->left = c;
	sprites[i]->right = d;
	sprites[i]->flip = e;
	strcpy(sprites[i]->str, str);
	nsprites++;
}

void draw_sprite(int n)
{
	int x, y;
	unsigned char str[2];
	unsigned char first;
	int i, s;

	if (sprites[n]->key == 0xff) {
		wait_short();
		wait_short();
	} else if (slot_pic[sprites[n]->slot] == 0x14 || slot_pic[sprites[n]->slot] == 0x23
	    || slot_pic[sprites[n]->slot] == 0x36 || slot_pic[sprites[n]->slot] == 0x39) {
		s = sprites[n]->slot;
		str[1] = 0;
		first = sprites[n]->str[0];
		for (i = 0; sprites[n]->str[i] != 0; i++) {
			str[0] = sprites[n]->str[i];
			if (slot_pic[sprites[n]->slot] == 0x36 && str[0] == 8) {
				sprites[n]->str[i] = 9;
				i--;
			}
			x = sprites[n]->x - frame_x(s, first, sprites[n]->flip % 2)
			    + frame_x(s, str[0], sprites[n]->flip % 2);
			y = sprites[n]->y - picslots[s].fy[first] + picslots[s].fy[str[0]];
			put_frames(s, x, y, sprites[n]->left, sprites[n]->right, sprites[n]->flip, 0, str);
		}
	} else
		put_frames(sprites[n]->slot, sprites[n]->x, sprites[n]->y, sprites[n]->left,
		    sprites[n]->right, sprites[n]->flip, 0, sprites[n]->str);
}

void draw_title(void)
{
	win_hide(active_window);
	set_cursor(active_window, 0x16, 0);
	print_message(0xdaf, active_window, 0x12);
	win_show(active_window);
}

void prompt(char *str, int extra)
{
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	draw_title();
	win_hide(active_window);
	set_cursor(active_window, 10 - (text_len(str) + extra + 1) / 2, 0);
	puts_font(active_window, str, 3);
	win_show(active_window);
}

void put_char(struct window *win, int x, int y, unsigned char c)
{
	set_cursor(win, x, y);
	win_putc(win, c, 5);
}

void put_glyph(struct window *win, int x, int y, unsigned char c)
{
	set_cursor(win, x, y);
	putc_font(win, c, 2);
}

void draw_slot(struct window *win, int k)
{
	if (k == -1)
		put_glyph(win, 0xd, 3, 0x22);
	else
		put_glyph(win, k / 3 * 6 + 1, k % 3 * 2 + 1, k + 0x23);
}

void draw_frame(struct window *win, int flush)
{
	int i;

	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	put_glyph(win, 1, 0, 0x45);
	for (i = 1; i < 4; i++)
		put_glyph(win, 1, i, 0x47);
	put_glyph(win, 1, 4, 0x46);
	win_show(win);
	if (flush)
		win_draw(win);
}

void draw_shape(struct window *win)
{
	int len, dir;
	int i, k;

	for (k = 0; k < 49; k++) {
		len = frame_segs[k].n % 128;
		dir = frame_segs[k].n / 128;
		if (len == 0)
			put_cell(win, frame_segs[k].x, frame_segs[k].y, frame_segs[k].c);
		else if (dir == 0)
			for (i = frame_segs[k].x; i < len; i++)
				put_cell(win, i, frame_segs[k].y, frame_segs[k].c);
		else
			for (i = frame_segs[k].y; i < len; i++)
				put_cell(win, frame_segs[k].x, i, frame_segs[k].c);
	}
}

void draw_stats(struct window *win, int n)
{
	int i;

	win_hide(win);
	win_fill(win, 0, 1, 0);
	draw_shape(win);
	put_glyph(win, 1, 1, 0x23);
	put_glyph(win, 1, 3, 0x24);
	put_glyph(win, 1, 5, 0x25);
	put_glyph(win, 7, 1, 0x26);
	put_glyph(win, 7, 3, 0x27);
	put_glyph(win, 7, 5, 0x28);
	put_glyph(win, 0xd, 3, 0x22);
	for (i = 0; i < 6; i++) {
		set_cursor(win, i < 3 ? 3 : 9, i % 3 * 2 + 1);
		print_int(win, party[n].mana[i].cur, 3, school_colors[i]);
	}
	for (i = 0; i < 6; i++)
		put_char(win, i + 0xf, 3, i + 0x18);
	set_cursor(win, 0xd, 5);
	print_message(0xf75, win, 0x12);
	set_cursor(win, 0xd, 6);
	for (i = 0; i < 4; i++)
		putc_font(win, 0x20, 3);
	win_show(win);
	win_draw(win);
}

int known_spells(int n, int school, int *out)
{
	int cnt;
	int i;

	cnt = 0;
	for (i = 0; i < 0x52; i++)
		if (spells[i].school == school && get_bit(party[n].spells, i) == 1) {
			out[cnt] = i;
			cnt++;
		}
	return cnt;
}

void draw_spell_list(struct window *win, int unused, int c, int pos, int active, int cnt, int *list)
{
	int i;

	draw_frame(win, 0);
	win_hide(win);
	for (i = -2; i <= 2; i++) {
		if (pos + i >= 0 && pos + i < cnt) {
			set_cursor(win, 2, i + 2);
			print_message(list[pos + i] + 0xfa0, win,
			    active == 1 && i == 0 ? school_colors[c] : 0x12);
			if (active == 1 && i == 0)
				while (win->cx < 0x11)
					win_putc(win, 0x20, school_colors[c]);
		}
	}
	win_show(win);
	win_draw(win);
}

void str_lower(unsigned char *src, unsigned char *dst)
{
	while (*dst = *src) {
		if (*dst >= 'A' && *dst <= 'Z')
			*dst += 0x20;
		src++;
		dst++;
	}
}

/* Weight a character can carry, in tenths. */
int max_load(const struct pc *p)
{
	int str = p->stats[0], load = (str * 2 + p->stats[3]) * 3;

	if (str > 15)
		load += str;
	if (str > 17)
		load += str;
	load *= 15;
	return p->race == 5 ? load * 2 / 3 : load;
}

/* Effects of the load party member n carries. */
struct enc burden(int n)
{
	struct enc e;
	int v;

	e.ac = 0;
	e.hit1 = 0;
	e.hit2 = 0;
	e.swings = party[n].swings;
	e.attacks = party[n].attacks;
	e.sp = 0;
	e.regen = 9;
#ifndef ORIGINAL_BUGS
	/* The original only set it when the character was made. It doesn't get less here either: a new
	 * class starts with lower attributes, but keeps it. */
	if (party[n].maxload < max_load(&party[n]))
		party[n].maxload = max_load(&party[n]);
#endif
	v = party[n].load * 100 / party[n].maxload;
	if (v <= 50)
		;
	else if (v <= 66) {
		e.hit1 = 5;
		e.hit2 = 10;
		if (e.swings > 3)
			e.swings = 3;
		if (e.attacks > 3)
			e.attacks = 3;
	} else if (v <= 75) {
		e.ac = 1;
		e.hit1 = 10;
		e.hit2 = 20;
		if (e.swings > 2)
			e.swings = 2;
		if (e.attacks > 2)
			e.attacks = 2;
		e.sp = party[n].maxsp / 100;
		e.regen = -7;
	} else if (v <= 90) {
		e.ac = 2;
		e.hit1 = 20;
		e.hit2 = 40;
		e.swings = 1;
		e.attacks = 1;
		e.sp = party[n].maxsp / 50;
		e.regen = -5;
	} else {
		e.ac = 4;
		e.hit1 = 40;
		e.hit2 = 80;
		e.swings = 1;
		e.attacks = 1;
		e.sp = party[n].maxsp / 25;
		e.regen = -4;
	}
	return e;
}

int item_weight(int k, int n)
{
	int q;

	q = 1;
	if (has_charges[party[n].items[k].kind] == 1) {
		q = party[n].items[k].charges;
		if (q < 1)
			q = 1;
	}
	return party[n].items[k].weight * q;
}

void sum_load(int n)
{
	int i;

	party[n].load = 0;
	for (i = 0; i < party[n].nitems; i++)
		party[n].load += item_weight(i, n);
	for (i = 0; i < party[n].nbag; i++)
		party[n].load += item_weight(i + 10, n);
}

int adjust(int amt, int v, int mode)
{
	if (mode == 1) {
		if (v > 0)
			v -= amt;
		else if (0 - amt < v)
			v = 0 - amt;
	} else if (mode == 0) {
		if (v < 0)
			v += amt;
		else if (v < amt)
			v = amt;
	}
	return v;
}

void flip_draw(void)
{
	set_cursor(flip_win, flip_x, flip_y);
	if (flip_color[flip_now] >= 16)
		puts_font(flip_win, flip_text[flip_now], flip_color[flip_now] - 15);
	else
		win_puts(flip_win, flip_text[flip_now], flip_color[flip_now]);
	flip_now = (flip_now + 1) % 2;
}

void set_cell(struct window *win, int x, int y, char c)
{
	win->cells[win->w * y + x][0] = c;
}

void puts_at(struct window *win, int x, int y, char *s, int color)
{
	set_cursor(win, x, y);
	win_puts(win, s, color);
}

void msg_at(int msg, struct window *win, int x, int y, int color)
{
	char buf[80];

	get_message(msg, buf);
	set_cursor(win, x, y);
	win_puts(win, buf, color);
}

void msg_puts(int msg, struct window *win, int color)
{
	char buf[80];

	get_message(msg, buf);
	win_puts(win, buf, color);
}

void glyph4_at(struct window *win, int x, int y, unsigned char c)
{
	set_cursor(win, x, y);
	putc_font(win, c, 4);
}

void print_at16(struct window *win, int y, int n)
{
	set_cursor(win, 0x10, y);
	print_int(win, n, 3, 1);
}

void init_slot(int n, int s)
{
	int a, i;

	party[n].slots[s].range = 0;
	party[n].slots[s].poison = 0;
	for (i = 0; i < 8; i++)
		party[n].slots[s].special[i] = 0;
	party[n].slots[s].hit = 0;
	party[n].slots[s].dmg.n = 2;
	party[n].slots[s].dmg.sides = 2;
	party[n].slots[s].dmg.base = 0;
	party[n].slots[s].ways = 0x20;
	a = party[n].skill[9] / 5;
	i = party[n].skill[0x1d] / 5;
	if (party[n].klass == 13 || party[n].klass == 12) {
		party[n].slots[s].dmg.sides = a / 3 + 2;
		party[n].slots[s].ways |= 0x40;
		party[n].slots[s].special[6] = i + 5;
	} else {
		if (a > 0) {
			party[n].slots[s].dmg.sides = a / 4 + 1;
			party[n].slots[s].ways |= 0x40;
		}
		if (i > 0)
			party[n].slots[s].special[6] = i;
	}
}

void remove_item(int n, int k)
{
	int i, j;

	if (k < 10) {
		for (j = 0; j < 8; j++) {
			if (party[n].equip[j] == k) {
				switch (j) {
				case 0:
				case 1:
					init_slot(n, j);
					break;
				case 2:
					party[n].ac[2] = 0;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
				case 7:
					party[n].ac[j] = party[n].ac[0];
					break;
				}
				party[n].equip[j] = 0xff;
			}
		}
		party[n].items[k].id = 0;
		party[n].nitems--;
		for (i = k; i < party[n].nitems; i++) {
			party[n].items[i] = party[n].items[i + 1];
			for (j = 0; j < 8; j++)
				if (party[n].equip[j] == i + 1)
					party[n].equip[j] = i;
		}
	} else {
		party[n].nbag--;
		for (i = k; i < party[n].nbag + 10; i++)
			party[n].items[i] = party[n].items[i + 1];
	}
}

void use_charge(int n, int k)
{
	if (party[n].items[k].charges > 0 && --party[n].items[k].charges == 0)
		remove_item(n, k);
}

/* Place of a frame, from 1, in its picture. The table starts two bytes before fx. */
int frame_x(int slot, int frame, int flip)
{
	return ((unsigned char *)&picslots[slot])[6 + frame * 2 + flip];
}

/* Number of cels of an animation. For the last one it is the byte after ncels. */
int cel_count(int slot, int anim)
{
	return ((unsigned char *)&picslots[slot])[0x72 + anim];
}
