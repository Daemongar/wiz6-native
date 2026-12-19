/* input.c: keys and the mouse, as the game asks for them. */

#include "port.h"
#include "platform.h"
#include "../game/types.h"

const struct host *host;

static int pending = -1;		/* a key that is there, but not accepted yet */
static int click_button, click_x, click_y;
int mouse_x, mouse_y;
int have_mouse = 1;
int pointer_on;

static int accepts(int kind, int key)
{
	if (kind == 0)
		return 1;
	if (key == 8 || key == 13 || key == 27)
		return 1;
	if (kind == 2)
		return key >= '0' && key <= '9';
	return (key >= 9 && key <= 11) || (key >= ' ' && key < 0x60);
}

/* Take a key from the host. Returns 0 for one the game doesn't know. */
static int take(void)
{
	int key = host->take();

	if (key >= 'a' && key <= 'z')
		return key - 'a' + 'A';
	if (key)
		return key;
	switch (host->take()) {
	case KEY_LEFT:
		return 8;
	case KEY_UP:
		return 9;
	case KEY_RIGHT:
		return 10;
	case KEY_DOWN:
		return 11;
	}
	return 0;
}

/* Is there a key of this kind? Others are thrown away. Waiting for a key makes the random numbers
 * random. */
int key_ready(int kind)
{
	next_seeds();
	for (;;) {
		if (pending > 0) {
			if (accepts(kind, pending))
				return 1;
			pending = -1;
		}
		if (!host->poll())
			return 0;
		if (kind == 0)
			return 1;
		pending = take();
	}
}

char read_key(int kind)
{
	int key;

	for (;;) {
		if (pending > 0) {
			key = pending;
			pending = -1;
			if (accepts(kind, key))
				return key;
		}
		if (kind == 0)
			return host->take();
		pending = take();
	}
}

void flush_keys(void)
{
	pending = -1;
	while (host->poll())
		if (host->take() == 0)
			host->take();
	click_button = 0;
}

void wait_tenth(void)
{
	host->wait(110000);
}

void wait_short(void)
{
	host->wait(1000);
}

/* The original shows the next reading at once, so how fast they change, and how fast the member who forces a
 * door gets tired, depends on the computer: 15 ms in DOSBox with its usual 3000 cycles, 2 ms with 30000. This is
 * slow enough to see them. A key that is pressed meanwhile counts for the reading that is on the screen. */
void wait_gauge(void)
{
	host->wait(50000);
}

void mouse_show(void)
{
	pointer_on = 1;
}

void mouse_hide(void)
{
	pointer_on = 0;
}

void mouse_clicked(int button)
{
	click_button = button;
	click_x = mouse_x;
	click_y = mouse_y;
}

/* Number of the rectangle the mouse is in, from 1, or 0; negative after a click. The list of
 * rectangles (first column and row, last column and row) ends with 255. */
int mouse_poll(const struct rect *rects)
{
	int clicked, x, y, i;

	if (!pointer_on)
		return 0;
	clicked = click_button;
	click_button = 0;
	x = (clicked ? click_x : mouse_x) / 16;
	y = (clicked ? click_y : mouse_y) / 8;
	for (i = 0; rects[i].x1 != 255; i++)
		if (x >= rects[i].x1 && y >= rects[i].y1 && x <= rects[i].x2 && y <= rects[i].y2)
			return clicked ? -(i + 1) : i + 1;
	return 0;
}
