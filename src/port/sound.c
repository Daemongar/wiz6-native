/* sound.c: the sounds, 8 bits a sample. One plays at a time. */

#include <stdlib.h>

#include "port.h"
#include "platform.h"

#define SOUNDS 64

static struct {
	unsigned char *data;
	int len;
} sound_tab[SOUNDS];

int master_volume = 70;

/* The sound that plays. Only to be touched under host->lock, as the device reads it, too. */
static const unsigned char *playing;
static int play_len, play_rate, play_volume;
static double play_at;

static void lock(int on)
{
	if (host->lock)
		host->lock(on);
}

/* Read a .SND file. It starts with the size of a Huffman tree like that of the messages, then
 * come the tree, the number of samples and their bits; size 0 = the samples follow as they are.
 * 0 = fine. */
int read_sound(int fd, int length, int n)
{
	unsigned char *file, *data, *end;
	const unsigned char *tree, *p;
	int size, len, i, bits = 0, left = 0, node;

	if (n < 0 || n >= SOUNDS || length < 4 || (file = calloc(1, length + 4)) == 0)
		return 1;
	file_seek(fd, 0, 0);
	if ((length = file_read(fd, file, length)) < 4) {
		free(file);
		return 1;
	}
	end = file + length;
	size = (file[0] | file[1] << 8);
	if (size && size + 4 > length) {
		free(file);
		return 1;
	}
	len = size ? file[size + 2] | file[size + 3] << 8 : length - 2;
	if ((data = malloc(len + 1)) == 0) {
		free(file);
		return 1;
	}
	tree = file + 2;
	p = size ? file + size + 4 : file + 2;
	for (i = 0; i < len; i++) {
		if (size == 0) {
			data[i] = *p++;
			continue;
		}
		node = 0;
		do {
			if (left == 0) {
				bits = p < end ? *p++ : 0;
				left = 8;
			}
			if (-node * 4 + 4 > size)
				break;
			node = le16(tree - node * 4 + (bits & 0x80 ? 2 : 0));
			bits <<= 1;
			left--;
		} while (node < 0);
		data[i] = node;
	}
	free(file);
	lock(1);
	if (playing && playing == sound_tab[n].data)
		playing = 0;
	free(sound_tab[n].data);
	sound_tab[n].data = data;
	sound_tab[n].len = len;
	lock(0);
	return 0;
}

/* mode: 1 wait for its end, 2 not while another plays. slow: the higher, the slower. */
void start_sound(int n, int slow, int volume, int mode)
{
	if (host->lock == 0 || n < 0 || n >= SOUNDS || sound_tab[n].data == 0 || volume <= 0)
		return;
	lock(1);
	if (!(mode & 2) || playing == 0) {
		playing = sound_tab[n].data;
		play_len = sound_tab[n].len;
		play_rate = 16572 * (255 - (slow & 255)) / 256;
		if (play_rate < 100)
			play_rate = 100;
		play_volume = volume & 255;
		play_at = 0;
	}
	lock(0);
	if (mode & 1)
		wait_sound();
}

int wait_sound(void)
{
	int on = 1;

	while (host->lock && on) {
		lock(1);
		on = playing != 0;
		lock(0);
		if (on)
			host->wait(1000);
	}
	return 0;
}

/* On the PC speaker a sample was the length of a pulse, at most 72 steps of the timer. The volumes
 * are made for that: above 73 the sound gets louder, and its peaks are cut off. */
static double level(int i)
{
	double v = i < play_len ? (double)playing[i] * play_volume / 256 : 36;

	if (i >= play_len)
		return 0;
	if (play_volume > 73)
		v -= (play_volume - 73) / 2;
	else
		v += (73 - play_volume) / 2.0;
	v = v < 0 ? 0 : v > 72 ? 72 : v;
	return (v - 36) / 36;
}

void mix_sound(short *out, int n, int rate)
{
	double a, b;
	int i;

	for (; n > 0; n--) {
		if (playing == 0) {
			*out++ = 0;
			continue;
		}
		i = (int)play_at;
		a = level(i);
		b = level(i + 1);
		*out++ = (short)((a + (b - a) * (play_at - i)) * 12000 * master_volume / 100);
		play_at += (double)play_rate / rate;
		if (play_at >= play_len)
			playing = 0;
	}
}
