/* data.c: packed numbers, text, random numbers. */

#include <string.h>

#include "port.h"
#include "platform.h"

/* Arrays of bits and of small numbers, packed from the lowest bit of the first byte up. */

void set_bit(void *array, int index, int value)
{
	unsigned char *p = array;

	if (value)
		p[index >> 3] |= 1 << (index & 7);
	else
		p[index >> 3] &= ~(1 << (index & 7));
}

int get_bit(const void *array, int index)
{
	const unsigned char *p = array;

	return p[index >> 3] >> (index & 7) & 1;
}

void set_field(void *array, int index, int width, int value)
{
	int i;

	for (i = 0; i < width; i++)
		set_bit(array, index * width + i, value >> i & 1);
}

int get_field(const void *array, int index, int width)
{
	int i, v = 0;

	for (i = 0; i < width; i++)
		v |= get_bit(array, index * width + i) << i;
	return v;
}

int bits_of(int word, int pos, int width)
{
	return (word & 0xffff) >> pos & ((1 << width) - 1);
}

/* Text */

int find_char(const char *str, int ch)
{
	const char *p = strchr(str, (char)ch);

	return p && (char)ch ? (int)(p - str) : -1;
}

int find_str(const char *str, const char *part)
{
	const char *p = strstr(str, part);

	return p ? (int)(p - str) : -1;
}

int text_len(const char *str)
{
	return (int)strlen(str);
}

void swap_bytes(void *a, void *b, int n)
{
	unsigned char *p = a, *q = b, t;

	while (n-- > 0) {
		t = *p;
		*p++ = *q;
		*q++ = t;
	}
}

/* The texts are packed with one Huffman tree. A node is two numbers, for the bits 0 and 1: a
 * character, or minus the number of the next node. */

static unsigned char tree[0x400];

void read_tree(int fd)
{
	file_read(fd, tree, sizeof tree);
}

int huff_decode(const void *src, char *dst)
{
	const unsigned char *p = src;
	int len = *p++, bits = 0, left = 0, i, node;

	for (i = 0; i < len; i++) {
		node = 0;
		do {
			if (left == 0) {
				bits = *p++;
				left = 8;
			}
			node = le16(tree + (-node & 0xff) * 4 + (bits & 0x80 ? 2 : 0));
			bits <<= 1;
			left--;
		} while (node < 0);
		dst[i] = (char)node;
	}
	return len;
}

int le16(const unsigned char *p)
{
	return (int16_t)(p[0] | p[1] << 8);
}

/* Wichmann and Hill's generator: three small ones, each scaled to 0-9999 and added. The game
 * also steps it while it waits for a key. */

int seeds[3] = { 3000, 1, 29999 };

void next_seeds(void)
{
	seeds[0] = seeds[0] * 171 % 30269;
	seeds[1] = seeds[1] * 172 % 30307;
	seeds[2] = seeds[2] * 170 % 30323;
}

int rand16(void)
{
	next_seeds();
	return seeds[0] * 10000 / 30269 + seeds[1] * 10000 / 30307 + seeds[2] * 10000 / 30323;
}
