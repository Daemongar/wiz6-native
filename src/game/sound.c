#include "game.h"

/* Sound effects and centred text */
void play_sound(int n)
{
	int id, vol;

	vol = sounds[n].vol;
	switch (scen_hdr.sound_mode) {
	case 1:
		if (is_bump(n))
			vol /= 2;
		break;
	case 2:
		if (is_bump(n))
			return;
		break;
	case 3:
		vol /= 2;
		break;
	case 4:
		vol /= 2;
		if (is_bump(n))
			return;
		break;
	case 5:
		return;
	}
	id = n;
	if (sounds[n].len == 0)
		id = sounds[n].data;
	start_sound(id, sounds[n].slow, vol, sounds[n].mode);
}

void center_text(struct window *win, char *str, int row, int color)
{
	set_cursor(win, 20 - (text_len(str) + 1) / 2, row);
	if (color >= 16)
		puts_font(win, str, color - 15);
	else
		win_puts(win, str, color);
}

void clear_click(void)
{
	mouse_click = 0;
}

int mouse_rect(struct rect *p)
{
	int r;

	r = 0;
	clear_click();
	if (mouse_on == 1) {
		r = mouse_poll(p);
		mouse_click = r < 0;
	}
	return r < 0 ? -r : r;
}

void set_rect(int i, char a, char b, char c, char d)
{
	click_rects[i].x1 = a;
	click_rects[i].y1 = b;
	click_rects[i].x2 = c;
	click_rects[i].y2 = d;
}

int any_click(void)
{
	if (mouse_on == 1) {
		set_rect(0, 0, 0, 0x27, 0x18);
		set_rect(1, 0xff, 0, 0, 0);
		mouse_rect(click_rects);
		return mouse_click;
	}
	return 0;
}

/* The game doesn't show what is selected while the mouse is on. So turn it off with the first arrow
 * key, and on again when the mouse moves, unless the options say that there is none. */
void input_by(int mouse)
{
	if (scen_hdr.mouse != 1 || mouse == mouse_on)
		return;
	mouse_on = mouse;
	if (mouse)
		mouse_show();
	else
		mouse_hide();
}
