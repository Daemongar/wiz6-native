/* vars.c */
extern struct maze *map_store[14];		/* copies of the maps */
extern struct mevents *event_store[14];
extern int db_fd;
extern int msg_fd;
extern int mouse_on;
extern struct msghdr msg_hdr;
extern int msg_cache_tag[4];
extern unsigned char msg_page[1024];
extern char msg_cache[4][1024];
extern int msg_cur_page;
extern int msg_cache_next;
extern int msg_missing;
extern struct diskhdr disk_hdr;
extern struct masterhdr master;
extern struct window *active_window;
extern struct sound sounds[15];		/* 12-byte records */
extern struct scenhdr scen_hdr;
extern int mouse_click;		/* 1 if the last mouse_rect was a click */
extern struct rect click_rects[21];
extern int game_state;		/* selects the overlay main() runs next */
extern int game_state_arg;

extern int hdr_fd;
extern int pic_fd;
extern struct pchdr pcfile;		/* PCFILE.DBS header */
extern int next_state;
extern int text_delay;
extern int msg_delay;
extern int hardware;		/* 1 EGA, 0x1000 mouse */
extern int by_mouse;		/* 1 if the last choice was made with it */
extern int check_passed;		/* the question from the manual */
extern struct window *full_win;
extern struct window *view_win;		/* maze view */
extern struct window *left_win;
extern struct window *right_win;		/* party panels */
extern struct window *msg_win;
extern struct window *bottom_win;		/* last line */
extern struct window *cmd_win;		/* bottom right */
extern struct window *ally_win;
extern struct window *title_win;
extern struct maze *maze;
extern struct mevents *events;
extern int last_region;
extern int cur_x;
extern int cur_y;
extern int cur_lx;
extern int cur_ly;		/* inside the region */
extern int cur_region;
extern int cur_facing;		/* 0 north, 1 east, 2 south, 3 west */
extern int last_map;
extern int old_x;
extern int old_y;
extern int old_lx;
extern int old_ly;
extern int old_region;
extern int old_facing;		/* before the last step */
extern int event_side;
extern int sidestep;		/* 1 = the arrows move sideways instead of turning */
extern int secret_found;
extern int game_time;		/* in minutes */
extern int last_rest;
extern int rested;		/* time since the last rest */
extern char event_bits[14][10];		/* of each map, [map][10] */
extern char reload[2];		/* events, map were changed */
extern int cur_event;
extern int side_rule[4];		/* change to each side of this square made by an event */
extern struct timed effects[6];		/* spells on the party, see struct timed */
extern unsigned char has_event[96];		/* bit set of squares */
extern unsigned char lairs[96];		/* bit set of squares where monsters wait */
extern struct pc party[6];
extern int roster_id[6];		/* PCFILE.DBS number of each member */
extern int face_slot[6];		/* portrait slot of each member */
extern int nparty;
extern int cur_member;
extern int cur_item;
extern int fight_exp;		/* experience won */
extern int loot_rec;		/* chest record to open next */
extern struct monster *mon_recs[7];		/* monster record of each group */
extern struct group *groups[7];
extern struct sprite *sprites[12];		/* *[], combat draw list */
extern int nsprites;
extern struct window *foes_win;		/* combat: the monster groups */
extern struct window *order_win;		/* combat: the party's actions */
extern char fight_keys[20];
extern int grid[2][5];		/* int[2][5] combat positions: group number */
extern int ngroups;
extern int act_group;
extern int act_member;		/* whose turn it is */
extern int init_count;		/* initiative counting down */
extern int draw_step;		/* -3 show, -2 clear, -1 queue, 0-11 draw sprite */
extern int fight_over;
extern int no_escape;
extern int hit_ghosts;		/* 1 once the item that makes them solid was used */
extern unsigned char mon_dx[2][5];
extern unsigned char mon_dy[2][5];		/* random offset by [row][col] */
extern int back_row;		/* 1 = there is room for a second row */
extern int fight_mon;		/* monster of the next fight */
extern int in_lair;		/* 1 = not a chance meeting */
extern int cur_music;
extern unsigned char slot_pic[10];		/* picture loaded in each slot, 0xff = none */
extern char slot_busy[10];
extern struct picslot picslots[10];
extern struct frame anim_state[5][10];		/* animation each monster is in */
extern int anim_frame;
extern int puff_tick;
extern int door_frame;		/* of an opening door, 0 = closed */


