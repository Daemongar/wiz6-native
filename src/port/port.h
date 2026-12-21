/* port.h: what the game gets from outside: the screen, the keyboard and mouse, sound, files.
 * In the DOS game these were the assembler routines of WROOT and the graphics drivers. */

#ifndef PORT_H
#define PORT_H

struct window;
struct rect;

/* files.c: files are known by a number, -1 = none. Names may have a DOS drive and any case. */
int file_open(const char *name, int mode);	/* 0 read, 1 write, 2 both */
int file_create(const char *name);
int file_read(int fd, void *buf, int n);
int file_write(int fd, const void *buf, int n);
void file_seek(int fd, int pos, int from);	/* from: 0 start, 1 here, 2 end */
int file_close(int fd);			/* -1: not everything could be written */

/* screen.c */
int video_init(void);
void video_done(void);
void load_font(int fd, int font);
void set_glyphs(const void *data, int font, int first, int count);
void win_add(struct window *win);
void win_remove(struct window *win);
void win_hide(struct window *win);
void win_show(struct window *win);
void win_draw(struct window *win);
void win_clear(struct window *win);
void win_fill(struct window *win, int ch, int font, int color);
void redraw_all(void);
void win_putc(struct window *win, int ch, int color);	/* color < 0: reversed */
void putc_font(struct window *win, int ch, int font);
void win_puts(struct window *win, const char *str, int color);
void puts_font(struct window *win, const char *str, int font);

/* pictures.c */
void unpack_pic(int fd, int slot);
void put_frames(int slot, int x, int y, int left, int right, int flip, int direct, const char *frames);
void load_screen(int fd);			/* -1: the one loaded last */
void load_pieces(int fd);
void draw_piece(int piece, int mix, int mirror);	/* mirror: -1, or the piece whose place to use */
void fill_rect(const struct window *win, int byte);
void show_rect(const struct window *win);

/* input.c. Kinds of keys: 0 any, 1 letters, signs and arrows, 2 digits. Arrows are 8 left, 9 up,
 * 10 right, 11 down. */
int key_ready(int kind);
char read_key(int kind);
void flush_keys(void);
void wait_tenth(void);
void wait_short(void);			/* 1 ms */
void wait_gauge(void);			/* 50 ms: how long each reading of a changing gauge is shown */
void mouse_show(void);
void mouse_hide(void);
int mouse_poll(const struct rect *rects);
void input_by(int mouse);		/* game/sound.c: the player uses the mouse, or the keys */

/* main.c */
void fatal(const char *text, ...);	/* show a message and end the program */

/* sound.c */
int read_sound(int fd, int length, int n);
void start_sound(int n, int slow, int volume, int mode);
int wait_sound(void);

/* data.c */
void set_bit(void *array, int index, int value);
int get_bit(const void *array, int index);
void set_field(void *array, int index, int width, int value);
int get_field(const void *array, int index, int width);
int bits_of(int word, int pos, int width);
int find_char(const char *str, int ch);	/* -1: not in it */
int find_str(const char *str, const char *part);
int text_len(const char *str);
void swap_bytes(void *a, void *b, int n);
void read_tree(int fd);
int huff_decode(const void *src, char *dst);	/* returns the length */
int rand16(void);			/* 0 to 29997 */
void next_seeds(void);

#endif
