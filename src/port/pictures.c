/* pictures.c: full screens, pictures of monsters, and the pieces of the maze view. They are put
 * together on a hidden page, and show_rect copies that to the screen. In the files the dots are in
 * four planes: a bit of the color in each. */

#include <string.h>

#include "port.h"
#include "platform.h"
#include "../game/types.h"

#define VIEW_END (144 * SCREEN_W)	/* frames aren't drawn below the maze view */
#define CLEAR 15			/* see-through color of the frames */
#define PLANE 0x2000			/* of a full screen */

unsigned char page[SCREEN_SIZE];

/* Pictures in ten slots, as in the file. A big one runs on into the next slots, and full screens
 * go to slot 5. */
static unsigned char slots[0x1c000 + 0x1000];
static const int slot_at[11] = {
	0, 0x1800, 0x3400, 0x6000, 0x7000, 0xd000, 0x13000, 0x19000, 0x1a000, 0x1b000, 0x1c000
};

/* MAZEDATA: the number of shapes and of places, then 5 bytes for each shape (16 * start, start,
 * width in bytes, height) and for each place (shape, column, line, first column, columns), then
 * the shapes. */
static unsigned char pieces[0x20000];

static int u16(const unsigned char *p)
{
	return p[0] | p[1] << 8;
}

/* The color of dot x (0 is left) in the four planes at p, `step` bytes apart. */
static int dot(const unsigned char *p, int step, int x)
{
	int b = 7 - x;

	return (p[0] >> b & 1) | (p[step] >> b & 1) << 1 | (p[2 * step] >> b & 1) << 2
	    | (p[3 * step] >> b & 1) << 3;
}

/* ---- full screens */

void load_screen(int fd)
{
	const unsigned char *p = slots + slot_at[5];
	int i, j;

	if (fd >= 0)
		file_read(fd, slots + slot_at[5], 4 * PLANE);
	for (i = 0; i < SCREEN_SIZE / 8; i++)
		for (j = 0; j < 8; j++)
			page[i * 8 + j] = dot(p + i, PLANE, j);
}

void fill_rect(const struct window *win, int byte)
{
	int x, y;

	for (y = win->y * 8; y < (win->y + win->h) * 8; y++)
		for (x = win->x * 8; x < (win->x + win->w) * 8; x++)
			page[y * SCREEN_W + x] = byte >> (7 - x % 8) & 1 ? 15 : 0;
}

void show_rect(const struct window *win)
{
	int y, at;

	for (y = win->y * 8; y < (win->y + win->h) * 8; y++) {
		at = y * SCREEN_W + win->x * 8;
		memcpy(screen + at, page + at, win->w * 8);
	}
	screen_changed = 1;
	host->drawn(win->w * win->h);
}

/* ---- pictures */

/* The file is in runs: n bytes as they are, or (n > 128) one byte 256 - n times; 0 ends it. No run
 * goes over the end of a block of 4 KB. */
void unpack_pic(int fd, int slot)
{
	unsigned char buf[4096], *to = slots + slot_at[slot];
	int i = sizeof buf, n, same;

	file_seek(fd, 0, 0);
	for (;;) {
		if (i >= (int)sizeof buf - 1) {
			memset(buf, 0, sizeof buf);
			file_read(fd, buf, sizeof buf);
			i = 0;
		}
		n = buf[i++];
		if (n == 0)
			break;
		same = n > 127;
		if (same)
			n = 256 - n;
		if (i + (same ? 1 : n) > (int)sizeof buf || to + n > slots + sizeof slots)
			break;
		if (same)
			memset(to, buf[i++], n);
		else {
			memcpy(to, buf + i, n);
			i += n;
		}
		to += n;
	}
}

/* Draw frames of a picture on top of each other, their numbers ending with 0. left and right: the
 * edges, in dots. flip: 1 mirrored, 2 upside down. direct: on the screen instead of the hidden
 * page. The size is that of the first frame. A frame has 24 bytes at the start of the file: where its
 * tiles are, width and height in tiles, and a bit for each tile that isn't empty. */
void put_frames(int slot, int x, int y, int left, int right, int flip, int direct, const char *frames)
{
	unsigned char pic[64 * 64 * 4], *tile;
	const unsigned char *data = slots + slot_at[slot], *f, *end = slots + sizeof slots;
	int w, h, tx, ty, i, j, c, px, at, n;

	f = data + ((unsigned char)frames[0] - 1) * 24;
	if (f < data || f + 24 > end)
		return;
	w = f[2];
	h = f[3];
	if (w * h == 0 || w * h > (int)sizeof pic / 64)
		return;
	memset(pic, CLEAR, w * h * 64);
	for (; *frames; frames++) {
		f = data + ((unsigned char)*frames - 1) * 24;
		if (f + 24 > end)
			continue;
		tile = (unsigned char *)data + u16(f);
		for (n = 0; n < w * h; n++) {
			if (n / 8 + 4 >= 24 || !(f[4 + n / 8] >> (n % 8) & 1))
				continue;
			if (tile + 32 > end)
				break;
			tx = n % w;
			ty = n / w;
			for (j = 0; j < 8; j++)
				for (i = 0; i < 8; i++)
					if ((c = dot(tile + j, 8, i)) != CLEAR)
						pic[(ty * 8 + j) * w * 8 + tx * 8 + i] = c;
			tile += 32;
		}
	}
	for (j = 0; j < h * 8; j++)
		for (i = 0; i < w * 8; i++) {
			px = x + i;
			at = (y + j) * SCREEN_W + px;
			/* the test is for the eight dots that start at at - i % 8 */
			if (at - i % 8 - (x & 7) < 0 || at - i % 8 - (x & 7) >= VIEW_END)
				continue;
			if (at < 0 || at >= SCREEN_SIZE)
				continue;
			c = CLEAR;
			if (px >= left && px < right)
				c = pic[(flip & 2 ? h * 8 - 1 - j : j) * w * 8 + (flip & 1 ? w * 8 - 1 - i : i)];
			if (direct) {
				screen[at] = c == CLEAR ? page[at] : c;
				screen_changed = 1;
			} else if (c != CLEAR)
				page[at] = c;
		}
}

/* ---- the maze view */

void load_pieces(int fd)
{
	file_read(fd, pieces, sizeof pieces);
}

/* Draw a piece. mix: with what is there, by or. mirror: -1, or draw it mirrored, at the place of
 * that other piece. */
void draw_piece(int piece, int mix, int mirror)
{
	const unsigned char *shapes = pieces + 4, *places = shapes + u16(pieces) * 5;
	const unsigned char *data = places + u16(pieces + 2) * 5, *place, *shape, *row;
	int cols, size, at, i, j, k, c;

	place = places + piece * 5;
	shape = shapes + place[0] * 5;
	if (mirror != -1)
		place = places + mirror * 5;
	cols = place[4];
	size = shape[3] * shape[4];
	at = (place[2] * 40 + (signed char)place[1] + place[3]) * 8;
	data += u16(shape) * 16 + shape[2];
	for (j = 0; j < shape[4]; j++, at += SCREEN_W) {
		row = data + j * shape[3];
		for (i = 0; i < cols * 8; i++) {
			k = mirror == -1 ? place[3] * 8 + i : (shape[3] - place[3]) * 8 - 1 - i;
			if (row + k / 8 + 3 * size >= pieces + sizeof pieces || at + i < 0 || at + i >= SCREEN_SIZE)
				continue;
			c = dot(row + k / 8, size, k % 8);
			page[at + i] = mix ? page[at + i] | c : c;
		}
	}
}
