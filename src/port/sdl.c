/* sdl.c: the program with a window: screen, keyboard, mouse and sound by SDL 2. */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include <SDL.h>

#include "port.h"
#include "platform.h"

#define TITLE "Wizardry 6"
#define CONFIG "wiz6.cfg"
#define KEYS 16
#define RATE 44100

void game_main(void);

/* The colors of the game's numbers: it loads the palette of the EGA card in this order. */
static const Uint32 colors[16] = {
	0x000000, 0xffffff, 0x5555ff, 0xff55ff, 0xff5555, 0xffff55, 0x55ff55, 0x55ffff,
	0x555555, 0xaaaaaa, 0x0000aa, 0xaa00aa, 0xaa0000, 0xaa5500, 0x00aa00, 0x00aaaa
};

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture, *big;	/* the picture, and the same with each dot a few times as large */
static int big_scale;
static SDL_Rect view;			/* where the picture is in the window */
static SDL_AudioDeviceID audio;
static int fullscreen, square;
static char config_path[1100];

static int keys[KEYS], nkeys;		/* an arrow: 0x100 + its code */
static int half;			/* second byte of the last key taken */
static int by_keys;			/* the player uses the keyboard, not the mouse */
static int shown_x = -1, shown_y, shown_on;	/* the pointer, as it was drawn last */
static Uint32 present_at;		/* when the picture was shown last */
static double ahead;			/* ms the game has to wait, but hasn't yet */
static Uint64 clock_at;

/* ---- screen */

static void layout(void)
{
	int w, h, scale, pic_h = square ? SCREEN_H : 240;	/* dots were higher than wide */

	if (SDL_GetRendererOutputSize(renderer, &w, &h) != 0 || w < 1 || h < 1)
		return;
	if (w * pic_h > h * SCREEN_W) {
		view.h = h;
		view.w = h * SCREEN_W / pic_h;
	} else {
		view.w = w;
		view.h = w * pic_h / SCREEN_W;
	}
	view.x = (w - view.w) / 2;
	view.y = (h - view.h) / 2;
	/* Enlarge by a whole number first and shrink that smoothly: sharp, and all dots alike. */
	scale = (view.w + SCREEN_W - 1) / SCREEN_W;
	if (scale < (view.h + SCREEN_H - 1) / SCREEN_H)
		scale = (view.h + SCREEN_H - 1) / SCREEN_H;
	if (scale > 8)
		scale = 8;
	if (scale < 1)
		scale = 1;
	if (scale != big_scale || big == 0) {
		if (big)
			SDL_DestroyTexture(big);
		SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
		big = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
		    SCREEN_W * scale, SCREEN_H * scale);
		big_scale = scale;
	}
}

static void present(void)
{
	static unsigned char picture[SCREEN_SIZE];
	Uint32 *row;
	void *pixels;
	int pitch, x, y;

	memcpy(picture, screen, SCREEN_SIZE);
	if (pointer_on)
		draw_pointer(picture, mouse_x, mouse_y);
	if (SDL_LockTexture(texture, 0, &pixels, &pitch) == 0) {
		for (y = 0; y < SCREEN_H; y++) {
			row = (Uint32 *)((char *)pixels + y * pitch);
			for (x = 0; x < SCREEN_W; x++)
				row[x] = 0xff000000 | colors[picture[y * SCREEN_W + x] & 15];
		}
		SDL_UnlockTexture(texture);
	}
	if (big && SDL_SetRenderTarget(renderer, big) == 0) {
		SDL_RenderCopy(renderer, texture, 0, 0);
		SDL_SetRenderTarget(renderer, 0);
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, big ? big : texture, 0, &view);
	SDL_RenderPresent(renderer);
	screen_changed = 0;
	shown_x = mouse_x;
	shown_y = mouse_y;
	shown_on = pointer_on;
	present_at = SDL_GetTicks();
}

