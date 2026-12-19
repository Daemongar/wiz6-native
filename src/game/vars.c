/* All variables. Those of an overlay are cleared when it starts (reset_overlay). */

#include "game.h"

struct maze *map_store[14];	/* copies of the maps */
struct mevents *event_store[14];
int db_fd;
int msg_fd;
int mouse_on;
struct msghdr msg_hdr;
int msg_cache_tag[4];
unsigned char msg_page[1024];
char msg_cache[4][1024];
int msg_cur_page;
int msg_cache_next;
int msg_missing;
struct diskhdr disk_hdr;
struct masterhdr master;
struct window *active_window;
struct sound sounds[15];	/* 12-byte records */
struct scenhdr scen_hdr;
int mouse_click;		/* 1 if the last mouse_rect was a click */
struct rect click_rects[21];
int game_state;			/* selects the overlay main() runs next */
int game_state_arg;

int hdr_fd;
int pic_fd;
struct pchdr pcfile;		/* PCFILE.DBS header */
int next_state;
int text_delay;
int msg_delay;
int hardware;			/* 1 EGA, 0x1000 mouse */
int by_mouse;			/* 1 if the last choice was made with it */
int check_passed;		/* the question from the manual */
struct window *full_win;
struct window *view_win;	/* maze view */
struct window *left_win;
struct window *right_win;	/* party panels */
struct window *msg_win;
struct window *bottom_win;	/* last line */
struct window *cmd_win;		/* bottom right */
struct window *ally_win;
struct window *title_win;
struct maze *maze;
struct mevents *events;
int last_region;
int cur_x;
int cur_y;
int cur_lx;
int cur_ly;			/* inside the region */
int cur_region;
int cur_facing;			/* 0 north, 1 east, 2 south, 3 west */
int last_map;
int old_x;
int old_y;
int old_lx;
int old_ly;
int old_region;
int old_facing;			/* before the last step */
int event_side;
int sidestep;			/* 1 = the arrows move sideways instead of turning */
int secret_found;
int game_time;			/* in minutes */
int last_rest;
int rested;			/* time since the last rest */
char event_bits[14][10];	/* of each map, [map][10] */
char reload[2];			/* events, map were changed */
int cur_event;
int side_rule[4];		/* change to each side of this square made by an event */
struct timed effects[6];	/* spells on the party, see struct timed */
unsigned char has_event[96];	/* bit set of squares */
unsigned char lairs[96];	/* bit set of squares where monsters wait */
struct pc party[6];
int roster_id[6];		/* PCFILE.DBS number of each member */
int face_slot[6];		/* portrait slot of each member */
int nparty;
int cur_member;
int cur_item;
int fight_exp;			/* experience won */
int loot_rec;			/* chest record to open next */
struct monster *mon_recs[7];	/* monster record of each group */
struct group *groups[7];
struct sprite *sprites[12];	/* *[], combat draw list */
int nsprites;
struct window *foes_win;	/* combat: the monster groups */
struct window *order_win;	/* combat: the party's actions */
char fight_keys[20];
int grid[2][5];			/* int[2][5] combat positions: group number */
int ngroups;
int act_group;
int act_member;			/* whose turn it is */
int init_count;			/* initiative counting down */
int draw_step;			/* -3 show, -2 clear, -1 queue, 0-11 draw sprite */
int fight_over;
int no_escape;
int hit_ghosts;			/* 1 once the item that makes them solid was used */
unsigned char mon_dx[2][5];
unsigned char mon_dy[2][5];	/* random offset by [row][col] */
int back_row;			/* 1 = there is room for a second row */
int fight_mon;			/* monster of the next fight */
int in_lair;			/* 1 = not a chance meeting */
int cur_music;
unsigned char slot_pic[10];	/* picture loaded in each slot, 0xff = none */
char slot_busy[10];
struct picslot picslots[10];
struct frame anim_state[5][10];	/* animation each monster is in */
int anim_frame;
int puff_tick;
int door_frame;			/* of an opening door, 0 = closed */

/* ---- The overlays ---- */

