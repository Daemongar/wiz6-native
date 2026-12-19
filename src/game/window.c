#include "game.h"

/* WROOT: text windows */
struct window *open_window(int x, int y, int w, int h, int layer, int style, int flags, int refresh)
{
	struct window *win;
	int size;
	int i;

	size = (flags & 2) ? 0 : w * 2 * h;
	win = calloc(1, sizeof(struct window) + size);
	if (win == 0)
		die(11);
	win->w = w;
	win->h = h;
	win->x = x;
	win->y = y;
	win->layer = layer;
	win->flags = flags;
	win->cx = 0;
	win->cy = 0;
	if (style == -1) {
		memset(win->frame, 0, 8);
	} else if (style == -2) {
		win->frame[0] = 0x1b;
		win->frame[1] = 0x1b;
		win->frame[2] = 0x1c;
		win->frame[3] = 0x1b;
		win->frame[4] = 0x1c;
		win->frame[5] = 0x1b;
		win->frame[6] = 0x1b;
		win->frame[7] = 0x1c;
	} else if (style == -3) {
		win->frame[0] = 0x1a;
		win->frame[1] = 0x1b;
		win->frame[2] = 0x1b;
		win->frame[3] = 0x1a;
		win->frame[4] = 0x1b;
		win->frame[5] = 0x1a;
		win->frame[6] = 0x1b;
		win->frame[7] = 0x1b;
	} else if (style == -4) {
		memset(win->frame, 0, 8);
		win->frame[2] = 0x1c;
		win->frame[4] = 0x1c;
		win->frame[7] = 0x1c;
	} else if (style == -5) {
		memset(win->frame, 0, 8);
		win->frame[0] = 0x23;
		win->frame[1] = 0x23;
		win->frame[2] = 0x23;
	} else {
		for (i = 0; i < 8; i++)
			win->frame[i] = style + i;
	}
	win_add(win);
	if (!(flags & 2))
		win_clear(win);
	if (refresh)
		redraw_all();
	return win;
}

void close_window(struct window *win, int refresh)
{
	win_remove(win);
	free(win);
	if (refresh)
		redraw_all();
}

void win_wipe(struct window *win, int draw)
{
	win_clear(win);
	if (draw)
		win_draw(win);
}

void set_cursor(struct window *win, int col, int row)
{
	win->cx = col % win->w;
	win->cy = row % win->h;
}

void clear_lines(struct window *win, int col, int row, int endcol, int endrow)
{
	char buf[80];

	memset(buf, ' ', 80);
	buf[endcol - col + 1] = 0;
	for (; row <= endrow; row++) {
		set_cursor(win, col, row);
		win_puts(win, buf, 0);
	}
}

void pad_to(struct window *win, int col, int n)
{
	if (n >= 16) {
		while (win->cx < col)
			putc_font(win, ' ', n - 15);
	} else {
		while (win->cx < col)
			win_putc(win, ' ', 1);
	}
}

void newline(struct window *win)
{
	win->cx = 0;
	win->cy = (unsigned char)(win->cy + 1) % win->h;
}

void reverse(char *s)
{
	int j;
	int c, i;

	for (i = 0, j = text_len(s) - 1; i < j; i++, j--) {
		c = s[i];
		s[i] = s[j];
		s[j] = c;
	}
}

void long_text(int n, char *buf)
{
	int sign;
	int i;

	if ((sign = n) < 0)
		n = -n;
	i = 0;
	do {
		buf[i++] = n % 10 + '0';
	} while ((n /= 10) > 0);
	if (sign < 0)
		buf[i++] = '-';
	buf[i] = 0;
	reverse(buf);
}

void int_text(int n, char *buf)
{
	long_text(n, buf);
}

void print_long(struct window *win, int n, int width, int color)
{
	char buf[80];

	long_text(n, buf);
	while (text_len(buf) - width < 0) {
		if (color >= 16)
			putc_font(win, ' ', color - 15);
		else
			win_putc(win, ' ', color);
		width--;
	}
	if (color >= 16)
		puts_font(win, &buf[text_len(buf) - width], color - 15);
	else
		win_puts(win, &buf[text_len(buf) - width], color);
}

void print_int(struct window *win, int n, int width, int color)
{
	print_long(win, n, width, color);
}

void str_subst(unsigned char *s, char *rep, char ch)
{
	int k;
	char buf[80];
	int i, j;

	i = 0;
	k = 0;
	while (s[i]) {
		if (s[i] == ch) {
			j = 0;
			while (rep[j]) {
				buf[k] = rep[j];
				k++;
				j++;
			}
			ch = 0;
			i++;
		} else {
			buf[k] = s[i];
			k++;
			i++;
		}
	}
	buf[k] = 0;
	strcpy(s, buf);
}