/* Show the picture if it isn't the one in the window, at most every 8 ms. */
static void refresh(int now)
{
	if (!screen_changed && shown_on == pointer_on
	    && (!pointer_on || (shown_x == mouse_x && shown_y == mouse_y)))
		return;
	if (now || SDL_GetTicks() - present_at >= 8)
		present();
}

/* ---- settings */

static void read_config(void)
{
	char line[1200], *value;
	FILE *f = fopen(config_path, "r");

	if (f == 0)
		return;
	while (fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = 0;
		if ((value = strchr(line, '=')) == 0)
			continue;
		*value++ = 0;
		if (strcmp(line, "game") == 0)
			snprintf(game_dir, 1024, "%s", value);
		else if (strcmp(line, "volume") == 0)
			master_volume = SDL_clamp(atoi(value), 0, 100);
		else if (strcmp(line, "fullscreen") == 0)
			fullscreen = atoi(value) != 0;
		else if (strcmp(line, "square") == 0)
			square = atoi(value) != 0;
	}
	fclose(f);
}

static void write_config(void)
{
	FILE *f = fopen(config_path, "w");

	if (f == 0)
		return;
	fprintf(f, "game=%s\nvolume=%d\nfullscreen=%d\nsquare=%d\n", game_dir, master_volume, fullscreen,
	    square);
	fclose(f);
}

static void set_volume(int volume)
{
	char title[64];

	SDL_LockAudioDevice(audio);
	master_volume = SDL_clamp(volume, 0, 100);
	SDL_UnlockAudioDevice(audio);
	snprintf(title, sizeof title, TITLE " - volume %d%%", master_volume);
	SDL_SetWindowTitle(window, title);
	write_config();
}

/* ---- events */

static void done(int code)
{
	if (audio)
		SDL_CloseAudioDevice(audio);
	SDL_Quit();
	exit(code);
}

