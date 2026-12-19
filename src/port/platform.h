/* platform.h: between the files of src/port; the game itself only sees port.h. */

#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>

#define SCREEN_W 320
#define SCREEN_H 200
#define SCREEN_SIZE (SCREEN_W * SCREEN_H)

/* screen.c: the picture, a byte (color 0-15) for each dot. The mouse pointer is not in it. */
extern unsigned char screen[SCREEN_SIZE];
extern unsigned char page[SCREEN_SIZE];		/* the hidden page, where pictures are put together */
extern int screen_changed;
void draw_pointer(unsigned char *picture, int x, int y);	/* x: 0-639 */

/* input.c */
extern int mouse_x, mouse_y;		/* 640 x 200 */
extern int have_mouse;
extern int pointer_on;			/* the game shows the pointer */
void mouse_clicked(int button);		/* where the mouse is now */

/* data.c */
extern int seeds[3];
int le16(const unsigned char *p);	/* number in a file, with sign */

/* sound.c */
extern int master_volume;		/* 0-100 */
void mix_sound(short *out, int n, int rate);	/* called by the sound device */

/* files.c */
extern char game_dir[], user_dir[];	/* 1024 characters */
int has_file(const char *dir, const char *name);	/* in whatever case */
extern void (*file_noted)(char what, const char *name);	/* O open, C create */

/* What the player's computer does (sdl.c), or the replay of recorded keys (replay.c). */
struct host {
	int (*poll)(void);		/* is there a key? */
	int (*take)(void);		/* wait for a key; 0: then comes the code of an arrow etc. */
	void (*wait)(int us);		/* show the picture and wait */
	void (*drawn)(int cells);	/* so much of the screen was copied: that took time in 1990 */
	void (*lock)(int on);		/* keep the sound device away; 0: there is none */
};
extern const struct host *host;

#define KEY_UP 0x48
#define KEY_LEFT 0x4b
#define KEY_RIGHT 0x4d
#define KEY_DOWN 0x50

#endif
