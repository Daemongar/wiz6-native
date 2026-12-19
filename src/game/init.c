#include "game.h"

/* The start, the title pictures, and the end of the party. */

int init_main(void)
{
	switch (game_state) {
	case 0:
		startup();
		break;
	case 1:
		title();
		break;
	case 8:
		graveyard();
		break;
	case 2:
		setup_screen();
		break;
	}
	return 0;
}

/* File loading */
void load_file(char *name, int font)
{
	int fd;

	if ((fd = file_open(name, 0)) == -1)
		die(3);
	load_font(fd, font);
	file_close(fd);
}

void load_mazedata(char *name)
{
	int fd;

	if ((fd = file_open(name, 0)) == -1)
		die(4);
	load_pieces(fd);
	file_close(fd);
}

void read_file_into(char *name, void *buf, unsigned len)
{
	int fd;

	if ((fd = file_open(name, 0)) == -1)
		die(6);
	file_read(fd, buf, len);
	file_close(fd);
}

void load_misc(char *name)
{
	int fd;

	if ((fd = file_open(name, 0)) == -1)
		die(6);
	read_tree(fd);
	file_close(fd);
}

void init_load_monster_pic(int mon, int slot)
{
	int i;
	char name[20];

	db_io(8, &picslots[slot], mon, 0);
	strcpy(name, "MON00.PIC");
	name[3] = mon / 10 + '0';
	name[4] = mon % 10 + '0';
	if ((pic_fd = file_open(name, 0)) == -1)
		die(9);
	unpack_pic(pic_fd, slot);
	file_close(pic_fd);
	for (i = 0; i <= picslots[slot].n; i++) {
		slot_pic[slot + i] = mon;
		slot_busy[slot + i] = 1;
	}
}

void load_sounds(int n)
{
	char name[20];
	int fd, i;

	for (i = 0; i < n; i++) {
		db_io(9, &sounds[i], i, 0);
		if (sounds[i].len > 0) {
			strcpy(name, "SOUND00.SND");
			name[5] = i / 10 + '0';
			name[6] = i % 10 + '0';
			if ((fd = file_open(name, 0)) == -1)
				die(10);
			if (read_sound(fd, sounds[i].len, i))
				die(11);
			file_close(fd);
		}
	}
}

/* Credits / title screens */
void show_credits(void)
{
	struct window *win;
	int fd;

	if ((fd = file_open("CREDITS.PIC", 0)) == -1)
		die(3);
	unpack_pic(fd, 0);
	file_close(fd);
	win = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	fill_rect(win, 0);
	init_draw_glyph(10, 0x54, 0x34);
	init_draw_glyph(11, 0x54, 0x54);
	show_rect(win);
	close_window(win, 0);
}

void startup(void)
{
	int i;

	full_win = 0;
	active_window = 0;
	if ((hdr_fd = file_open("SCENARIO.HDR", 0)) == -1)
		die(1);
	file_read(hdr_fd, &scen_hdr, 0x19e);
	file_close(hdr_fd);
	text_delay = 16;
	msg_delay = scen_hdr.msg_speed;
	hardware = video_init();
	mouse_on = (hardware & 0x1000) && scen_hdr.mouse == 1;
	if (mouse_on)
		mouse_show();
	mouse_click = 0;
	load_file("WFONT0.EGA", 0);
	load_file("WFONT1.EGA", 1);
	load_file("WFONT2.EGA", 2);
	load_file("WFONT3.EGA", 3);
	load_file("WFONT4.EGA", 4);
	load_mazedata("MAZEDATA.EGA");
	show_credits();
	read_file_into("MASTER.HDR", &master, 0x42);
	read_file_into("DISK.HDR", &disk_hdr, 700);
	read_file_into("MSG.HDR", &msg_hdr, sizeof(msg_hdr));
	read_file_into("PCFILE.DBS", &pcfile, sizeof(pcfile));
	load_misc("MISC.HDR");
	if ((msg_fd = file_open("MSG.DBS", 0)) == -1)
		die(7);
	msg_cur_page = -1;
	for (msg_cache_next = 0; msg_cache_next < 4; msg_cache_next++)
		msg_cache_tag[msg_cache_next] = -1;
	msg_cache_next = 0;
	if ((db_fd = file_open("SCENARIO.DBS", 0)) == -1)
		die(8);
	load_sounds(14);
	for (i = 0; i < 14; i++) {
		map_store[i] = calloc(1, sizeof(struct maze));
		event_store[i] = calloc(1, sizeof(struct mevents));
		if (map_store[i] == 0 || event_store[i] == 0)
			die(0x14);
	}
	check_passed = 0;
	game_state = 1;
}

void show_picture(char *name, int show)
{
	int fd;

	full_win = open_window(0, 0, 0x28, 0x19, 1, -1, 2, 0);
	if ((fd = file_open(name, 0)) == -1)
		die(0xc);
	fill_rect(full_win, 0);
	load_screen(fd);
	file_close(fd);
	if (show)
		show_rect(full_win);
}

void init_draw_glyph(char ch, int x, int y)
{
	char s[10];

	s[0] = ch;
	s[1] = 0;
	put_frames(0, x, y, 0, 0x13f, 0, 0, s);
}

int init_wait_enter(int n)
{
	n *= 10;
	while (n > 0) {
		if (key_ready(1) && read_key(1) == '\r')
			return 1;
		wait_short();
		n--;
	}
	return 0;
}