/* the maze view */
extern int vdepth;
extern char view_a[4][3];
extern int view_b[4][3];
extern char view_c[4][3];
extern char vis[7][8];
extern char view_d[4][3];
extern int view_e[4][3];
extern int ndq;
extern struct dq dq[30];
extern int vparity;
extern int vparity2;
extern int vmaxdepth;
extern int vk_ahead;
extern int vk_left;
extern int vk_right;
extern int vk_sidel;
extern int vk_sider;

/* the camp at the start: base.c */
extern int anim_tick;
extern int anim_y;
extern int anim_x;
extern char menu_keys[80];
extern char roster_name[16][8];
extern int roster_sex[16];
extern int roster_race[16];
extern int roster_class[16];
extern int roster_slot[16];

/* maze.c, event.c */
extern char maze_keys[10];
extern char list_keys[10];
extern int need_view;		/* show_maze is due */
extern int has_moved;
extern int idle_count;
extern int skipped;		/* a key or click cut the pause short */
extern int bump_msg;
extern int need_redraw;
extern int need_clear;		/* of the prompt */
extern struct window *text_win;
extern int text_row;
extern int text_col;
extern int text_shown;
extern int ev_next;		/* 1 = go on with the next event */
extern int tumblers[6];

/* mele.c: combat */
extern int say_approach;
extern int npc_fight;
extern int no_advance;
extern char name_buf[80];
extern char text_buf[80];
extern int sliding[10][5];

/* pops.c: orders in combat */
extern int flip_y;
extern int flip_x;
extern struct window *flip_win;
extern int flip_now;
extern int flip_color[2];
extern char flip_text[2][24];
extern unsigned char targeted[5][9];

/* exec1.c, exec2.c: a round of combat */
extern int say_lines;
extern char who_buf[80];
extern char what_buf[80];
extern char verb_buf[80];
extern int backfired;
extern int puff_step[2][5];
extern int puff_sound;
extern int bolt_sound;
extern int has_paused;
extern int fizzled;

/* WTREA */
extern int chest_open;		/* 1: the lid is open */
extern int trea_puff_step;		/* of the opening puff, -1 = none */
extern int trap_step;		/* of the trap picture, -1 = none */
extern int chest_pic;		/* 0, 1 or -1 = no chest */
extern int chest_frame;
extern int trap_pic;
extern int victim;		/* party member the trap picture strikes */
extern int msg_row;		/* row of the message window for the next line */
extern char trap_name[2][20];
extern int trap;
extern int letter_ok[20];		/* 1: the letter belongs to the trap's name */
extern unsigned char letters[20];		/* seen while inspecting */
extern int nletters;
extern int knock_result;		/* 1 opened, 0 nothing, -1 set off the trap */
extern int spell_target;
extern int loot_id[6];
extern int loot_count[6];		/* charges */
extern char loot_name[6][18];
extern int loot_icon[6];
extern int nloot;
extern int loot_weight[6];
extern int loot_quest[6];		/* 1: can't be left behind */

/* pcmk.c: making characters */
extern struct window *sheet;
extern struct pc newpc;
extern char title_buf[80];
extern int skill_ok[30];
extern int bonus;
extern int class_ok[14];
extern struct window *prompt_win;
extern struct window *menu_win;
extern int cheat;

/* cvw1.c to cvw3.c: the character sheet */
extern int label_next;		/* which of the two blinking labels is next, -1 = none */
extern char msg_buf[80];
extern char list_names[10][16];		/* first list of the member on show */
extern int item_color[10];
extern char bag_names[12][16];		/* second list */
extern struct window *party_win;
extern struct window *label_win;
extern int label_x;
extern int label_y;
extern char label_text[2][24];
extern int label_color[2];
extern char num_buf[80];
extern int items_drawn;		/* 1: item_names is valid */