static void ask_quit(void)
{
	static const SDL_MessageBoxButtonData buttons[] = {
		{ SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Keep playing" },
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Quit" },
	};
	SDL_MessageBoxData box = { SDL_MESSAGEBOX_WARNING, window, TITLE,
		"Quit? What you haven't saved is lost.", 2, buttons, 0 };
	int button = 1;

	if (SDL_ShowMessageBox(&box, &button) != 0 || button == 1)
		done(0);
}

static void add_key(int key)
{
	if (nkeys < KEYS)
		keys[nkeys++] = key;
}

static void key_down(const SDL_KeyboardEvent *e)
{
	int alt = e->keysym.mod & KMOD_ALT, key = 0;

	switch (e->keysym.sym) {
	case SDLK_F11:
		key = -1;
		break;
	case SDLK_F9:
	case SDLK_F10:
		set_volume(master_volume + (e->keysym.sym == SDLK_F9 ? -10 : 10));
		return;
	case SDLK_RETURN:
	case SDLK_KP_ENTER:
		key = alt ? -1 : 13;
		break;
	case SDLK_ESCAPE:
		key = 27;
		break;
	case SDLK_BACKSPACE:
		key = 8;
		break;
	case SDLK_UP:
		key = 0x100 + KEY_UP;
		break;
	case SDLK_DOWN:
		key = 0x100 + KEY_DOWN;
		break;
	case SDLK_LEFT:
		key = 0x100 + KEY_LEFT;
		break;
	case SDLK_RIGHT:
		key = 0x100 + KEY_RIGHT;
		break;
	}
	if (key == 0 && !(e->keysym.mod & KMOD_NUM))
		switch (e->keysym.sym) {
		case SDLK_KP_8:
			key = 0x100 + KEY_UP;
			break;
		case SDLK_KP_2:
			key = 0x100 + KEY_DOWN;
			break;
		case SDLK_KP_4:
			key = 0x100 + KEY_LEFT;
			break;
		case SDLK_KP_6:
			key = 0x100 + KEY_RIGHT;
			break;
		}
	if (key == -1) {
		if (e->repeat)
			return;
		fullscreen = !fullscreen;
		SDL_SetWindowFullscreen(window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
		write_config();
	} else if (key && !(e->repeat && nkeys))	/* a key held down doesn't run ahead of the game */
		add_key(key);
}

/* From the window to the 640 x 200 of the game's mouse. */
static void mouse_at(int x, int y)
{
	int w, h, out_w, out_h;

	SDL_GetWindowSize(window, &w, &h);
	SDL_GetRendererOutputSize(renderer, &out_w, &out_h);
	if (w < 1 || h < 1 || view.w < 1 || view.h < 1)
		return;
	x = x * out_w / w - view.x;
	y = y * out_h / h - view.y;
	mouse_x = SDL_clamp(x * 640 / view.w, 0, 639);
	mouse_y = SDL_clamp(y * SCREEN_H / view.h, 0, SCREEN_H - 1);
}

static void pump(void)
{
	SDL_Event e;
	const char *p;

	while (SDL_PollEvent(&e))
		switch (e.type) {
		case SDL_QUIT:
			ask_quit();
			break;
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
				layout();
			screen_changed = 1;
			break;
		case SDL_RENDER_TARGETS_RESET:
			screen_changed = 1;
			break;
		case SDL_KEYDOWN:
			key_down(&e.key);
			break;
		case SDL_TEXTINPUT:
			for (p = e.text.text; *p; p++)
				if (*p >= ' ' && *p < 127)
					add_key(*p);
			break;
		case SDL_MOUSEMOTION:
			mouse_at(e.motion.x, e.motion.y);
			by_keys = 0;
			input_by(1);
			break;
		case SDL_MOUSEBUTTONDOWN:
			mouse_at(e.button.x, e.button.y);
			by_keys = 0;
			input_by(1);
			if (pointer_on && e.button.button == SDL_BUTTON_LEFT)
				mouse_clicked(1);
			else if (pointer_on && e.button.button == SDL_BUTTON_RIGHT)
				mouse_clicked(2);
			break;
		}
	SDL_ShowCursor(pointer_on || by_keys ? SDL_DISABLE : SDL_ENABLE);
}

/* ---- what the game asks for */

/* The game asks again and again while nothing happens, so wait a moment. */
static int poll_key(void)
{
	if (half)
		return 1;
	pump();
	refresh(0);
	if (nkeys == 0) {
		SDL_Delay(1);
		clock_at = SDL_GetPerformanceCounter();
	}
	return nkeys > 0;
}

static int take_key(void)
{
	int key = half;

	if (half) {
		half = 0;
		return key;
	}
	while (nkeys == 0) {
		pump();
		refresh(1);
		if (nkeys == 0)
			SDL_Delay(5);
	}
	key = keys[0];
	nkeys--;
	memmove(keys, keys + 1, nkeys * sizeof keys[0]);
	clock_at = SDL_GetPerformanceCounter();
	if (key >= 0x100) {
		by_keys = 1;
		input_by(0);
		half = key - 0x100;
		return 0;
	}
	return key;
}

/* Waits add up, and what the game itself needed is taken off, so the speed is the same on every
 * computer. */
static void wait_us(int us)
{
	Uint64 now = SDL_GetPerformanceCounter();
	double ms = (double)(now - clock_at) * 1000 / SDL_GetPerformanceFrequency();

	clock_at = now;
	ahead -= ms;
	if (ahead < 0)
		ahead = 0;
	ahead += us / 1000.0;
	while (ahead >= 2) {
		pump();
		refresh(0);
		SDL_Delay(ahead > 10 ? 8 : (Uint32)ahead);
		now = SDL_GetPerformanceCounter();
		ahead -= (double)(now - clock_at) * 1000 / SDL_GetPerformanceFrequency();
		clock_at = now;
	}
}

/* Putting a picture together and on the screen took time, and the animations were made for that. With
 * this they are about as fast as on a 386, and as in DOSBox with its usual settings. */
static void drawn(int cells)
{
	refresh(1);
	wait_us(cells * 200);
}

static void lock_audio(int on)
{
	if (on)
		SDL_LockAudioDevice(audio);
	else
		SDL_UnlockAudioDevice(audio);
}

static void SDLCALL sound_callback(void *data, Uint8 *out, int len)
{
	(void)data;
	mix_sound((short *)out, len / 2, RATE);
}

static struct host sdl = { poll_key, take_key, wait_us, drawn, 0 };

/* ---- start */

void fatal(const char *text, ...)
{
	char buf[2048];
	va_list args;

	va_start(args, text);
	vsnprintf(buf, sizeof buf, text, args);
	va_end(args);
	fprintf(stderr, "%s\n", buf);
	SDL_SetWindowFullscreen(window, 0);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, buf, window);
	done(1);
}

/* The game's folder as a full path, so that it is found again when started from another folder. */
static void set_game_dir(const char *path)
{
#ifdef _WIN32
	char *full = _fullpath(0, path, 0);
#else
	char *full = realpath(path, 0);
#endif

	snprintf(game_dir, 1024, "%s", full && strlen(full) < 1024 ? full : path);
	free(full);
}

/* Is the game in this folder, or in one of those inside it that GOG and others use? */
static int game_in(const char *dir)
{
	static const char *const inside[] = { "", "/HDD/wizardry", "/hdd/wizardry", "/wizardry", "/WIZARDRY",
		"/BANE", "/data", "/data/HDD/wizardry", "/game", "/game/HDD/wizardry" };
	char path[1024];
	size_t i;

	if (dir == 0 || dir[0] == 0)
		return 0;
	for (i = 0; i < SDL_arraysize(inside); i++)
		if (snprintf(path, sizeof path, "%s%s", dir, inside[i]) < (int)sizeof path
		    && has_file(path, "SCENARIO.DBS") && has_file(path, "MSG.DBS")) {
			set_game_dir(path);
			return 1;
		}
	return 0;
}

static int find_game(const char *given)
{
	static const char *const places[] = {
#ifdef _WIN32
		"C:/GOG Games/Wizardry 6", "C:/GOG Games/Wizardry 6 - Bane of the Cosmic Forge",
		"C:/Program Files (x86)/GOG Galaxy/Games/Wizardry 6",
		"C:/Program Files (x86)/GOG Galaxy/Games/Wizardry 6 - Bane of the Cosmic Forge",
		"C:/Program Files (x86)/Steam/steamapps/common/Wizardry6",
#else
		"GOG Games/Wizardry 6", "GOG Games/Wizardry 6 Bane of the Cosmic Forge",
		"Games/gog/wizardry-6-bane-of-the-cosmic-forge",
		".steam/steam/steamapps/common/Wizardry6",
#endif
	};
	char path[1024], *base;
	const char *home = "";
	size_t i;
	int found;

	if (given)
		return game_in(given);
	strcpy(path, game_dir);		/* from the settings */
	if (game_in(path) || game_in("."))
		return 1;
	base = SDL_GetBasePath();
	found = game_in(base);
	SDL_free(base);
#ifndef _WIN32
	if ((home = getenv("HOME")) == 0)
		home = "";
#endif
	for (i = 0; !found && i < SDL_arraysize(places); i++) {
		snprintf(path, sizeof path, "%s%s%s", home, home[0] ? "/" : "", places[i]);
		found = game_in(path);
	}
	return found;
}

static void usage(void)
{
	puts("usage: wiz6 [--game DIR] [--user DIR] [--fullscreen | --window] [--square] [--no-sound]\n"
	    "\n"
	    "  --game DIR     the folder of the original game (it is only read)\n"
	    "  --user DIR     the folder for saved games and settings\n"
	    "  --square       square dots instead of a picture of 4:3\n"
	    "\n"
	    "F11 or Alt+Enter: full screen, F9 and F10: volume.");
	exit(0);
}

int main(int argc, char **argv)
{
	const char *game = 0, *user = 0;
	char *pref;
	int i, sound = 1, want_full = -1, want_square = 0, scale;
	SDL_AudioSpec spec, got;
	SDL_DisplayMode mode;

	for (i = 1; i < argc; i++)
		if (strcmp(argv[i], "--game") == 0 && i + 1 < argc)
			game = argv[++i];
		else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc)
			user = argv[++i];
		else if (strcmp(argv[i], "--fullscreen") == 0)
			want_full = 1;
		else if (strcmp(argv[i], "--window") == 0)
			want_full = 0;
		else if (strcmp(argv[i], "--square") == 0)
			want_square = 1;
		else if (strcmp(argv[i], "--no-sound") == 0)
			sound = 0;
		else if (argv[i][0] != '-' && game == 0)	/* a folder dropped on the program */
			game = argv[i];
		else
			usage();

#ifdef SDL_HINT_WINDOWS_DPI_AWARENESS
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "wiz6: %s\n", SDL_GetError());
		return 1;
	}
	if (user)
		snprintf(user_dir, 1024, "%s", user);
	else if ((pref = SDL_GetPrefPath("", "wiz6")) != 0) {
		snprintf(user_dir, 1024, "%s", pref);
		SDL_free(pref);
	}
	i = strlen(user_dir);
	if (i > 1 && (user_dir[i - 1] == '/' || user_dir[i - 1] == '\\'))
		user_dir[i - 1] = 0;
	if (user)
