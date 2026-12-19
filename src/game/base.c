#include "game.h"

/* The camp at the start: the menu, choosing the party, loading, the options. */
int base_main(void)
{
	if (game_state == 7)
		leave_maze();
	if (game_state == 4)
		camp();
	if (game_state == 0x18) {
		options();
		game_state = next_state;
	}
	return 0;
}

void anim_wait(int n)
{
	flush_keys();
	n *= 5;
	while (n > 0) {
		if (any_click())
			return;
		if (key_ready(1) && read_key(1) == '\r')
			return;
		if (anim_tick == 0) {
			anim_frame = (anim_frame + 1) % 2;
			draw_camp(anim_frame, anim_x, anim_y);
			show_rect(view_win);
		} else {
			wait_short();
			wait_short();
		}
		anim_tick = (anim_tick + 1) % 10;
		n--;
	}
}

int base_get_choice(char *keys, struct rect *rects)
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
			if (anim_tick == 0) {
				anim_frame = (anim_frame + 1) % 2;
				draw_camp(anim_frame, anim_x, anim_y);
				show_rect(view_win);
			} else {
				wait_short();
				wait_short();
			}
			anim_tick = (anim_tick + 1) % 10;
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

void show_prompt(int n)
{
	char buf[80];

	get_message(n, buf);
	win_pattern(active_window, 0);
	win_hide(active_window);
	center_text(active_window, buf, 0, 0x12);
	win_show(active_window);
}

int base_menu(struct window *win, int first, int *avail, int x0, int y0, int colw, int rows, int hilite, int sel)
{
	int i, n;
	int map[15];
	char text[15][20];
	int cx, cy;

	win_hide(win);
	n = 0;
	i = 0;
	while (avail[i] != -1) {
		if (avail[i] == 1) {
			cx = n / rows * colw + x0;
			cy = n % rows + y0;
			set_cursor(win, cx, cy);
			get_message(first + i, text[n]);
			puts_font(win, text[n], 3);
			map[n] = i;
			set_rect(n, win->x + cx, win->y + cy,
			    text_len(text[n]) + win->x + cx - 1, win->y + cy);
			n++;
		}
		i++;
	}
	set_rect(n, 0xff, 0, 0, 0);
	win_show(win);
	redraw_all();
	show_rect(title_win);
	show_rect(view_win);
	do {
		if (mouse_on == 0) {
			set_cursor(win, sel / rows * colw + x0, sel % rows + y0);
			win_puts(win, text[sel], 0 - hilite);
		}
		i = base_get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			sel = i;
			i = 5;
		} else
			switch (i) {
			case 1:
				if (sel - rows >= 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel -= rows;
				}
				break;
			case 2:
				if (sel % rows > 0) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel--;
				}
				break;
			case 3:
				if (sel + rows < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel += rows;
				}
				break;
			case 4:
				if (sel % rows < rows - 1 && sel + 1 < n) {
					draw_menu_item(win, sel, colw, rows, x0, y0, text[sel]);
					sel++;
				}
				break;
			}
	} while (i != 5);
	return map[sel];
}

void pic4_draw(int ch, int dx, int x, int y)
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	put_frames(4, picslots[4].fx[ch * 2 - 2] + dx, picslots[4].fy[ch], x, y, 0, 0, s);
}

void pic2_draw(int ch)
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	put_frames(2, picslots[2].fx[ch * 2 - 2], picslots[2].fy[ch], 0x48, 0xf8, 0, 0, s);
}

