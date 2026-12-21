/* files.c: the game's files, found whatever the case of their names. Those of the original game are
 * only read; what the game writes goes to a folder of the player, and is found there first. */

#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include "port.h"
#include "platform.h"

#define MAX_FILES 8
#define PATH 1024

char game_dir[PATH], user_dir[PATH];
void (*file_noted)(char what, const char *name);

static FILE *files[MAX_FILES];
static char made[MAX_FILES][PATH];	/* path of a file being created: until it is closed, it has another name */

/* Name without the DOS path in front of it. */
static const char *base_name(const char *name)
{
	const char *p;

	for (p = name; *p; p++)
		if (*p == ':' || *p == '\\' || *p == '/')
			name = p + 1;
	return name;
}

static int lower(int c)
{
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* Path of a file in dir, in whatever case. */
static int find(char *path, const char *dir, const char *name)
{
	DIR *d;
	struct dirent *e;
	int i, found = 0;

	if (dir[0] == 0 || (d = opendir(dir)) == 0)
		return 0;
	while (!found && (e = readdir(d)) != 0) {
		for (i = 0; name[i] && lower(name[i]) == lower(e->d_name[i]); i++)
			;
		if (name[i] == 0 && e->d_name[i] == 0)
			found = snprintf(path, PATH, "%s/%s", dir, e->d_name) < PATH;
	}
	closedir(d);
	return found;
}

int has_file(const char *dir, const char *name)
{
	char path[PATH];

	return find(path, dir, name);
}

static int keep(FILE *f)
{
	int i;

	if (f)
		for (i = 0; i < MAX_FILES; i++)
			if (files[i] == 0) {
				files[i] = f;
				return i;
			}
	if (f)
		fclose(f);
	return -1;
}

static int copy_file(const char *from, const char *to)
{
	char buf[8192];
	size_t n;
	int ok = 0;
	FILE *a = fopen(from, "rb"), *b = a ? fopen(to, "wb") : 0;

	if (b) {
		while ((n = fread(buf, 1, sizeof buf, a)) > 0)
			fwrite(buf, 1, n, b);
		ok = !ferror(a) && !ferror(b);
		if (fclose(b) != 0)
			ok = 0;
	}
	if (a)
		fclose(a);
	return ok;
}

int file_open(const char *name, int mode)
{
	char path[PATH], own[PATH];

	name = base_name(name);
	if (file_noted)
		file_noted('O', name);
	if (!find(path, user_dir, name)) {
		if (!find(path, game_dir, name))
			return -1;
		if (mode != 0) {
			if (snprintf(own, sizeof own, "%s/%s", user_dir, name) >= (int)sizeof own || !copy_file(path, own))
				return -1;
			strcpy(path, own);
		}
	}
	return keep(fopen(path, mode == 0 ? "rb" : "r+b"));
}

int file_create(const char *name)
{
	char path[PATH], temp[PATH + 8];
	int fd;

	name = base_name(name);
	if (file_noted)
		file_noted('C', name);
	if (!find(path, user_dir, name) && snprintf(path, PATH, "%s/%s", user_dir, name) >= PATH)
		return -1;
	snprintf(temp, sizeof temp, "%s.new", path);
	if ((fd = keep(fopen(temp, "wb"))) != -1)
		strcpy(made[fd], path);
	return fd;
}

static FILE *file(int fd)
{
	return fd >= 0 && fd < MAX_FILES ? files[fd] : 0;
}

int file_read(int fd, void *buf, int n)
{
	return file(fd) ? (int)fread(buf, 1, n, file(fd)) : -1;
}

int file_write(int fd, const void *buf, int n)
{
	return file(fd) ? (int)fwrite(buf, 1, n, file(fd)) : -1;
}

void file_seek(int fd, int pos, int from)
{
	if (file(fd))
		fseek(file(fd), pos, from == 0 ? SEEK_SET : from == 1 ? SEEK_CUR : SEEK_END);
}

/* A file that was created takes the place of the old one only now, so a saved game is never lost
 * halfway. -1: not everything could be written; the old file is still there. */
int file_close(int fd)
{
	char temp[PATH + 8];
	int ok;

	if (file(fd) == 0)
		return -1;
	ok = !ferror(files[fd]);
	if (fclose(files[fd]) != 0)
		ok = 0;
	files[fd] = 0;
	if (made[fd][0]) {
		snprintf(temp, sizeof temp, "%s.new", made[fd]);
		if (ok) {
#ifdef _WIN32
			remove(made[fd]);	/* elsewhere rename replaces it in one step */
#endif
			ok = rename(temp, made[fd]) == 0;
		}
		made[fd][0] = 0;
	}
	return ok ? 0 : -1;
}