/* the maze view */
int vdepth;
char view_a[4][3];
int view_b[4][3];
char view_c[4][3];
char vis[7][8];
char view_d[4][3];
int view_e[4][3];
int ndq;
struct dq dq[30];
int vparity;
int vparity2;
int vmaxdepth;
int vk_ahead;
int vk_left;
int vk_right;
int vk_sidel;
int vk_sider;

/* the camp at the start: base.c */
int anim_tick;
int anim_y;
int anim_x;
char menu_keys[80];
char roster_name[16][8];
int roster_sex[16];
int roster_race[16];
int roster_class[16];
int roster_slot[16];

/* maze.c, event.c */
char maze_keys[10];
char list_keys[10];
int need_view;			/* show_maze is due */
int has_moved;
int idle_count;
int skipped;			/* a key or click cut the pause short */
int bump_msg;
int need_redraw;
int need_clear;			/* of the prompt */
struct window *text_win;
int text_row;
int text_col;
int text_shown;
int ev_next;			/* 1 = go on with the next event */
int tumblers[6];

/* mele.c: combat */
int say_approach;
int npc_fight;
int no_advance;
char name_buf[80];
char text_buf[80];
int sliding[10][5];

/* pops.c: orders in combat */
int flip_y;
int flip_x;
struct window *flip_win;
int flip_now;
int flip_color[2];
char flip_text[2][24];
unsigned char targeted[5][9];

/* exec1.c, exec2.c: a round of combat */
int say_lines;
char who_buf[80];
char what_buf[80];
char verb_buf[80];
int backfired;
int puff_step[2][5];
int puff_sound;
int bolt_sound;
int has_paused;
int fizzled;

/* WTREA */
int chest_open;			/* 1: the lid is open */
int trea_puff_step;			/* of the opening puff, -1 = none */
int trap_step;			/* of the trap picture, -1 = none */
int chest_pic;			/* 0, 1 or -1 = no chest */
int chest_frame;
int trap_pic;
int victim;			/* party member the trap picture strikes */
int msg_row;			/* row of the message window for the next line */
char trap_name[2][20];
int trap;
int letter_ok[20];		/* 1: the letter belongs to the trap's name */
unsigned char letters[20];	/* seen while inspecting */
int nletters;
int knock_result;		/* 1 opened, 0 nothing, -1 set off the trap */
int spell_target;
int loot_id[6];
int loot_count[6];		/* charges */
char loot_name[6][18];
int loot_icon[6];
int nloot;
int loot_weight[6];
int loot_quest[6];		/* 1: can't be left behind */

/* pcmk.c: making characters */
struct window *sheet;
struct pc newpc;
char title_buf[80];
int skill_ok[30];
int bonus;
int class_ok[14];
struct window *prompt_win;
struct window *menu_win;
int cheat;

/* cvw1.c to cvw3.c: the character sheet */
int label_next;			/* which of the two blinking labels is next, -1 = none */
char msg_buf[80];
char list_names[10][16];	/* first list of the member on show */
int item_color[10];
char bag_names[12][16];		/* second list */
struct window *party_win;
struct window *label_win;
int label_x;
int label_y;
char label_text[2][24];
int label_color[2];
char num_buf[80];
int items_drawn;		/* 1: item_names is valid */