void draw_camp(int frame, int x, int y)
{
	fill_rect(view_win, 0);
	draw_piece(0x7b, 1, 0x7b);
	draw_piece(0x7c, 1, 0x7c);
	draw_piece(0x7d, 1, 0x7d);
	draw_piece(0x14, 1, 0x10);
	draw_piece(0x15, 1, 0x11);
	draw_piece(0x16, 1, 0x12);
	draw_piece(0x10, 1, 0x14);
	draw_piece(0x11, 1, 0x15);
	draw_piece(0x12, 1, 0x16);
	draw_piece(0x97, 1, 0x97);
	draw_piece(0x98, 1, 0x98);
	draw_piece(0x99, 1, 0x99);
	draw_piece(0x19, 0, -1);
	draw_piece(0x1c, 0, -1);
	draw_piece(0x1f, 0, -1);
	draw_piece(0x22, 0, -1);
	pic2_draw(0xf);
	pic2_draw(0xc);
	pic4_draw(1, 0, 0x48, 0xf8);
	pic4_draw(2, 0, 0x48, 0xf8);
	pic4_draw(3, x, 0x80, 0xc0);
	pic4_draw(4, y, 0x80, 0xc0);
	if (frame) {
		pic4_draw(5, 0, 0x48, 0xf8);
		pic4_draw(6, 0, 0x48, 0xf8);
	}
}

void draw_base(void)
{
	draw_piece(0x15a, 0, -1);
	draw_piece(0x15d, 0, -1);
	draw_piece(0x160, 0, -1);
	draw_piece(0x169, 0, -1);
	draw_piece(0x163, 0, -1);
	draw_piece(0x166, 0, -1);
	anim_frame = 0;
	anim_x = 0;
	anim_y = 0;
	draw_camp(anim_frame, anim_x, anim_y);
}

void camp_notice(char *line1, char *line2)
{
	int i;
	struct window *win;

	for (i = 1; i < 9; i++) {
		anim_frame = (anim_frame + 1) % 2;
		anim_x = (0 - door_dy[0]) * i / 2;
		anim_y = i * door_dy[0] / 2;
		draw_camp(anim_frame, anim_x, anim_y);
		show_rect(view_win);
		play_sound(3);
	}
	anim_wait(5);
	win_pattern(active_window, 0);
	win = open_window(0, 0x13, 0x28, 5, 0x1e, -1, 0, 0);
	win_hide(win);
	win_fill(win, 0x20, 3, 0);
	center_text(win, line1, 1, 0x12);
	center_text(win, line2, 2, 0x12);
	win_show(win);
	redraw_all();
	close_window(win, 0);
}

int free_id(int n)
{
	int id, i, used;

	for (id = 0; id < 6; id++) {
		used = 0;
		for (i = 0; i < n; i++)
			if (face_slot[i] == id)
				used = 1;
		if (used == 0)
			return id;
	}
	return 0;
}

void base_error_text(char *str, int anim)
{
	prompt_text(str);
	play_sound(0);
	if (anim)
		anim_wait(12);
	else
		delay(12);
}

int anim_getkey(int mode)
{
	while (key_ready(mode) == 0) {
		if (anim_tick == 0) {
			anim_frame = (anim_frame + 1) % 2;
			draw_camp(anim_frame, anim_x, anim_y);
			show_rect(view_win);
		} else {
			wait_short();
			wait_short();
		}
		anim_tick = (anim_tick + 1) % 10;
	}
	return (unsigned char)read_key(mode);
}

