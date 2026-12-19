/* screen.c: windows of characters. cells has a byte for each of the 40 x 25 places on the screen: the
 * number of the window it belongs to (1 = top, 0 = none), plus DIRTY when it has to be drawn again. */

#include <string.h>

#include "port.h"
#include "platform.h"
#include "../game/types.h"

#define COLS 40
#define ROWS 25
#define DIRTY 0x80
#define MAX_WIN 33
#define BACKGROUND 8		/* dark gray */

unsigned char screen[SCREEN_SIZE];
int screen_changed;

static unsigned char cells[COLS * ROWS];
static struct window *win_list[MAX_WIN + 1];	/* highest layer first, then 0 */
static unsigned char font0[128][8];		/* one bit per dot */
static unsigned char fonts[4][128][32];		/* four planes of 8 bytes */

int video_init(void)
{
	memset(cells, DIRTY, sizeof cells);
	memset(win_list, 0, sizeof win_list);
	memset(screen, 0, sizeof screen);
	screen_changed = 1;
	return have_mouse ? 0x1001 : 1;	/* EGA and a mouse */
}

void video_done(void)
{
}

void load_font(int fd, int font)
{
	if (font == 0)
		file_read(fd, font0, sizeof font0);
	else
		file_read(fd, fonts[font - 1], sizeof fonts[0]);
}

void set_glyphs(const void *data, int font, int first, int count)
{
	if (font >= 1 && font <= 4 && first >= 0 && first + count <= 128)
		memcpy(fonts[font - 1][first], data, count * 32);
}

/* ---- characters on the screen */

static unsigned char *place(int cell)
{
	screen_changed = 1;
	return screen + cell / COLS * 8 * SCREEN_W + cell % COLS * 8;
}

static void draw_plain(int cell, int ch, int color, int reversed)
{
	static const unsigned char none[8];
	const unsigned char *g = ch < 128 ? font0[ch] : none;
	unsigned char *p = place(cell);
	int x, y;

	for (y = 0; y < 8; y++, p += SCREEN_W)
		for (x = 0; x < 8; x++)
			p[x] = (g[y] >> (7 - x) & 1) != reversed ? color : 0;
}

static void draw_colored(int cell, int ch, int font)
{
	static const unsigned char none[32];
	const unsigned char *g = ch < 128 ? fonts[font >= 1 && font <= 3 ? font - 1 : 3][ch] : none;
	unsigned char *p = place(cell);
	int x, y;

	for (y = 0; y < 8; y++, p += SCREEN_W)
		for (x = 0; x < 8; x++)
			p[x] = (g[y] >> (7 - x) & 1) | (g[y + 8] >> (7 - x) & 1) << 1
			    | (g[y + 16] >> (7 - x) & 1) << 2 | (g[y + 24] >> (7 - x) & 1) << 3;
}

/* A character as the windows keep it: code, then font (1-4) or 16 * color. */
static void draw_char(int cell, const unsigned char *c)
{
	if (c[1] & 15)
		draw_colored(cell, c[0], c[1] & 15);
	else
		draw_plain(cell, c[0], c[1] >> 4, 0);
}

static void draw_page(int cell)
{
	const unsigned char *s = page + cell / COLS * 8 * SCREEN_W + cell % COLS * 8;
	unsigned char *p = place(cell);
	int y;

	for (y = 0; y < 8; y++)
		memcpy(p + y * SCREEN_W, s + y * SCREEN_W, 8);
}

/* ---- the list of windows */

/* Number of a window, or 0. */
static int win_number(const struct window *win)
{
	int i;

	for (i = 0; win_list[i]; i++)
		if (win_list[i] == win)
			return i + 1;
	return 0;
}

/* The place of a window with its frame. */
static void win_bounds(const struct window *win, int *x, int *y, int *w, int *h)
{
	*x = win->x - (win->frame[3] != 0);
	*y = win->y - (win->frame[1] != 0);
	*w = win->w + (win->frame[3] != 0) + (win->frame[4] != 0);
	*h = win->h + (win->frame[1] != 0) + (win->frame[6] != 0);
}

/* Give window n its cells, as far as none above has them. With `below`, also take those of the
 * windows below it. */
static void claim(int n, int below)
{
	int x, y, w, h, i, j, k, c;

	win_bounds(win_list[n - 1], &x, &y, &w, &h);
	for (j = 0; j < h; j++)
		for (i = 0; i < w; i++) {
			k = (y + j) * COLS + x + i;
			if (k < 0 || k >= COLS * ROWS)
				continue;
			c = cells[k] & 0x7f;
			if (c == 0 || (below && c >= n))
				cells[k] = n | DIRTY;
		}
}