#ifdef _WIN32
		_mkdir(user_dir);
#else
		mkdir(user_dir, 0777);
#endif
	snprintf(config_path, sizeof config_path, "%s/" CONFIG, user_dir);
	read_config();
	if (want_full >= 0)
		fullscreen = want_full;
	if (want_square)
		square = 1;
	if (!find_game(game))
		fatal("The files of the original game (SCENARIO.DBS, MSG.DBS and so on) are needed, and were "
		    "not found%s%s.\n\nPut this program into the folder of the game, or start it with\n"
		    "    wiz6 --game FOLDER", game ? " in " : "", game ? game : "");

	scale = 3;
	if (SDL_GetDesktopDisplayMode(0, &mode) == 0)
		scale = SDL_clamp(SDL_min(mode.w * 4 / 5 / 320, mode.h * 4 / 5 / 240), 1, 6);
	window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 320 * scale,
	    (square ? 200 : 240) * scale, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
	    | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
	if (window)
		renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_TARGETTEXTURE);
	if (window && renderer == 0)
		renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
	if (renderer)
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
		    SCREEN_W, SCREEN_H);
	if (texture == 0)
		fatal("There is no window to play in: %s", SDL_GetError());
	SDL_SetWindowMinimumSize(window, 320, square ? 200 : 240);
	layout();

	if (sound && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
		memset(&spec, 0, sizeof spec);
		spec.freq = RATE;
		spec.format = AUDIO_S16SYS;
		spec.channels = 1;
		spec.samples = 1024;
		spec.callback = sound_callback;
		if ((audio = SDL_OpenAudioDevice(0, 0, &spec, &got, 0)) != 0) {
			sdl.lock = lock_audio;
			SDL_PauseAudioDevice(audio, 0);
		}
	}
	if (sound && audio == 0)
		fprintf(stderr, "wiz6: no sound: %s\n", SDL_GetError());
	write_config();
	if (!has_file(user_dir, CONFIG))
		fatal("Nothing can be written to %s, so no game could be saved.", user_dir);

	host = &sdl;
	seeds[1] = (int)((unsigned)time(0) ^ SDL_GetPerformanceCounter()) & 0x3fff;
	seeds[1] += 2;
	clock_at = SDL_GetPerformanceCounter();
	SDL_StartTextInput();
	game_main();
	done(0);
	return 0;
}