void get_line(struct window *win, char *buf, int max, int color, int mode)
{
	int c, len, x, y;

	x = win->cx;
	y = win->cy;
	len = 0;
	buf[0] = 0;
	win_putc(win, 'a', 1);
	while ((c = anim_getkey(1)) != '\r') {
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

/* A question about the icons in the manual. The files sold today accept every answer, so it is left
 * out. */
int protection(void)
{
#ifdef ORIGINAL_BUGS
	struct window *win;
	char answer[42];
	char input[40];
	int i, tries, a, b, c, x;

	if (check_passed == 1)
		return 0;
	win_pattern(active_window, 0);
	win = open_window(0, 0x13, 0x28, 5, 0xa, -1, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	get_message(0x41a, answer);
	center_text(win, answer, 1, 0x12);
	put_glyph1(win, 7, 2, 0x11);
	put_glyph1(win, 0x21, 2, 0x13);
	put_glyph1(win, 7, 4, 6);
	put_glyph1(win, 0x21, 4, 8);
	for (i = 8; i < 0x21; i++) {
		put_glyph1(win, i, 2, 0x12);
		put_glyph1(win, i, 4, 7);
	}
	put_glyph1(win, 7, 3, 4);
	put_glyph1(win, 0x21, 3, 5);
	tries = 0;
	win_hide(win);
	clear_lines(win, 8, 3, 0x20, 3);
	a = rnd(8);
	c = rnd(8);
	b = rnd(4) + c / 4 * 4;
	set_cursor(win, 10, 3);
	win_putc(win, (unsigned char)(a + 0x68), 4);
	win->cx++;
	win_putc(win, (unsigned char)(b + 0x70), 5);
	win->cx++;
	win_putc(win, (unsigned char)(c + 0x78), 2);
	x = win->cx + 2;
	win_show(win);
	redraw_all();
	tries++;
	clear_lines(win, 0x10, 3, 0x20, 3);
	set_cursor(win, x, 3);
	get_message((b * 8 + c * 64 + a) % 79 + 4000, input);
	get_line(win, input, 15, 5, 0);
	strcpy(answer, input);		/* every answer is right, see BUGS.md */
	close_window(win, 0);
	if (strcmp(answer, input))
		return -1;
	check_passed = 1;
	return 0;
#else
	return 0;
#endif
}

int load_game(int mode)
{
	int i, j, fd;
	struct savestate st;
	struct pc rec;
	int n;
	char path[40];
	char buf1[1432];
	char buf2[1740];
	struct scenhdr hdr;
	char errmsg[40];
	char loadmsg[40];
	char msg1[40];
	char msg2[40];

	get_message(0x4bc, msg1);
	get_message(0x4bd, msg2);
	get_message(0x8d2, errmsg);
	get_message(0x8d3, loadmsg);
	if (mode == 0)
		strcpy(path, "NEWGAME.DBS");
	else
		strcpy(path, "SAVEGAME.DBS");
	if ((fd = file_open(path, 0)) == -1) {
#ifdef ORIGINAL_BUGS
		fatal("The original asks for a disk here.");
#endif
		base_error_text(mode == 0 ? errmsg : "THERE IS NO SAVED GAME", 1);
		return -1;
	}
	win_pattern(active_window, 0);
	redraw_all();
	if (mode == 0)
		camp_notice(msg1, msg2);
	else
		prompt_text(loadmsg);
	hdr = scen_hdr;
	file_seek(fd, 0, 0);
	if ((n = file_read(fd, &scen_hdr, 0x19e)) <= 0)
		goto failed;
	for (j = 0; j < 4; j++)
		strcpy(scen_hdr.dirs[j], hdr.dirs[j]);
	scen_hdr.sound_mode = hdr.sound_mode;
	scen_hdr.msg_speed = hdr.msg_speed;
	scen_hdr.layout = hdr.layout;
	scen_hdr.difficulty = hdr.difficulty;
	scen_hdr.mouse = hdr.mouse;
	scen_hdr.adapter = hdr.adapter;
	msg_delay = scen_hdr.msg_speed;
	for (j = 0; j < master.count[2]; j++) {
		if ((n = file_read(fd, buf1, master.recsize[2])) <= 0)
			goto failed;
		if ((n = file_read(fd, buf2, master.recsize[3])) <= 0)
			goto failed;
		if (j < 14) {
			memcpy(map_store[j], buf1, sizeof(struct maze));
			memcpy(event_store[j], buf2, sizeof(struct mevents));
		}
	}
	if ((n = file_read(fd, &st, 0x42)) <= 0)
		goto failed;
	cur_x = st.x;
	cur_y = st.y;
	cur_lx = st.lx;
	cur_ly = st.ly;
	cur_region = st.region;
	cur_facing = st.facing;
	game_state_arg = st.map;
	old_x = st.old_x;
	old_y = st.old_y;
	old_lx = st.old_lx;
	old_ly = st.old_ly;
	old_region = st.old_region;
	old_facing = st.old_facing;
	last_map = st.last_map;
	for (i = 0; i < 6; i++) {
		effects[i].time = st.effects[i].time;
		effects[i].power = st.effects[i].power;
	}
	game_time = st.clock;
	last_rest = st.last_rest;
	rested = st.rested;
	if (mode == 1) {
		nparty = 0;
		for (i = 0; i < st.nparty; i++) {
			if ((n = file_read(fd, &rec, 0x1b0)) <= 0)
				goto failed;
			face_slot[nparty] = free_id(nparty);
			party[nparty] = rec;
			nparty++;
		}
	}
	file_close(fd);
	for (i = 0; i < nparty; i++) {
		load_portrait(party[i].portrait, face_slot[i]);
		draw_member(i);
	}
	return 0;

failed:
	base_error_text(errmsg, 0);
	file_close(fd);
	return -1;
}

void camp_screen(void)
{
	int i;

	sidestep = 0;
	win_hide(msg_win);
	for (i = 0; i < 5; i++) {
		set_cursor(msg_win, 0x13, i);
		putc_font(msg_win, 0x1b, 3);
	}
	win_show(msg_win);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
	cmd_win = open_window(0x14, 0x13, 0x14, 5, 8, -1, 0, 0);
	win_fill(cmd_win, 0x20, 3, 0);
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
	for (i = 0; i < 4; i++) {
		set_cursor(cmd_win, 1, i + 1);
		print_message(i + 0x514, cmd_win, 0x12);
	}
	win_show(cmd_win);
	memset(side_rule, 0, sizeof side_rule);
	secret_found = 0;
	maze = 0;
	events = 0;
	for (i = 0; i < 3; i++) {
		slot_pic[i + 4] = 0xff;
		slot_busy[i + 4] = 0;
	}
}

void start_game(int mode)
{
	if (protection() == -1) {
		close_base_windows();
		game_state = 3;
		return;
	}
	if (load_game(mode) == -1)
		return;
	camp_screen();
	game_state = 6;
}

void prompt_at(char *str, int x)
{
	win_pattern(active_window, 0);
	win_ornament(active_window, 0);
	win_hide(active_window);
	set_cursor(active_window, x, 0);
	puts_font(active_window, str, 3);
	active_window->cx++;
	win_show(active_window);
}

void roster_frame(struct window *win, int show)
{
	int i;

	win_fill(win, 0x20, 3, 0);
	win_hide(win);
	glyph_at(win, 1, 0, 0x45);
	for (i = 1; i < 4; i++)
		glyph_at(win, 1, i, 0x47);
	glyph_at(win, 1, 4, 0x46);
	win_show(win);
	if (show)
		win_draw(win);
}

void draw_roster(struct window *win, int sel, int hilite, int n)
{
	int k;
	char buf[20];

	roster_frame(win, 0);
	win_hide(win);
	for (k = -2; k <= 2; k++) {
		if (sel + k >= 0 && sel + k < n) {
			set_cursor(win, 2, k + 2);
			if (hilite == 1 && k == 0) {
				win_puts(win, roster_name[sel + k], 5);
				while (win->cx < 10)
					win_putc(win, ' ', 1);
				get_message(roster_sex[sel + k] + 0x8c, buf);
				win_putc(win, (unsigned char)buf[0], 7);
				win_putc(win, '-', 9);
				get_message(roster_race[sel + k] + 0x64, buf);
				buf[3] = 0;
				win_puts(win, buf, 6);
				win_putc(win, ' ', 1);
				get_message(roster_class[sel + k] + 0x78, buf);
				buf[3] = 0;
				win_puts(win, buf, 3);
			} else {
				puts_font(win, roster_name[sel + k], 3);
				while (win->cx < 10)
					putc_font(win, ' ', 3);
				get_message(roster_sex[sel + k] + 0x8c, buf);
				putc_font(win, (unsigned char)buf[0], 3);
				putc_font(win, '-', 3);
				get_message(roster_race[sel + k] + 0x64, buf);
				buf[3] = 0;
				puts_font(win, buf, 3);
				win->cx++;
				get_message(roster_class[sel + k] + 0x78, buf);
				buf[3] = 0;
				puts_font(win, buf, 3);
			}
		}
	}
	win_show(win);
	win_draw(win);
}

int pick_roster(void)
{
	struct window *win1, *win2;
	int c, n, sel, hilite;
	struct pc rec;
	int count;
	char title[80];
	char label[10];

	n = 0;
	for (c = 0; c < pcfile.count; c++) {
		if (pcfile.status[c] == 1) {
			pcfile_io(&rec, c, 0);
			strcpy(roster_name[n], rec.name);
			roster_sex[n] = rec.sex;
			roster_race[n] = rec.race;
			roster_class[n] = rec.klass;
			roster_slot[n] = c;
			n++;
		}
	}
	if (n == 0)
		return -1;
	count = n;
	win1 = open_window(0, 0x13, 0x13, 5, 0xa, -4, 0, 0);
	win_fill(win1, 0x20, 3, 0);
	win2 = open_window(0x14, 0x13, 0x14, 5, 0x14, -5, 0, 0);
	win_fill(win2, 0x20, 3, 0);
	get_message(0x4b1, title);
	prompt_at(title, 10 - (text_len(title) + 1) / 2);
	win_ornament(bottom_win, 0);
	win_hide(win1);
	set_cursor(win1, 6, 1);
	print_message(0x4b6, win1, 0x12);
	win_show(win1);
	roster_frame(win2, 0);
	redraw_all();
	get_message(0x4b7, label);
	sel = 0;
	hilite = 0;
	set_rect(0, win2->x + 2, win2->y + 2, win2->x + 0x12, win2->y + 2);
	set_rect(1, win2->x + 1, win2->y, win2->x + 1, win2->y);
	set_rect(2, win2->x + 1, win2->y + 4, win2->x + 1, win2->y + 4);
	set_rect(3, win1->x + 7, win1->y + 3,
	    text_len(label) + win1->x + 6, win1->y + 3);
	set_rect(4, 0xff, 0, 0, 0);
	do {
		if (mouse_on == 0 && hilite == 1) {
			set_cursor(win1, 7, 3);
			win_puts(win1, label, -5);
			draw_roster(win2, sel, 0, count);
		} else {
			set_cursor(win1, 7, 3);
			puts_font(win1, label, 3);
			draw_roster(win2, sel, 1, count);
		}
		c = base_get_choice(menu_keys, click_rects);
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
				hilite = 1;
				c = 5;
				break;
			}
		switch (c) {
		case 1:
			if (hilite != 1)
				hilite = 1;
			break;
		case 2:
			if (hilite == 1)
				hilite = 0;
			else if (sel > 0)
				sel--;
			break;
		case 3:
			if (hilite == 1)
				hilite = 0;
			break;
		case 4:
			if (hilite == 1)
				hilite = 0;
			else if (sel + 1 < count)
				sel++;
			break;
		}
	} while (c != 5);
	close_window(win1, 0);
	close_window(win2, 0);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
	if (hilite == 0)
		return sel;
	return -1;
}

void add_member(void)
{
	int idx;
	struct pc rec;
	int r;

	if ((r = pick_roster()) != -1) {
		idx = roster_slot[r];
		pcfile_io(&rec, idx, 0);
		pcfile.status[idx] = 2;
		roster_id[nparty] = idx;
		face_slot[nparty] = free_id(nparty);
		load_portrait(rec.portrait, face_slot[nparty]);
		party[nparty] = rec;
		draw_member(nparty);
		nparty++;
	}
}

void remove_member(int n)
{
	int i;

	pcfile.status[roster_id[n]] = 1;
	nparty--;
	for (i = n; i < nparty; i++) {
		party[i] = party[i + 1];
		roster_id[i] = roster_id[i + 1];
		face_slot[i] = face_slot[i + 1];
	}
	win_fill(left_win, 0x20, 3, 0);
	win_fill(right_win, 0x20, 3, 0);
	for (i = 0; i < nparty; i++)
		draw_member(i);
}

int base_choose_member(int msg)
{
	int c;
	struct window *win;
	int sel;
	char prompt[80];
	char lbl1[10];
	char lbl2[10];
	int px, py, x, y;
	int i;

	if (nparty < 2)
		return 0;
	win = open_window(0, 0x13, 0x13, 5, 0x19, -4, 0, 0);
	win_fill(win, 0x20, 3, 0);
	get_message(0x7eb, lbl1);
	get_message(0x7ec, lbl2);
	get_message(msg, prompt);
	prompt_at(prompt, 10 - (text_len(prompt) + 6) / 2);
	px = active_window->cx;
	py = active_window->cy;
	win_ornament(bottom_win, 0);
	redraw_all();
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
		c = base_get_choice(menu_keys, click_rects);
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
						sel -= 2;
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
	win_ornament(bottom_win, 0);
	return sel;
}

void remove_all(void)
{
	while (nparty > 0)
		remove_member(nparty - 1);
}

void close_base_windows(void)
{
	close_window(title_win, 0);
	close_window(view_win, 0);
	close_window(full_win, 0);
	close_window(msg_win, 0);
	close_window(left_win, 0);
	close_window(right_win, 0);
	close_window(active_window, 0);
	close_window(bottom_win, 0);
}

void camp(void)
{
	struct window *win;
	int i, choice, def;
	int avail[15];

	get_message(1000, menu_keys);
	load_pic(8, 4);
	anim_tick = 0;
	anim_frame = 0;
	win_hide(left_win);
	win_hide(right_win);
	if (nparty > 0)
		for (cur_member = 0; cur_member < nparty; cur_member++)
			draw_member(cur_member);
	win_show(left_win);
	win_show(right_win);
	draw_base();
	def = nparty < 6 ? 0 : 3;
	game_state = -1;
	while (game_state < 0) {
		show_prompt(0x3e9);
		win_pattern(bottom_win, 0);
		win = open_window(0, 0x13, 0x28, 5, 0xf, -1, 0, 0);
		win_fill(win, 0x20, 3, 0);
		for (choice = 0; choice <= 8; choice++)
			avail[choice] = 1;
		avail[9] = -1;
		if (nparty < 1) {
			avail[1] = 0;
			avail[2] = 0;
		}
		if (nparty < 2)
			avail[3] = 0;
		avail[0] = 0;
		for (i = 0; i < pcfile.count; i++)
			if (pcfile.status[i] == 1)
				avail[0] = 1;
		if (nparty > 5)
			avail[0] = 0;
		if (nparty > 0)
			avail[4] = 0;
		def = menu_pos(avail, def);
		choice = base_menu(win, 0x3ea, avail, 2, 1, 0x13, 4, 5, def);
		close_window(win, 0);
		def = nparty < 6 ? 0 : 3;
		switch (choice) {
		case 0:
			add_member();
			if (nparty == 6)
				def = 3;
			break;
		case 1:
			if ((cur_member = base_choose_member(0x4b2)) != -1) {
				game_state = 0x11;
				next_state = 4;
			}
			def = 1;
			break;
		case 2:
			if ((cur_member = base_choose_member(0x4b3)) != -1)
				remove_member(cur_member);
			if (nparty > 0)
				def = 2;
			break;
		case 5:
			remove_all();
			game_state = 0x10;
			break;
		case 3:
			for (i = 0; i < nparty; i++)
				pcfile.status[roster_id[i]] = 1;
			start_game(0);
			break;
		case 4:
			start_game(1);
			break;
		case 6:
			next_state = 4;
			options();
			break;
		case 7:
			remove_all();
			close_base_windows();
			game_state = 1;
			break;
		case 8:
			remove_all();
			close_base_windows();
			game_state = 3;
			break;
		}
	}
}

void leave_maze(void)
{
	if (events)
		free(events);
	if (maze)
		free(maze);
	close_window(cmd_win, 0);
	win_fill(left_win, 0x20, 3, 0);
	win_fill(right_win, 0x20, 3, 0);
	win_fill(msg_win, 0x1a, 3, 0);
	nparty = 0;
	game_state = 4;
}

int base_choose_key(char *keys, struct rect *rects)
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
		}
		if ((r = find_char(keys, (unsigned char)read_key(1))) >= 0)
			return r;
	}
}

