/* replay.c: the game without a window, played by a file of keys. This is for tests: the original
 * game can be played with the same file (tools/compare.py does), and has to show the same screens.
 *
 *     wiz6-replay GAME_DIR DIR
 *
 * DIR is the player's folder. It holds KEYS.BIN: a word of flags (1: there is a mouse, 2: don't save
 * the screens), a word with the polls before each event, then six bytes for each event: op, arg,
 * x, y (words).
 *   op 0: end, 1: key arg, 2: key with the code 0 and arg, 3: wait arg polls more,
 *   4: mouse to x, y, 5: click button arg
 * FEED.LOG gets 16 bytes for each event ('K', op, arg, video mode, the seeds, polls so far) and for
 * each file opened ('O') or created ('C'), FEED.RAW the four planes of the screen before each event.
 * If the game ends before the events do, it is started again. */

#define _DEFAULT_SOURCE
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "port.h"
#include "platform.h"

void game_main(void);

static unsigned char script[65536];
static int log_fd, raw_fd;

/* Shared by all runs of the game. */
static struct progress {
	int left;			/* polls left before the next event */
	int next;			/* from script */
	int polls;
	int x, y;			/* of the mouse */
} *at;
static int half;			/* second byte of an extended key */

static void put16(unsigned char *p, int n)
{
	p[0] = n;
	p[1] = n >> 8;
}

static void put(int fd, const void *data, int n)
{
	if (write(fd, data, n) != n)
		_exit(2);
}

static void snap(void)
{
	static unsigned char picture[SCREEN_SIZE], planes[4][SCREEN_SIZE / 8];
	unsigned char rec[16] = { 'K', script[at->next], script[at->next + 1], 13 };
	int i, p;

	for (i = 0; i < 3; i++)
		put16(rec + 4 + 2 * i, seeds[i]);
	put16(rec + 10, at->polls);
	put(log_fd, rec, 16);
	if (script[0] & 2)
		return;
	memcpy(picture, screen, SCREEN_SIZE);
	if (pointer_on)
		draw_pointer(picture, mouse_x, mouse_y);
	memset(planes, 0, sizeof planes);
	for (i = 0; i < SCREEN_SIZE; i++)
		for (p = 0; p < 4; p++)
			if (picture[i] >> p & 1)
				planes[p][i / 8] |= 0x80 >> i % 8;
	put(raw_fd, planes, sizeof planes);
}

static void advance(void)
{
	at->next += 6;
	at->left = script[2] | script[3] << 8;
}

/* One poll: 1 if the next event is a key and its turn has come. */
static int event(void)
{
	const unsigned char *e = script + at->next;

	if (at->left) {
		at->left--;
		return 0;
	}
	switch (e[0]) {
	case 1:
	case 2:
		return 1;
	case 3:
		at->left = e[1];
		at->next += 6;
		return 0;
	case 4:
		snap();
		mouse_x = at->x = e[2] | e[3] << 8;
		mouse_y = at->y = e[4] | e[5] << 8;
		advance();
		return 0;
	case 5:
		snap();
		if (pointer_on)
			mouse_clicked(e[1]);
		advance();
		return 0;
	}
	snap();
	_exit(0);
}

static int poll_key(void)
{
	at->polls = (at->polls + 1) & 0xffff;
	return half || event();
}

static int take_key(void)
{
	const unsigned char *e;
	int key = half;

	if (half) {
		half = 0;
		return key;
	}
	while (!event())
		;
	snap();
	e = script + at->next;
	key = e[1];
	if (e[0] == 2) {
		half = key;
		key = 0;
	}
	advance();
	return key;
}

static void no_wait(int us)
{
	(void)us;
}

static const struct host replay = { poll_key, take_key, no_wait, no_wait, 0 };

static void note(char what, const char *name)
{
	unsigned char rec[16] = { 0 };

	rec[0] = what;
	memcpy(rec + 1, name, strnlen(name, 15));
	put(log_fd, rec, 16);
}

void fatal(const char *text, ...)
{
	va_list args;

	va_start(args, text);
	vfprintf(stderr, text, args);
	va_end(args);
	fputc('\n', stderr);
	_exit(3);
}

static int made(const char *dir, const char *name)
{
	char path[1100];

	snprintf(path, sizeof path, "%s/%s", dir, name);
	return open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0666);
}

int main(int argc, char **argv)
{
	char path[1100];
	FILE *f;
	int status, began;

	if (argc != 3) {
		fprintf(stderr, "usage: %s GAME_DIR DIR_WITH_KEYS\n", argv[0]);
		return 2;
	}
	snprintf(game_dir, 1024, "%s", argv[1]);
	snprintf(user_dir, 1024, "%s", argv[2]);
	snprintf(path, sizeof path, "%s/KEYS.BIN", user_dir);
	if ((f = fopen(path, "rb")) == 0 || fread(script, 1, sizeof script - 6, f) < 4) {
		fprintf(stderr, "%s: no KEYS.BIN in %s\n", argv[0], user_dir);
		return 2;
	}
	fclose(f);
	log_fd = made(user_dir, "FEED.LOG");
	raw_fd = made(user_dir, "FEED.RAW");
	at = mmap(0, sizeof *at, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (log_fd == -1 || raw_fd == -1 || at == MAP_FAILED) {
		perror(argv[0]);
		return 2;
	}
	at->next = 4;
	at->left = script[2] | script[3] << 8;
	host = &replay;
	file_noted = note;
	have_mouse = script[0] & 1;
	seeds[1] = 1234;
	do {
		began = at->next;
		if (fork() == 0) {
			mouse_x = at->x;
			mouse_y = at->y;
			game_main();
			_exit(0);
		}
		if (wait(&status) == -1 || !WIFEXITED(status))
			return 4;
	} while (WEXITSTATUS(status) == 0 && script[at->next] && at->next != began);
	return WEXITSTATUS(status);
}
