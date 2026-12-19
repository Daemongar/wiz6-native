#include "game.h"

/* Every error ends up here: a file is missing or broken. The numbers are those of the DOS game. */
void die(int code)
{
	fatal("The game stopped (error %d).", code);
}