/* Give what is free to the windows from number n on. */
static void claim_below(int n)
{
	for (; win_list[n - 1]; n++)
		if (!(win_list[n - 1]->flags & 1))
			claim(n, 0);
}

void win_add(struct window *win)
{
	int i, n;

	for (i = 0; win_list[i] && win_list[i]->layer >= win->layer; i++)
		if (win_list[i] == win)
			return;
	if (win_number(win) || win_list[MAX_WIN - 1])
		return;
	memmove(&win_list[i + 1], &win_list[i], (MAX_WIN - i) * sizeof win_list[0]);
	win_list[i] = win;
	win_list[MAX_WIN] = 0;
	n = i + 1;
	for (i = 0; i < COLS * ROWS; i++)
		if ((cells[i] & 0x7f) >= n)
			cells[i]++;
	if (!(win->flags & 1))
		claim(n, 1);
}

void win_remove(struct window *win)
{
	int i, n = win_number(win);

	if (n == 0)
		return;
	memmove(&win_list[n - 1], &win_list[n], (MAX_WIN + 1 - n) * sizeof win_list[0]);
	for (i = 0; i < COLS * ROWS; i++)
		if ((cells[i] & 0x7f) == n)
			cells[i] = DIRTY;
		else if ((cells[i] & 0x7f) > n)
			cells[i]--;
	claim_below(n);
}

/* Give its cells to the windows below; what is written to it is kept. */
void win_hide(struct window *win)
{
	int i, n = win_number(win);

	win->flags |= 1;
	if (n == 0)
		return;
	for (i = 0; i < COLS * ROWS; i++)
		if ((cells[i] & 0x7f) == n)
			cells[i] = DIRTY;
	claim_below(n + 1);
}

void win_show(struct window *win)
{
	int n = win_number(win);

	win->flags &= ~1;
	if (n)
		claim(n, 1);
}

/* ---- drawing windows */

/* Does the cell have to be drawn, as part of window n? Then it counts as drawn. */
static int due(int cell, int n)
{
	if (cell < 0 || cell >= COLS * ROWS || cells[cell] != (n | DIRTY))
		return 0;
	cells[cell] = n;
	return 1;
}

static void frame_char(int cell, int n, int ch)
{
	if (due(cell, n))
		draw_colored(cell, (unsigned char)ch, 1);
}

/* The frame lies around the window: frame[0-7] are top left, top, top right, left, right, bottom
 * left, bottom, bottom right; 0 = leave out. */
static void draw_frame(const struct window *win, int n)
{
	const char *f = win->frame;
	int x, y, w, h, cell, c, i;

	if (!f[1] && !f[3] && !f[4] && !f[6])
		return;
	win_bounds(win, &x, &y, &w, &h);
	cell = y * COLS + x;
	if (f[1]) {
		h--;
		c = cell;
		i = w - (f[0] != 0) - (f[2] != 0);
		if (f[0])
			frame_char(c, n, f[0]);
		while (i-- > 0)
			frame_char(++c, n, f[1]);
		if (f[2])
			frame_char(++c, n, f[2]);
		cell += COLS;
	}
	if (f[3] || f[4]) {
		if (f[6])
			h--;
		for (i = 0; i < h; i++) {
			if (f[3])
				frame_char(cell, n, f[3]);
			if (f[4])
				frame_char(cell + w - 1, n, f[4]);
			if (i < h - 1)
				cell += COLS;
		}
	}
	if (f[6]) {
		c = cell += COLS;
		i = w - (f[5] != 0) - (f[7] != 0);
		if (f[5])
			frame_char(c, n, f[5]);
		while (i-- > 0)
			frame_char(++c, n, f[6]);
		if (f[7])
			frame_char(++c, n, f[7]);
	}
}

/* Draw the cells that are out of date, then the frame. */
void win_draw(struct window *win)
{
	int n = win_number(win), x, y, cell;

	if (n == 0)
		return;
	for (y = 0; y < win->h; y++)
		for (x = 0; x < win->w; x++) {
			cell = (win->y + y) * COLS + win->x + x;
			if (due(cell, n)) {
				if (win->flags & 2)
					draw_page(cell);
				else
					draw_char(cell, win->cells[y * win->w + x]);
			}
		}
	draw_frame(win, n);
}

