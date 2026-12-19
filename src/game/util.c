#include "game.h"

/* WROOT: timing, random numbers, window decoration */
void delay(int n)
{
	n *= 10;
	while (n > 0) {
		if (key_ready(1) && read_key(1) == '\r')
			return;
		wait_short();
		n--;
	}
}

int rnd(int n)
{
	return n > 0 ? rand16() % n : 0;
}

void win_pattern(struct window *win, int nolock)
{
	if (nolock == 0)
		win_hide(win);
	win_fill(win, win == active_window ? (unsigned char)0x1c : (unsigned char)0x1e, 3, 0);
	win_draw(win);
	if (nolock == 0)
		win_show(win);
}

void win_ornament(struct window *win, int nolock)
{
	if (nolock == 0)
		win_hide(win);
	set_cursor(win, 0x13, 0);
	putc_font(win, win == active_window ? (unsigned char)0x1d : (unsigned char)0x1f, 3);
	if (nolock == 0)
		win_show(win);
}

int is_bump(int n)
{
	return n >= 10 && n <= 12 ? 1 : 0;
}
