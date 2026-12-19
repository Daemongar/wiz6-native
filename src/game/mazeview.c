#include "game.h"

/* The maze view. */

/* Region i if the place is in it, or -1. */
int in_region(int i, int x, int y)
{
	if (i >= 0 && i < 12 && maze->ox[i] <= x && maze->ox[i] + 7 >= x
	    && maze->oy[i] <= y && maze->oy[i] + 7 >= y)
		return i;
	return -1;
}

/* Find the region of a place, and where it is inside. The regions pz and last_region are tried first.
 * Returns 1 if there is none. */
int locate(int *px, int *py, int *pz, int x, int y)
{
	int i, r;

	if ((r = in_region(*pz, x, y)) == -1 && (r = in_region(last_region, x, y)) == -1)
		for (i = 0; (r = in_region(i, x, y)) == -1; i++)
			if (i == 11)
				return 1;
	*px = x - maze->ox[r];
	*py = y - maze->oy[r];
	*pz = r;
	last_region = r;
	return 0;
}

int find_event(int x, int y, int z, int i)
{
	if (i < 0) {			/* no event yet */
		if (z != 0 || x != 0 || y != 0)
			return -1;
		i = 0;
	}
	for (; i < 0x90; i++) {
		if (events->z[i] != z)
			return -1;
		if (events->x[i] == x && events->y[i] == y && events->kind[i] > 0
		    && get_bit(event_bits[game_state_arg], events->flag[i]) == 0)
			return i;
	}
	return -1;
}

int south_wall(int a, int b, int x, int y, int z)
{
	if (locate(&x, &y, &z, a, b - 1) != 0)
		return game_state_arg != 10 && game_state_arg != 12 ? 2 : 0;
	return get_field(maze->north, z * 64 + y * 8 + x, 2);
}

int west_wall(int a, int b, int x, int y, int z)
{
	if (locate(&x, &y, &z, a - 1, b) != 0)
		return game_state_arg != 10 && game_state_arg != 12 ? 2 : 0;
	return get_field(maze->east, z * 64 + y * 8 + x, 2);
}

int step_pos(int *px, int *py, int *x, int *y, int *z, int fwd, int side)
{
	switch (cur_facing) {
	case 0:
		*px += fwd;
		*py += side;
		break;
	case 1:
		*px += side;
		*py -= fwd;
		break;
	case 2:
		*px -= fwd;
		*py -= side;
		break;
	case 3:
		*px -= side;
		*py += fwd;
		break;
	}
	return locate(x, y, z, *px, *py);
}

int look_side(int mx, int my, int x, int y, int z, int off)
{
	int r, f, d;
	int bit;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (vdepth == 0 && off == 0)
			back_row = 0;
		if (game_state_arg == 10 || game_state_arg == 12) {
			view_a[vdepth][off + 1] = 1;
			view_b[vdepth][off + 1] = 1;
			return 0;
		}
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (get_bit(maze->pit, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg == 12 && z < 9)
				view_b[vdepth][off + 1] = 1;
			else {
				view_c[vdepth][off + 1] = 1;
				switch (off) {
				case -1:
					vis[0][vdepth] = 0;
					vis[1][vdepth] = 0;
					vis[2][vdepth] = 0;
					break;
				case 0:
					vis[3][vdepth] = 0;
					break;
				case 1:
					vis[4][vdepth] = 0;
					vis[5][vdepth] = 0;
					vis[6][vdepth] = 0;
					break;
				}
				return 0;
			}
			break;
		case 1:
			view_d[vdepth][off + 1] = 1;
			view_a[vdepth][off + 1] = 1;
			break;
		case 2: case 3: case 6: case 11: case 13:
			view_d[vdepth][off + 1] = 1;
			break;
		case 8: case 10:
			view_b[vdepth][off + 1] = 1;
			break;
		}
	}
	if (get_bit(maze->noceil, bit) == 1) {
		switch (game_state_arg) {
		case 0: case 1: case 3: case 4: case 6: case 8:
		case 10: case 11: case 12: case 13:
			view_a[vdepth][off + 1] = 1;
			break;
		}
	}
	r = 0;
	switch (cur_facing) {
	case 0:
		r = get_field(maze->north, bit, 2);
		break;
	case 1:
		r = get_field(maze->east, bit, 2);
		break;
	case 2:
		r = south_wall(mx, my, x, y, z);
		break;
	case 3:
		r = west_wall(mx, my, x, y, z);
		break;
	}
	f = get_field(maze->feature, bit, 4);
	d = get_field(maze->facing, bit, 2);
	if (d == cur_facing || f == 6 || f > 12) {
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 5: r = 14; break;
		case 6:
			view_e[vdepth][off + 1] = 1;
			break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		case 13:
			view_b[vdepth][off + 1] = 1;
			break;
		case 14:
			view_d[vdepth][off + 1] = 1;
			break;
		case 15:
			view_a[vdepth][off + 1] = 1;
			break;
		}
	}
	if (r != 0 && vdepth == 0 && off == 0)
		back_row = 0;
	return r;
}