void draw_option(struct window *win, int item, int row, int color)
{
	int x, w;
	char buf[80];

	x = item < 5 ? 7 : 0x13;
	w = item == 1 ? 3 : item < 5 ? 10 : 0x14;
	clear_lines(win, x, row, w + x - 1, row);
	switch (item) {
	case 0:
		get_message(scen_hdr.sound_mode + 0x92e, buf);
		break;
	case 1:
		int_text(scen_hdr.msg_speed, buf);
		break;
	case 2:
		get_message(scen_hdr.difficulty + 0x935, buf);
		break;
	case 3:
		get_message(scen_hdr.mouse + 0x938, buf);
		break;
	case 4:
		get_message(scen_hdr.adapter + 0x93b, buf);
		break;
	case 5:
		strcpy(buf, scen_hdr.dirs[3]);
		break;
	case 6:
		strcpy(buf, scen_hdr.dirs[0]);
		break;
	case 7:
		strcpy(buf, scen_hdr.dirs[1]);
		break;
	}
	if (buf[0] == 0) {
		buf[0] = ' ';
		buf[1] = 0;
	}
	set_cursor(win, x, row);
	win_puts(win, buf, color);
}

#ifdef ORIGINAL_BUGS
#define LAST_OPTION 7
#else
#define LAST_OPTION 3
#endif