/* npc.c, talk.c: people */
int pose[10][5];		/* frame each figure is held in, 0 = any */
int hide_part;			/* 1 changes which parts of pictures 28 and 36 show */
int text_margin;
struct npc npc;
int npc_sound;			/* 0 = none */
int text_bottom;		/* last line of the text window */
int npc_num;
int npc_leaves;			/* 1: the npc walks off afterwards */
char npc_flags[2];		/* its event bits */
int show_gold;			/* 1: panels show gold instead of names */
int gold_given;
int charm;			/* added to the npc's liking for the party */
char rumor[80];
int nlist;
int list[22];			/* item slots on show */
char list_name[22][16];
int nwares;
int ware[30];
char ware_name[30][16];
unsigned char ware_kind[30];
int ware_count[30];
unsigned char ware_icon[30];
char ware_class[30][2];		/* classes able to use it */
char ware_race[30][2];
char ware_sex[30];
int ware_price[30];
int stock[30];			/* items for sale, 0 = sold */
int steal_heat;			/* makes each further try harder */
struct talk talk;		/* the sentence being parsed */
int asked;			/* 1: it had a question mark */
struct topic topics[100];
int ntopics;
char verbs[10][10];		/* TELL IS ARE AM HAVE WANT GIVE TAKE USE GET */
char fillers[7][10];		/* OF THE ABOUT FOR A AN SOME */
char phrases[10][10];		/* HI BYE YES NO MAYBE THANK SHIT FORGET HELP HA */
char auxiliaries[7][10];	/* DO CAN WILL MAY SHALL WOULD SHOULD */
struct pronoun pronouns[5];	/* what the party calls it, what the npc does */
char questions[7][10];		/* WHO WHAT WHEN WHERE WHICH WHY HOW */
char references[11][10];	/* IT THIS THAT ... */
char syn_table[38][50];		/* "WORD/SYNONYM/SYNONYM/" */
int last_kind;			/* of the word before, as parse_word returns it */
char word_not[10];
char word_to[10];
int msg_hi;
int msg_bye;
int speaker;
int nown;			/* topics of the npc's own, before the common ones */
int own_msgs;
int common_msgs;

/* WDOPT */
int result_msg;
int result_beep;
char prompt_buf[80];
int map_floor[5][5];		/* glyphs of the map cells */
int g_water;			/* the glyphs */
int g_sky;
int g_nwall;
int map_north[5][5];
int g_wwall;
int map_west[5][5];
int g_up;
int g_down;
int g_hole;
int g_pit;
int g_narch;
int g_ndoor;
int g_ngate;
int g_warch;
int g_wdoor;
int g_wgate;
int g_joint;
int map_joint[5][5];
int map_left;			/* place on the screen, in characters */
int map_top;
int g_border;
int g_floor;
int g_party;
int nusable;
int usable[22];			/* items that can be used */
char item_names[22][16];
int item_counts[102];

#define CLEAR(v) memset(&v, 0, sizeof v)