/* Draw what is out of date, windows and background. */
void redraw_all(void)
{
	int i, y;
	unsigned char *p;

	for (i = 0; win_list[i]; i++)
		win_draw(win_list[i]);
	for (i = 0; i < COLS * ROWS; i++)
		if (cells[i] == DIRTY) {
			p = place(i);
			for (y = 0; y < 8; y++)
				memset(p + y * SCREEN_W, BACKGROUND, 8);
			cells[i] = 0;
		}
}

/* ---- text */

/* Store a character at the cursor and move on. After the last place comes the first. Returns the
 * cell of the screen if it can be seen, or -1. */
static int put(struct window *win, int ch, int how)
{
	int n = win_number(win), cell = -1, i;

	if (n) {
		i = win->cy * win->w + win->cx;
		if (!(win->flags & 2) && i < win->w * win->h) {
			win->cells[i][0] = ch;
			win->cells[i][1] = how;
		}
		i = (win->y + win->cy) * COLS + win->x + win->cx;
		if (!(win->flags & 1) && i < COLS * ROWS && (cells[i] & 0x7f) == n)
			cell = i;
	}
	if (++win->cx >= win->w) {
		win->cx = 0;
		if (++win->cy >= win->h)
			win->cy = 0;
	}
	return cell;
}

/* color < 0: reversed. The window keeps it as a plain one, so it is marked to be drawn again. */
void win_putc(struct window *win, int ch, int color)
{
	int reversed = color < 0, cell;

	if (reversed)
		color = -color;
	cell = put(win, ch, color << 4);
	if (cell >= 0) {
		draw_plain(cell, ch & 255, color & 15, reversed);
		cells[cell] = (cells[cell] & 0x7f) | (reversed ? DIRTY : 0);
	}
}

void putc_font(struct window *win, int ch, int font)
{
	int cell = put(win, ch, font);

	if (cell >= 0) {
		draw_colored(cell, ch & 255, font & 255);
		cells[cell] &= 0x7f;
	}
}

void win_puts(struct window *win, const char *str, int color)
{
	while (*str)
		win_putc(win, (unsigned char)*str++, color);
}

void puts_font(struct window *win, const char *str, int font)
{
	while (*str)
		putc_font(win, (unsigned char)*str++, font);
}

void win_clear(struct window *win)
{
	win_fill(win, ' ', 0, 0);
}

/* font: 0 for the plain font in that color */
void win_fill(struct window *win, int ch, int font, int color)
{
	int i, n = win_number(win);

	if (n == 0)
		return;
	win->cx = 0;
	win->cy = 0;
	for (i = 0; i < COLS * ROWS; i++)
		if ((cells[i] & 0x7f) == n)
			cells[i] |= DIRTY;
	if (win->flags & 2)
		return;
	for (i = 0; i < win->w * win->h; i++) {
		win->cells[i][0] = ch;
		win->cells[i][1] = font ? font : color << 4;
	}
}

/* ---- the mouse pointer */

void draw_pointer(unsigned char *picture, int x, int y)
{
	/* plane 1 is empty */
	static const unsigned short p0[11] = { 0, 0x7f00, 0x4300, 0x6600, 0x4c00, 0x5e00, 0x7700, 0x6380, 0x1c0, 0xe0, 0x40 };
	static const unsigned short p2[11] = { 0, 0x7f00, 0x7f00, 0x5e00, 0x7c00, 0x7e00, 0x7700, 0x6380, 0x1c0, 0xe0, 0x40 };
	static const unsigned short p3[11] = { 0, 0, 0x1d00, 0x0a00, 0, 0x200, 0x1100, 0x2080, 0x40, 0x20, 0 };
	static const unsigned short mask[12] = { 0xff80, 0xff80, 0xff80, 0xff00, 0xff00, 0xff80, 0xffc0, 0xffe0, 0xe7f0, 0x3f0, 0x1f0, 0xe0 };
	int i, j, b;

	x /= 2;
	for (j = 0; j < 12 && y + j < SCREEN_H; j++)
		for (i = 0; i < 16 && x + i < SCREEN_W; i++) {
			b = 15 - i;
			if (mask[j] >> b & 1)
				picture[(y + j) * SCREEN_W + x + i] = j > 10 ? 0 :
				    (p0[j] >> b & 1) | (p2[j] >> b & 1) << 2 | (p3[j] >> b & 1) << 3;
		}
}
