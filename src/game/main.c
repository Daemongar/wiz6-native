#include "game.h"

/* The main loop. Each part of the game sets game_state before returning; that picks the next one.
 * In DOS each part was an overlay, and only one was in memory. */
void game_main(void)
{
	game_state = 0;
	for (;;) {
		reset_overlay();
		switch (game_state) {
		case 8:
		case 0:
		case 1:
		case 2:
			init_main();
			break;
		case 7:
		case 24:
		case 4:
			base_main();
			break;
		case 25:
			game_state = 5;
			/* fall through */
		case 5:
		case 6:
		case 23:
			maze_main();
			break;
		case 10:
		case 11:
		case 14:
			mele_main();
			break;
		case 12:
			pops_main();
			break;
		case 13:
			exec_main();
			break;
		case 15:
		case 21:
			trea_main();
			break;
		case 16:
			pcmk_main();
			break;
		case 17:
		case 22:
			cvw_main();
			break;
		case 18:
			meet_main();
			break;
		case 19:
		case 20:
			dopt_main();
			break;
		case 3:
			wait_sound();
			return;
		}
	}
}