void options(void)
{
	int i, v;
	struct window *win;
	int sel, prev, key, wr;
	char lbl1[10];
	char lbl2[10];
	int px, py, x, w, changed;
	int had_mouse = scen_hdr.mouse;
	char errmsg[60];

	get_message(1000, menu_keys);
	changed = 0;
	win = open_window(0, 0x13, 0x28, 5, 0x16, -1, 0, 0);
	win_fill(win, 0x20, 3, 0);
	win_pattern(active_window, 0);
	win_pattern(bottom_win, 0);
	get_message(0x904, lbl1);
	get_message(0x905, lbl2);
	show_prompt(0x903);
	px = active_window->cx;
	py = active_window->cy;
	win_hide(win);
	for (i = 0; i <= LAST_OPTION && i < 5; i++) {
		set_cursor(win, 1, i);
		print_message(i + 0x8fc, win, 0x12);
		draw_option(win, i, i, i < 2 ? 5 : 6);
		x = i == 1 ? 9 : i < 5 ? 7 : 0x13;
		w = i == 1 ? 1 : i < 5 ? 10 : 0x14;
		set_rect(i, win->x + x, win->y + i, win->x + x + w - 1, win->y + i);
	}
#ifdef ORIGINAL_BUGS
	set_cursor(win, 0x16, 0);
	print_message(0x901, win, 0x12);
	clear_lines(win, 0x13, 1, 0x26, 1);
	draw_option(win, 5, 1, 7);
	set_rect(5, win->x + 0x13, win->y + 1, win->x + 0x26, win->y + 1);
	set_cursor(win, 0x16, 2);
	print_message(0x902, win, 0x12);
	clear_lines(win, 0x13, 3, 0x26, 3);
	draw_option(win, 6, 3, 4);
	set_rect(6, win->x + 0x13, win->y + 3, win->x + 0x26, win->y + 3);
	clear_lines(win, 0x13, 4, 0x26, 4);
	draw_option(win, 7, 4, 4);
	set_rect(7, win->x + 0x13, win->y + 4, win->x + 0x26, win->y + 4);
#else
	for (i = 4; i < 8; i++)			/* graphics card and folders: left out */
		set_rect(i, 0x40, 0x40, 0x40, 0x40);
	set_cursor(win, 0x15, 0);
	win_puts(win, "F9 F10 VOLUME", 6);
	set_cursor(win, 0x15, 1);
	win_puts(win, "F11    FULL SCREEN", 6);
#endif
	set_rect(8, win->x + 7, win->y + 1, win->x + 8, win->y + 1);
	set_rect(9, active_window->x + px, active_window->y + py,
	    text_len(lbl2) + active_window->x + px - 1, active_window->y + py);
	set_rect(10, 0xff, 0, 0, 0);
	win_show(win);
	redraw_all();
	if (mouse_on == 0) {
		set_cursor(active_window, px, py);
		win_puts(active_window, lbl2, -5);
	} else {
		set_cursor(active_window, px, py);
		puts_font(active_window, lbl1, 3);
	}
	sel = -1;
	do {
		if (mouse_on == 0) {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				win_puts(active_window, lbl2, -5);
			} else if (sel < 5)
				draw_option(win, sel, sel, -5);
			else
				draw_option(win, sel, sel - (sel == 5 ? 4 : 3), -5);
		} else {
			if (sel == -1) {
				set_cursor(active_window, px, py);
				puts_font(active_window, lbl1, 3);
			} else if (sel < 5)
				draw_option(win, sel, sel, sel < 2 ? 5 : 6);
			else
				draw_option(win, sel, sel - (sel == 5 ? 4 : 3),
				    sel == 5 ? 7 : 4);
		}
		prev = sel;
		if (next_state == 0x19)
			key = base_choose_key(menu_keys, click_rects);
		else
			key = base_get_choice(menu_keys, click_rects);
		if (by_mouse == 1) {
			if (key == 8) {
				sel = 1;
				key = 1;
			} else {
				sel = key < 8 ? key : -1;
				key = sel == -1 ? 5 : 3;
			}
		}
		switch (key) {
		case 2:
			if (sel == -1)
				sel = LAST_OPTION;
			else
				sel--;
			break;
		case 4:
			if (sel == -1)
				sel = 0;
			else if (sel < LAST_OPTION)
				sel++;
			else
				sel = -1;
			break;
		case 1:
		case 3:
			changed = 1;
			i = key == 1 ? -1 : 1;
			switch (sel) {
			case 0:
				scen_hdr.sound_mode = (scen_hdr.sound_mode + i + 6) % 6;
				break;
			case 1:
				v = scen_hdr.msg_speed + i;
				if (v >= 0 && v <= 255)
					scen_hdr.msg_speed = v;
				else
					play_sound(0);
				msg_delay = scen_hdr.msg_speed;
				break;
			case 2:
				scen_hdr.difficulty = (scen_hdr.difficulty + i + 3) % 3;
				break;
			case 3:
				scen_hdr.mouse = (scen_hdr.mouse + i + 2) % 2;
				break;
			case 4:
				play_sound(0);
				break;
			case 5:
				clear_lines(win, 0x13, 1, 0x26, 1);
				set_cursor(win, 0x13, 1);
				read_line(win, scen_hdr.dirs[3], 0x13, 7, 0);
				break;
			case 6:
				play_sound(0);
				break;
			case 7:
				play_sound(0);
				break;
			}
			break;
		}
		if (mouse_on == 0 && prev != sel) {
			if (prev == -1) {
				set_cursor(active_window, px, py);
				puts_font(active_window, lbl1, 3);
			} else if (prev < 5)
				draw_option(win, prev, prev, prev < 2 ? 5 : 6);
			else
				draw_option(win, prev, prev - (prev == 5 ? 4 : 3),
				    prev == 5 ? 7 : 4);
		}
	} while (key != 5 || sel != -1);
	if (changed == 1) {
		get_message(0x8d2, errmsg);
		if ((hdr_fd = file_open("SCENARIO.HDR", 2)) == -1)
			die(0x13);
		file_seek(hdr_fd, 0, 0);
		if ((wr = file_write(hdr_fd, &scen_hdr, 0x19e)) == -1)
			base_error_text(errmsg, 0);
		file_close(hdr_fd);
	}
	msg_delay = scen_hdr.msg_speed;
	if (scen_hdr.mouse == had_mouse)
		;			/* on or off, see input_by */
	else if ((hardware & 0x1000) && scen_hdr.mouse == 1) {
		if (mouse_on == 0)
			mouse_show();
		mouse_on = 1;
	} else {
		if (mouse_on == 1)
			mouse_hide();
		mouse_on = 0;
	}
	clear_click();
	close_window(win, 0);
	win_pattern(active_window, 0);
	win_ornament(bottom_win, 0);
}