/* npc.c, talk.c: people */
extern int pose[10][5];		/* frame each figure is held in, 0 = any */
extern int hide_part;		/* 1 changes which parts of pictures 28 and 36 show */
extern int text_margin;
extern struct npc npc;
extern int npc_sound;		/* 0 = none */
extern int text_bottom;		/* last line of the text window */
extern int npc_num;
extern int npc_leaves;		/* 1: the npc walks off afterwards */
extern char npc_flags[2];		/* its event bits */
extern int show_gold;		/* 1: panels show gold instead of names */
extern int gold_given;
extern int charm;		/* added to the npc's liking for the party */
extern char rumor[80];
extern int nlist;
extern int list[22];		/* item slots on show */
extern char list_name[22][16];
extern int nwares;
extern int ware[30];
extern char ware_name[30][16];
extern unsigned char ware_kind[30];
extern int ware_count[30];
extern unsigned char ware_icon[30];
extern char ware_class[30][2];		/* classes able to use it */
extern char ware_race[30][2];
extern char ware_sex[30];
extern int ware_price[30];
extern int stock[30];		/* items for sale, 0 = sold */
extern int steal_heat;		/* makes each further try harder */
extern struct talk talk;		/* the sentence being parsed */
extern int asked;		/* 1: it had a question mark */
extern struct topic topics[100];
extern int ntopics;
extern char verbs[10][10];		/* TELL IS ARE AM HAVE WANT GIVE TAKE USE GET */
extern char fillers[7][10];		/* OF THE ABOUT FOR A AN SOME */
extern char phrases[10][10];		/* HI BYE YES NO MAYBE THANK SHIT FORGET HELP HA */
extern char auxiliaries[7][10];		/* DO CAN WILL MAY SHALL WOULD SHOULD */
extern struct pronoun pronouns[5];		/* what the party calls it, what the npc does */
extern char questions[7][10];		/* WHO WHAT WHEN WHERE WHICH WHY HOW */
extern char references[11][10];		/* IT THIS THAT ... */
extern char syn_table[38][50];		/* "WORD/SYNONYM/SYNONYM/" */
extern int last_kind;		/* of the word before, as parse_word returns it */
extern char word_not[10];
extern char word_to[10];
extern int msg_hi;
extern int msg_bye;
extern int speaker;
extern int nown;		/* topics of the npc's own, before the common ones */
extern int own_msgs;
extern int common_msgs;

/* WDOPT */
extern int result_msg;
extern int result_beep;
extern char prompt_buf[80];
extern int map_floor[5][5];		/* glyphs of the map cells */
extern int g_water;		/* the glyphs */
extern int g_sky;
extern int g_nwall;
extern int map_north[5][5];
extern int g_wwall;
extern int map_west[5][5];
extern int g_up;
extern int g_down;
extern int g_hole;
extern int g_pit;
extern int g_narch;
extern int g_ndoor;
extern int g_ngate;
extern int g_warch;
extern int g_wdoor;
extern int g_wgate;
extern int g_joint;
extern int map_joint[5][5];
extern int map_left;		/* place on the screen, in characters */
extern int map_top;
extern int g_border;
extern int g_floor;
extern int g_party;
extern int nusable;
extern int usable[22];		/* items that can be used */
extern char item_names[22][16];
extern int item_counts[102];

void reset_overlay(void);

/* tables.c */
extern int event_color;		/* of event texts */

extern int school_colors[6];		/* of the six schools of magic */

/* An opening door, by distance: how far it goes up and to the side per step */
extern int door_dy[4];
extern int door_dx[4];
extern int door_clip[4][2];		/* left and right limits */

/* Limits of the side walls, by distance */
extern int left_clip[4];
extern int right_clip[4];

extern int front_x[4][3];		/* x of what stands ahead, by distance and side */

/* Place of a puff of smoke, by row and column */
extern int puff_x[2][5];
extern int puff_y[2][5];

/* Columns in the order they are reached, by place in the party */
extern unsigned char reach_cols[6][5];

/* By combat position, [row][column] */
extern unsigned char draw_key[2][5];		/* drawing order */
extern char step_to[2][5];		/* where to advance: row * 10 + column */

extern unsigned char slide_dx[2][4];		/* [direction][step] monsters sliding in or out */

extern unsigned char has_charges[18];		/* by kind of item */

/* By spell number: school, level, cost, flags, target, casters */
extern struct spell spells[82];

/* Lines of the frame of a lock: x, y, character, length (+128 vertical) */
extern struct seg frame_segs[49];

/* Path of a missile or a puff: [kind][row][side][step] x, y */
extern unsigned char bolt_xy[17][2][2][3][2];

/* Characters for the state a character is in, -1 = none */
extern int status_icon[6];
extern int cond_icon[10];

/* Items that can be merged */
extern struct recipe recipes[9];

