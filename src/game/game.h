/* game.h: what all files of the game use. */

#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "vars.h"
#include "funcs.h"
#include "../port/port.h"

/* With ORIGINAL_BUGS the game does what the original did, where that can be seen, and asks what it
 * asked. Only wiz6-replay is built like that, so that it can be compared. */
#ifdef ORIGINAL_BUGS
#define WRAP(n) ((int16_t)(n))		/* numbers had 16 bits */
#else
#define WRAP(n) (n)
#endif

#endif