/* In DOS, loading an overlay cleared its variables. */
void reset_overlay(void)
{
	CLEAR(vdepth);
	CLEAR(view_a);
	CLEAR(view_b);
	CLEAR(view_c);
	CLEAR(vis);
	CLEAR(view_d);
	CLEAR(view_e);
	CLEAR(ndq);
	CLEAR(dq);
	CLEAR(vparity);
	CLEAR(vparity2);
	CLEAR(vmaxdepth);
	CLEAR(vk_ahead);
	CLEAR(vk_left);
	CLEAR(vk_right);
	CLEAR(vk_sidel);
	CLEAR(vk_sider);
	CLEAR(anim_tick);
	CLEAR(anim_y);
	CLEAR(anim_x);
	CLEAR(menu_keys);
	CLEAR(roster_name);
	CLEAR(roster_sex);
	CLEAR(roster_race);
	CLEAR(roster_class);
	CLEAR(roster_slot);
	CLEAR(maze_keys);
	CLEAR(list_keys);
	CLEAR(need_view);
	CLEAR(has_moved);
	CLEAR(idle_count);
	CLEAR(skipped);
	CLEAR(bump_msg);
	CLEAR(need_redraw);
	CLEAR(need_clear);
	CLEAR(text_win);
	CLEAR(text_row);
	CLEAR(text_col);
	CLEAR(text_shown);
	CLEAR(ev_next);
	CLEAR(tumblers);
	CLEAR(say_approach);
	CLEAR(npc_fight);
	CLEAR(no_advance);
	CLEAR(name_buf);
	CLEAR(text_buf);
	CLEAR(sliding);
	CLEAR(flip_y);
	CLEAR(flip_x);
	CLEAR(flip_win);
	CLEAR(flip_now);
	CLEAR(flip_color);
	CLEAR(flip_text);
	CLEAR(targeted);
	CLEAR(say_lines);
	CLEAR(who_buf);
	CLEAR(what_buf);
	CLEAR(verb_buf);
	CLEAR(backfired);
	CLEAR(puff_step);
	CLEAR(puff_sound);
	CLEAR(bolt_sound);
	CLEAR(has_paused);
	CLEAR(fizzled);
	CLEAR(chest_open);
	CLEAR(trea_puff_step);
	CLEAR(trap_step);
	CLEAR(chest_pic);
	CLEAR(chest_frame);
	CLEAR(trap_pic);
	CLEAR(victim);
	CLEAR(msg_row);
	CLEAR(trap_name);
	CLEAR(trap);
	CLEAR(letter_ok);
	CLEAR(letters);
	CLEAR(nletters);
	CLEAR(knock_result);
	CLEAR(spell_target);
	CLEAR(loot_id);
	CLEAR(loot_count);
	CLEAR(loot_name);
	CLEAR(loot_icon);
	CLEAR(nloot);
	CLEAR(loot_weight);
	CLEAR(loot_quest);
	CLEAR(sheet);
	CLEAR(newpc);
	CLEAR(title_buf);
	CLEAR(skill_ok);
	CLEAR(bonus);
	CLEAR(class_ok);
	CLEAR(prompt_win);
	CLEAR(menu_win);
	CLEAR(cheat);
	CLEAR(label_next);
	CLEAR(msg_buf);
	CLEAR(list_names);
	CLEAR(item_color);
	CLEAR(bag_names);
	CLEAR(party_win);
	CLEAR(label_win);
	CLEAR(label_x);
	CLEAR(label_y);
	CLEAR(label_text);
	CLEAR(label_color);
	CLEAR(num_buf);
	CLEAR(items_drawn);
	CLEAR(pose);
	CLEAR(hide_part);
	CLEAR(text_margin);
	CLEAR(npc);
	CLEAR(npc_sound);
	CLEAR(text_bottom);
	CLEAR(npc_num);
	CLEAR(npc_leaves);
	CLEAR(npc_flags);
	CLEAR(show_gold);
	CLEAR(gold_given);
	CLEAR(charm);
	CLEAR(rumor);
	CLEAR(nlist);
	CLEAR(list);
	CLEAR(list_name);
	CLEAR(nwares);
	CLEAR(ware);
	CLEAR(ware_name);
	CLEAR(ware_kind);
	CLEAR(ware_count);
	CLEAR(ware_icon);
	CLEAR(ware_class);
	CLEAR(ware_race);
	CLEAR(ware_sex);
	CLEAR(ware_price);
	CLEAR(stock);
	CLEAR(steal_heat);
	CLEAR(talk);
	CLEAR(asked);
	CLEAR(topics);
	CLEAR(ntopics);
	CLEAR(verbs);
	CLEAR(fillers);
	CLEAR(phrases);
	CLEAR(auxiliaries);
	CLEAR(pronouns);
	CLEAR(questions);
	CLEAR(references);
	CLEAR(syn_table);
	CLEAR(last_kind);
	CLEAR(word_not);
	CLEAR(word_to);
	CLEAR(msg_hi);
	CLEAR(msg_bye);
	CLEAR(speaker);
	CLEAR(nown);
	CLEAR(own_msgs);
	CLEAR(common_msgs);
	CLEAR(result_msg);
	CLEAR(result_beep);
	CLEAR(prompt_buf);
	CLEAR(map_floor);
	CLEAR(g_water);
	CLEAR(g_sky);
	CLEAR(g_nwall);
	CLEAR(map_north);
	CLEAR(g_wwall);
	CLEAR(map_west);
	CLEAR(g_up);
	CLEAR(g_down);
	CLEAR(g_hole);
	CLEAR(g_pit);
	CLEAR(g_narch);
	CLEAR(g_ndoor);
	CLEAR(g_ngate);
	CLEAR(g_warch);
	CLEAR(g_wdoor);
	CLEAR(g_wgate);
	CLEAR(g_joint);
	CLEAR(map_joint);
	CLEAR(map_left);
	CLEAR(map_top);
	CLEAR(g_border);
	CLEAR(g_floor);
	CLEAR(g_party);
	CLEAR(nusable);
	CLEAR(usable);
	CLEAR(item_names);
	CLEAR(item_counts);
}