int face_a(int mx, int my, int x, int y, int z, int off)
{
	int f, d;
	int bit, r;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (game_state_arg == 10 || game_state_arg == 12)
			return 0;
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (get_bit(maze->pit, bit) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg != 12 || z > 8)
				return 0;
			break;
		}
	r = 0;
	switch (cur_facing) {
	case 0:
		r = west_wall(mx, my, x, y, z);
		break;
	case 1:
		r = get_field(maze->north, bit, 2);
		break;
	case 2:
		r = get_field(maze->east, bit, 2);
		break;
	case 3:
		r = south_wall(mx, my, x, y, z);
		break;
	}
	f = get_field(maze->feature, bit, 4);
	d = (get_field(maze->facing, bit, 2) + 1) % 4;
	if (d == cur_facing)
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		}
	return r;
}

int face_b(int mx, int my, int x, int y, int z, int off)
{
	int f, d;
	int bit, r;

	if (off != 0 && step_pos(&mx, &my, &x, &y, &z, off, 0) != 0) {
		if (game_state_arg == 10 || game_state_arg == 12)
			return 0;
		return 2;
	}
	bit = z * 64 + y * 8 + x;
	if (get_bit(maze->pit, bit) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5: case 12:
			if (game_state_arg != 12 || z > 8)
				return 0;
			break;
		}
	r = 0;
	switch (cur_facing) {
	case 0:
		r = get_field(maze->east, bit, 2);
		break;
	case 1:
		r = south_wall(mx, my, x, y, z);
		break;
	case 2:
		r = west_wall(mx, my, x, y, z);
		break;
	case 3:
		r = get_field(maze->north, bit, 2);
		break;
	}
	f = get_field(maze->feature, bit, 4);
	d = (get_field(maze->facing, bit, 2) + 3) % 4;
	if (d == cur_facing)
		switch (f) {
		case 1: r = 5; break;
		case 2: r = 6; break;
		case 3: r = 8; break;
		case 4: r = 9; break;
		case 7: r = 4; break;
		case 8: r = 7; break;
		case 9: r = 10; break;
		case 10: r = 11; break;
		case 11: r = 12; break;
		case 12: r = 13; break;
		}
	return r;
}

void queue_glyph(int slot, int x, int y, unsigned char g, int a, int b, int c)
{
	dq[ndq].slot = slot;
	dq[ndq].x = x;
	dq[ndq].y = y;
	if (slot != 0xff) {
		dq[ndq].x += frame_x(slot, g, 0);
		dq[ndq].y += picslots[slot].fy[g];
	}
	dq[ndq].glyph = g;
	dq[ndq].a = a;
	dq[ndq].b = b;
	dq[ndq].c = c;
	if (ndq < 29)
		ndq++;
}