void title(void)
{
	int t, fd, j, y;
	int glyph[10], x[10], start[10], ytop[10], ystop[10];
	int waiting, key, abort;

	flush_keys();
	load_music(0x27);
	if ((fd = file_open("CREDITS.PIC", 0)) == -1)
		die(9);
	unpack_pic(fd, 0);
	file_close(fd);
	show_picture("TITLEPAG.EGA", 0);
	abort = 0;
	play_sound(4);
	if (abort == 0)
		abort += init_wait_enter(2);
	play_sound(0xd);
	fill_rect(full_win, 0);
	init_draw_glyph(0xd, 0x5b, 0x34);
	init_draw_glyph(9, 0x6b, 0x52);
	show_rect(full_win);
	if (abort == 0)
		abort += init_wait_enter(0x48);
	key = 0;
	load_screen(-1);
	show_rect(full_win);
	play_sound(0xe);
	if (abort == 0)
		abort += init_wait_enter(10);
	play_sound(6);
	init_draw_glyph(7, 0x4c, 0x43);
	init_draw_glyph(8, 0x4c, 0x63);
	show_rect(full_win);
	play_sound(7);
	if (abort == 0)
		abort += init_wait_enter(10);
	glyph[0] = 7; x[0] = 0x4c; start[0] = 0; ytop[0] = 0x43; ystop[0] = 3;
	glyph[1] = 8; x[1] = 0x4c; start[1] = 0; ytop[1] = 0x63; ystop[1] = 0x23;
	glyph[2] = 0xc; x[2] = 8; start[2] = 0; ytop[2] = 0xd; ystop[2] = 0xd;
	glyph[3] = 1; x[3] = 0x14; start[3] = 4; ytop[3] = 0x90; ystop[3] = 0xd;
	glyph[4] = 2; x[4] = 0x14; start[4] = 0x24; ytop[4] = 0x90; ystop[4] = 0xd;
	glyph[5] = 3; x[5] = 0x14; start[5] = 0x3c; ytop[5] = 0x90; ystop[5] = 0xd;
	glyph[6] = 4; x[6] = 0x14; start[6] = 0x58; ytop[6] = 0x90; ystop[6] = 0xd;
	glyph[7] = 5; x[7] = 0x14; start[7] = 0x78; ytop[7] = 0x90; ystop[7] = 0xd;
	glyph[8] = 6; x[8] = 0xe; start[8] = 0x98; ytop[8] = 0x90; ystop[8] = 0x50;
	waiting = abort == 0 ? 1 : 0;
	for (t = 0; waiting && t < start[7] + ytop[7] - ystop[7]; t += 2) {
		load_screen(-1);
		for (j = 8; j >= 0; j--) {
			if (start[j] <= t) {
				y = ytop[j] - (t - start[j]);
				if ((j < 3 || j == 8) && ystop[j] > y)
					y = ystop[j];
				if (ystop[j] <= y)
					init_draw_glyph(glyph[j], x[j], y);
			}
		}
		show_rect(full_win);
		if (any_click())
			waiting = 0;
		if (key_ready(1)) {
			key = (unsigned char)read_key(1);
			waiting = 0;
		}
	}
	load_screen(-1);
	init_draw_glyph(7, 0x4c, 3);
	init_draw_glyph(8, 0x4c, 0x23);
	init_draw_glyph(6, 0xe, 0x50);
	show_rect(full_win);
	close_window(full_win, 0);
	game_state = 2;
	if (waiting) {
		while (key_ready(1) == 0 && any_click() == 0)
			;
	} else
		delay(0x1c);
	flush_keys();
}

void graveyard(void)
{
	if (events)
		free(events);
	if (maze)
		free(maze);
	nparty = 0;
	close_window(cmd_win, 0);
	close_window(title_win, 0);
	close_window(view_win, 0);
	close_window(full_win, 0);
	close_window(msg_win, 0);
	close_window(left_win, 0);
	close_window(right_win, 0);
	close_window(active_window, 0);
	close_window(bottom_win, 0);
	load_music(0x22);
	show_picture("GRAVEYRD.EGA", 1);
	play_sound(0xe);
	wait_sound();
	close_window(full_win, 0);
	game_state = 2;
	flush_keys();
	while (key_ready(1) == 0 && any_click() == 0)
		;
	flush_keys();
}

void setup_screen(void)
{
	int i, j;

	for (j = 0; j < 10; j++) {
		slot_pic[j] = 0xff;
		slot_busy[j] = 0;
	}
	init_load_monster_pic(3, 0);
	init_load_monster_pic(1, 1);
	init_load_monster_pic(2, 2);
	init_load_monster_pic(7, 3);
	init_load_monster_pic(4, 7);
	init_load_monster_pic(5, 8);
	init_load_monster_pic(6, 9);
	show_picture("DRAGONSC.EGA", 0);
	msg_win = open_window(0, 0x13, 0x28, 5, 4, -1, 0, 0);
	win_fill(msg_win, 0x1a, 3, 0);
	left_win = open_window(1, 5, 7, 0xc, 6, -2, 0, 0);
	win_fill(left_win, 0x20, 3, 0);
	right_win = open_window(0x20, 5, 7, 0xc, 7, -3, 0, 0);
	win_fill(right_win, 0x20, 3, 0);
	active_window = open_window(0, 0x12, 0x28, 1, 0xe, -1, 0, 0);
	win_pattern(active_window, 0);
	bottom_win = open_window(0, 0x18, 0x28, 1, 3, -1, 0, 0);
	win_pattern(bottom_win, 0);
	view_win = open_window(9, 4, 0x16, 0xe, 2, -1, 2, 0);
	title_win = open_window(2, 0, 0x24, 3, 5, -1, 2, 0);
	msg_cur_page = -1;
	nparty = 0;
	for (i = 0; i < 6; i++)
		roster_id[i] = -1;
	for (j = 0; j < 3; j++) {
		slot_pic[j + 4] = 0xff;
		slot_busy[j + 4] = 0;
	}
	fight_mon = 0;
	game_state = 4;
	show_rect(full_win);
}