void draw_square(int d, int kind, int off, int x, int y, int w0, int w1, int w2, int w3, int w4, int w5, int w6, int w7, int w8, int w9, int w10, int w11, int w12, int w13, int w14, int w15, int w16, int w17, int w18, int w19, int w20, int w21, int w22, int w23, int w24, int w25, int w26, int w27, int w28, int w29)
{
	if (view_a[d][off] == 0)
		draw_piece(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (d < 3) {
		if (kind == 2 || kind >= 7)
			draw_piece(vparity2 ? w3 + d : w2 + d, 1, vparity2 ? w2 + d : -1);
		switch (kind) {
		case 1: case 3: case 4:
			if (kind == 3) {
				if (off == 1) {
					if (d == 0 && door_frame > 0)
						queue_glyph(2, 0, 0, door_frame + 15, x, y, d);
					else if (d > 0 || door_frame == 0)
						queue_glyph(0xff, w4 + d, -1, 0, -1, -1, d);
				} else if (d > 0)
					queue_glyph(0xff, w4 + d, -1, 0, -1, -1, d);
			} else if (kind == 4) {
				if (d > 0 || off == 1)
					queue_glyph(2, front_x[d][off], 0, d + 10, x, y, d);
			}
			queue_glyph(0xff, w5 + d, w7 + d, 0, w6 + d, w8 + d, d);
			queue_glyph(0xff, w9 + d, w11 + d, 0, w10 + d, w12 + d, d);
			if (d > 0 || off == 1)
				queue_glyph(2, front_x[d][off], 0, d + 13, x, y, d + 1);
			break;
		case 5:
			draw_piece(vparity2 ? w14 + d : w13 + d, 1, vparity2 ? w13 + d : -1);
			break;
		case 6:
			draw_piece(vparity2 ? w16 + d : w15 + d, 1, vparity2 ? w15 + d : -1);
			break;
		case 7:
			draw_piece(vparity2 ? w18 + d : w17 + d, 0, -1);
			break;
		case 8:
			if (d > 0 || off == 1)
				queue_glyph(1, front_x[d][off], 0,
				    (vparity2 && d < 2 ? 18 : 0) + d * 2 + anim_frame + 1, x, y, d);
			break;
		case 9:
			if (d > 0 || off == 1)
				queue_glyph(2, front_x[d][off], 0, d + 1, x, y, d);
			break;
		case 10: case 11: case 12: case 13:
			draw_piece(vparity2 ? w20 + d : w19 + d, 0, vparity2 ? w19 + d : -1);
			if (kind == 11)
				draw_piece(vparity2 ? w22 + d : w21 + d, 0, vparity2 ? w21 + d : -1);
			else if (kind == 12)
				draw_piece(vparity2 ? w24 + d : w23 + d, 0, vparity2 ? w23 + d : -1);
			else if (kind == 13)
				draw_piece(w25 + d, 0, -1);
			break;
		case 14:
			if (d == 0 && off == 1)
				draw_piece(0x158, 0, vparity2 ? 0x158 : -1);
			break;
		}
	}
	if (view_d[d][off] == 0) {
		if (view_b[d][off] == 0) {
			draw_piece(vparity ? w27 + d : w26 + d, 1, vparity ? w26 + d : -1);
			if (d == 1 && off == 1 && view_e[d][off] == 1)
				draw_piece(0x159, 0, vparity ? 0x159 : -1);
		} else
			draw_piece((vparity + anim_frame) % 2 ? w29 + d : w28 + d, 1,
			    (vparity + anim_frame) % 2 ? w28 + d : -1);
	}
}

void draw_ahead(int d, int kind, int a, int b, int w0, int w1, int w2, int w3, int w4, int w5, int w6, int w7, int w8, int w9, int w10, int w11)
{
	if (d == 3 && kind != 0 || kind == 2 || kind >= 7)
		draw_piece(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (d < 3)
		switch (kind) {
		case 1: case 3: case 4:
			draw_piece(vparity ? w3 + d : w2 + d, 1, vparity ? w2 + d : -1);
			if (kind == 3)
				draw_piece(w4 + d, d < 3 ? 0 : 1, -1);
			else if (kind == 4)
				draw_piece(w5 + d, d < 3 ? 0 : 1, -1);
			break;
		case 5: case 6:
			draw_piece(vparity ? w7 + d : w6 + d, 1, vparity ? w6 + d : -1);
			break;
		case 7:
			draw_piece(vparity ? w9 + d : w8 + d, 0, vparity ? w8 + d : -1);
			break;
		case 8:
			queue_glyph(1, 0, 0, d * 2 + a + anim_frame, 0x48, 0xf8, d);
			break;
		case 9:
			queue_glyph(2, 0, 0, d + b, 0x48, 0xf8, d);
			break;
		case 10: case 11: case 12: case 13:
			draw_piece(vparity ? w11 + d : w10 + d, 0, vparity ? w10 + d : -1);
			break;
		}
}

void draw_sidewall(int d, int off, int w0, int w1, int w2, int w3, int w4, int w5)
{
	if (view_a[d][off] == 0)
		draw_piece(vparity ? w1 + d : w0 + d, 1, vparity ? w0 + d : -1);
	if (view_d[d][off] == 0) {
		if (view_b[d][off] == 0)
			draw_piece(vparity ? w3 + d : w2 + d, 1, vparity ? w2 + d : -1);
		else
			draw_piece((vparity + anim_frame) % 2 ? w5 + d : w4 + d, 1,
			    (vparity + anim_frame) % 2 ? w4 + d : -1);
	}
}

void occl_ahead(int d, int kind)
{
	if (kind == 2 || kind >= 5 || view_c[d][1] == 1) {
		vis[3][d + 1] = 0;
		vis[3][d + 2] = 0;
		vis[3][d + 3] = 0;
		vis[1][d + 1] = 0;
		vis[4][d + 1] = 0;
		vis[0][d + 2] = 0;
		vis[1][d + 2] = 0;
		vis[4][d + 2] = 0;
		vis[5][d + 2] = 0;
		if (d + 3 < vmaxdepth)
			vmaxdepth = d + 3;
	}
}

void occl_left(int d, int kind)
{
	if (kind != 0 || view_c[d][1] == 1) {
		vis[1][d] = 0;
		vis[0][d + 1] = 0;
		vis[2][d + 2] = 0;
	}
}

void occl_right(int d, int kind)
{
	if (kind != 0 || view_c[d][1] == 1) {
		vis[4][d] = 0;
		vis[5][d + 1] = 0;
		vis[6][d + 2] = 0;
	}
}

void occl_al(int d, int kind)
{
	if (kind == 2 || kind >= 5 || view_c[d][0] == 1)
		vis[2][d + 1] = 0;
}

void occl_al2(int d, int kind)
{
	if (kind == 2 || kind >= 5 || view_c[d][0] == 1) {
		vis[0][d + 1] = 0;
		vis[2][d + 2] = 0;
	}
}

void occl_ar2(int d, int kind)
{
	if (kind == 2 || kind >= 5 || view_c[d][2] == 1) {
		vis[5][d + 1] = 0;
		vis[6][d + 2] = 0;
	}
}

void occl_ar(int d, int kind)
{
	if (kind == 2 || kind >= 5 || view_c[d][2] == 1)
		vis[6][d + 1] = 0;
}

void draw_icons(void)
{
	int i, g, f;

	for (i = 0; i < 6; i++) {
		switch (i) {
		case 3:
			g = 0x15a;
			f = anim_frame + 1;
			break;
		case 1:
			g = 0x15d;
			f = anim_frame + 1;
			break;
		case 4:
			g = 0x160;
			f = anim_frame + 1;
			break;
		case 0:
			g = 0x169;
			f = cur_facing + 1;
			break;
		case 2:
			g = 0x163;
			f = anim_frame * secret_found + 1;
			break;
		case 5:
			g = 0x166;
			f = anim_frame + 1;
			break;
		}
		if (effects[i].time > 0)
			g += f;
		draw_piece(g, 0, -1);
	}
	show_rect(title_win);
}

void draw_maze(void)
{
	int mx, my, x, y, z, z2;
	struct dq *p;
	char str[2];
	int i;

	mx = cur_x;
	my = cur_y;
	x = cur_lx;
	y = cur_ly;
	z = cur_region;
	last_region = 0;
	back_row = 1;
	fill_rect(view_win, 0);
	if (get_bit(maze->pit, z * 64 + y * 8 + x) == 1)
		switch (game_state_arg) {
		case 0: case 4: case 5:
			draw_icons();
			return;
		}
	for (i = 0; i < 4; i++) {
		vis[3][i] = 1;
		vis[0][i] = 1;
		vis[1][i] = 1;
		vis[4][i] = 1;
		vis[5][i] = 1;
		vis[2][i] = 1;
		vis[6][i] = 1;
	}
	memset(view_c, 0, sizeof view_c);
	memset(view_a, 0, sizeof view_a);
	memset(view_d, 0, sizeof view_d);
	memset(view_b, 0, sizeof view_b);
	memset(view_e, 0, sizeof view_e);
	memset(dq, 0, sizeof dq);
	ndq = 0;
	vis[0][0] = 0;
	vis[5][0] = 0;
	vis[2][0] = 0;
	vis[2][1] = 0;
	vis[6][0] = 0;
	vis[6][1] = 0;
	z2 = z;
	step_pos(&mx, &my, &x, &y, &z2, 0, -1);
	vmaxdepth = 4;
	vparity = (cur_x + cur_y + cur_facing) % 2;
	vdepth = 0;
	while (vdepth < vmaxdepth) {
		vparity2 = (cur_x + cur_y + cur_facing + vdepth) % 2;
		if (step_pos(&mx, &my, &x, &y, &z, 0, 1) != 0) {
			if (game_state_arg == 10 || game_state_arg == 12) {
				view_a[vdepth][1] = 1;
				view_b[vdepth][1] = 1;
				vk_ahead = 0;
				vk_left = 0;
				vk_right = 0;
			} else {
				vk_ahead = 2;
				vk_left = 2;
				vk_right = 2;
			}
		} else {
			vk_ahead = look_side(mx, my, x, y, z, 0);
			vk_left = face_a(mx, my, x, y, z, 0);
			vk_right = face_b(mx, my, x, y, z, 0);
		}
		vk_sidel = look_side(mx, my, x, y, z, -1);
		vk_sider = look_side(mx, my, x, y, z, 1);
		if (vis[3][vdepth] == 1)
			draw_square(vdepth, vk_ahead, 1, 0x48, 0xf8, 0x7a, 0x7a, 0, 0, 0x5b,
			    0x17, 0x17, 0x1a, 0x1a, 0x1d, 0x20, 0x20, 0x1d, 0xb2, 0xb2,
			    0xc7, 0xc7, 0xf2, 0x101, 0x116, 0x116, 0x12b, 0x12b, 0x13a,
			    0x13a, 0x149, 0x96, 0x96, 0xd6, 0xd6);
		occl_ahead(vdepth, vk_ahead);
		if (vis[3][vdepth] == 1)
			draw_ahead(vdepth, vk_left, 7, 4, 0xf, 0x13, 0x53, 0x57, 0x6a,
			    0x72, 0xc1, 0xc4, 0x110, 0x113, 0x125, 0x128);
		occl_left(vdepth, vk_left);
		if (vis[3][vdepth] == 1)
			draw_ahead(vdepth, vk_right, 0xd, 7, 0x13, 0xf, 0x57, 0x53, 0x6e,
			    0x76, 0xc4, 0xc1, 0x113, 0x110, 0x128, 0x125);
		occl_right(vdepth, vk_right);
		if (vis[2][vdepth] == 1)
			draw_sidewall(vdepth, 0, 0x7e, 0x92, 0x9a, 0xae, 0xda, 0xee);
		if (vis[0][vdepth] == 1)
			draw_square(vdepth, vk_sidel, 0, 0x48, left_clip[vdepth], 0x82,
			    0x8e, 3, 0xc, 0x5e, 0x23, 0x3e, 0x29, 0x44, 0x2f, 0x50, 0x35,
			    0x4a, 0xb5, 0xbe, 0xca, 0xd3, 0xf5, 0x104, 0x119, 0x122,
			    0x12e, 0x137, 0x13d, 0x146, 0x14c, 0x9e, 0xaa, 0xde, 0xea);
		occl_al(vdepth, vk_sidel);
		if (vis[1][vdepth] == 1)
			draw_square(vdepth, vk_sidel, 0, left_clip[vdepth], 0xf8, 0x86,
			    0x8a, 6, 9, 0x61, 0x26, 0x3b, 0x2c, 0x41, 0x32, 0x4d, 0x38,
			    0x47, 0xb8, 0xbb, 0xcd, 0xd0, 0xf8, 0x107, 0x11c, 0x11f,
			    0x131, 0x134, 0x140, 0x143, 0x14f, 0xa2, 0xa6, 0xe2, 0xe6);
		occl_al2(vdepth, vk_sidel);
		if (vis[4][vdepth] == 1)
			draw_square(vdepth, vk_sider, 2, 0x48, right_clip[vdepth], 0x8a,
			    0x86, 9, 6, 0x64, 0x3b, 0x26, 0x41, 0x2c, 0x47, 0x38, 0x4d,
			    0x32, 0xbb, 0xb8, 0xd0, 0xcd, 0xfb, 0x10a, 0x11f, 0x11c,
			    0x134, 0x131, 0x143, 0x140, 0x152, 0xa6, 0xa2, 0xe6, 0xe2);
		occl_ar2(vdepth, vk_sider);
		if (vis[5][vdepth] == 1)
			draw_square(vdepth, vk_sider, 2, right_clip[vdepth], 0xf8, 0x8e,
			    0x82, 0xc, 3, 0x67, 0x3e, 0x23, 0x44, 0x29, 0x4a, 0x35, 0x50,
			    0x2f, 0xbe, 0xb5, 0xd3, 0xca, 0xfe, 0x10d, 0x122, 0x119,
			    0x137, 0x12e, 0x146, 0x13d, 0x155, 0xaa, 0x9e, 0xea, 0xde);
		occl_ar(vdepth, vk_sider);
		if (vis[6][vdepth] == 1)
			draw_sidewall(vdepth, 2, 0x92, 0x7e, 0xae, 0x9a, 0xee, 0xda);
		vdepth++;
	}
	for (vdepth = vmaxdepth; vdepth >= 0; vdepth--) {
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			vparity2 = (p->c + cur_x + cur_y + cur_facing) % 2;
			if (p->c == vdepth && p->slot == 0xff) {
				if (p->x != -1) {
					if (p->a != -1)
						draw_piece(vparity2 ? p->a : p->x, p->glyph,
						    vparity2 ? p->x : -1);
					else
						draw_piece(p->x, p->glyph, -1);
				}
				if (p->y != -1) {
					if (p->b != -1)
						draw_piece(vparity2 ? p->b : p->y, p->glyph,
						    vparity2 ? p->y : -1);
					else
						draw_piece(p->y, p->glyph, -1);
				}
			}
		}
		for (i = ndq - 1; i >= 0; i--) {
			p = &dq[i];
			if (p->c == vdepth && p->slot != 0xff) {
				str[0] = p->glyph;
				str[1] = 0;
				put_frames(p->slot, p->x, p->y, p->a, p->b, 0, 0, str);
			}
		}
	}
	draw_icons();
}

void show_maze(void)
{
	draw_maze();
	show_rect(view_win);
}
