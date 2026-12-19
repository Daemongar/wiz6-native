/* types.h: the data of the game. Structures marked PACKED are read from its files as they are. */

#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

#define PACKED __attribute__((packed))

/* The small header files that stay in memory. */

struct masterhdr {		/* MASTER.HDR, 0x42 bytes, DS:3300: by record type, see db_io */
	int16_t recsize[10];
	int16_t count[10];		/* +14 */
	char f28[16];
	char packed[10];	/* +38: 1 = records are compressed */
} PACKED;

struct diskhdr {		/* DISK.HDR, 0x2bc bytes, DS:3044 */
	int16_t id;			/* number of the disk that is in */
	int16_t f2;
	int32_t base[10];		/* +04: file offset of each record type */
	unsigned char maps[16];	/* +2c: record numbers on this disk: of maps and events */
	unsigned char npcs[64];	/* +3c */
	unsigned char chests[256];	/* +7c */
	unsigned char mons[256];	/* +17c */
	unsigned char pics[64];	/* +27c */
} PACKED;

struct scenhdr {		/* SCENARIO.HDR and the start of a saved game, 0x19e bytes, DS:33f8 */
	char bits[16][10];	/* event flags of each map */
	char killed[8];		/* +0a0: bit set of monsters that count, once killed */
	char npc_bits[80][2];	/* +0a8: flags of each npc */
	char dirs[4][20];	/* +148: directories: [0] and [1] the game's disks, [3] saved
				   games; [2] is the sound card: type, port high, port low */
	unsigned char sound_mode, msg_speed;	/* +198 */
	unsigned char layout;	/* +19a: how the game is installed, 0-5 */
	unsigned char difficulty;	/* +19b: 0 normal, 1 easy, 2 expert */
	unsigned char mouse, adapter;	/* +19c */
} PACKED;

struct sound {			/* 12 bytes; SOUNDnn.SND table at DS:3344 */
	int16_t data;		/* 0 */
	int16_t f2;			/* 2 */
	int32_t len;		/* 4: file length; 0 = alias of sound `data` */
	int16_t slow;		/* 8: the higher, the slower it plays */
	unsigned char vol;	/* 10 */
	unsigned char mode;	/* 11: 1 wait for its end, 2 not while another plays */
} PACKED;


struct window {
	unsigned char w, h;	/* +00 size in character cells */
	unsigned char x, y;	/* +02 position */
	unsigned char layer;	/* +04 higher ones cover lower ones */
	unsigned char flags;	/* +05 1: hidden, 2: shows the hidden page */
	unsigned char cx, cy;	/* +06 cursor */
	char frame[8];		/* +08 frame characters; all 0 = no frame */
	unsigned char cells[][2];	/* the characters: code, then font (1-4) or 16 * the color */
};

struct item {			/* 8 bytes */
	int16_t id, weight;
	unsigned char kind;		/* +4 */
	unsigned char glyph;
	unsigned char charges;		/* +6: or how many */
	unsigned char flags;		/* +7: 1 equipped, 2 cursed, 4 fits the second hand,
				   8 two hands, 0x40 can't be dropped */
} PACKED;

struct dice { int16_t base; unsigned char n, sides; } PACKED;	/* base + n d sides */

struct slot {			/* 16 bytes, two per party member at +f0 */
	struct dice dmg;
	unsigned char special[8];	/* +4: percent chance of each special effect */
	unsigned char poison;	/* +c: strength of the poison special[2] gives */
	unsigned char range;	/* 0 close, 1 extended, 2 thrown, 3 long */
	char hit;		/* to-hit bonus */
	unsigned char ways;	/* bit set of ways to attack: 0 swing, 1 thrust, 2 bash,
				   3 melee, 4 throw, 5 punch, 6 kick, 7 lash, 8 shoot */
} PACKED;

struct pc {			/* party member, 0x1b0 bytes */
	char name[8];
	int32_t age;			/* +08 in days */
	int32_t exp;			/* +0c */
	int32_t kills;			/* +10 */
	int32_t gold;
	int16_t hp, maxhp, sp, maxsp;	/* +18: sp is stamina; spell points are mana */
	int16_t load, maxload;		/* +20: weight carried, in tenths */
	int16_t level;
	int16_t lives;			/* +26: starts at 1, one more each time raised from the dead */
	struct { int16_t cur, max; } mana[6];	/* +28: by school */
	struct item items[22];		/* +40 */
	struct slot slots[2];		/* +f0 */
	unsigned char equip[8];		/* +110: item index or 0xff; 0-1 are the hands */
	unsigned char picks[4];		/* +118: spells still to pick, by caster kind */
	unsigned char mana_regen[6];	/* +11c: gained by resting, and with each level */
	unsigned char cond[10];		/* +122 */
	unsigned char stats[8];		/* +12c: str int pie vit dex spd per kar */
	unsigned char skill[0x1e];	/* +134: in percent */
	unsigned char resist[0xe];	/* +152: in percent */
	char ac[8];			/* +160: 0 natural, 2 shield?, 3-7 by body part */
	char react[0x20];		/* +168: from karma */
	char spells[0x10];		/* +188: bit set of known spells */
	char endings[4];		/* +198: bit set of endings reached */
	unsigned char portrait;		/* +19c */
	unsigned char race;		/* +19d */
	unsigned char sex;		/* +19e: 1 female */
	unsigned char klass;		/* +19f */
	unsigned char title;		/* +1a0: with klass picks the title */
	unsigned char status;		/* +1a1: 0 able to act, 2 petrified, 3 dead */
	unsigned char heal, drain;	/* +1a2: hp per turn, from items */
	unsigned char poison;		/* +1a4: strength */
	unsigned char tiring;		/* +1a5: stamina each step costs, by load */
	unsigned char rest_hp, rest_sp;	/* +1a6: hp and stamina (percent) gained by resting */
	unsigned char points;		/* +1a8: unspent bonus points */
	unsigned char swings;		/* +1a9: swings per attack */
	unsigned char attacks;		/* +1aa: attacks per round */
	unsigned char init;		/* +1ab: initiative bonus */
	unsigned char nitems;		/* +1ac: items in the first list */
	unsigned char nbag;		/* +1ad: items in the second list (from items[10]) */
	char hit_pen;			/* +1ae: to-hit penalty, better with each level */
	unsigned char old_level;	/* +1af: level in the class left, 0 = passed it */
} PACKED;

struct picslot {
	unsigned char hdr[4];	/* +000 */
	int32_t buf;		/* +004: size of the .PIC file */
	unsigned char fx[0x31];	/* +008: x of each frame, normal and mirrored; the
				   last one is the spare fy[0] */
	unsigned char fy[0x1b];	/* +039: y offset per glyph */
	unsigned char anim[10];	/* +054: first animation of each part of the picture */
	unsigned char nanims[10];	/* +05e: how many it can pick from */
	unsigned char cel[10];	/* +068: first cel of each animation */
	unsigned char ncels[9];	/* +072: how many it has */
	struct cel {		/* +07b */
		unsigned char key, glyph, base, range;
	} cels[40];
	unsigned char f11b;
	char off[2][5][2];	/* +11c: x,y offset per position */
	unsigned char f130, f131;
	unsigned char back_frame;	/* +132: shown in the back row, 0 = none */
	unsigned char f133;
	unsigned char n;	/* +134 */
	unsigned char fixed;	/* +135: doesn't move; animation * 25 + cel, or 0xff */
	unsigned char jitter_x, jitter_y;	/* +136: random offset */
	unsigned char nparts;	/* +138 */
	unsigned char f139;	/* always 5 */
} PACKED;				/* 0x13a bytes */

struct spell {
	unsigned char school, lvl, cost;
	unsigned char flags;	/* 1 can fizzle, 2 can backfire */
	unsigned char target;
	unsigned char casters;	/* bit set of caster kinds that can learn it */
};

struct itemrec {			/* item database record, 0x4a bytes */
	char name[16];
	int32_t price;			/* +10: each, or for a full set */
	struct dice charges;		/* +14 */
	struct dice dmg;		/* +18; use 4: maze level and two of its flags */
	int16_t spell;			/* +1c: power * 256 + spell */
	int16_t weight;			/* +1e */
	unsigned char resist[14];	/* +20: added to struct pc resist */
	unsigned char special[8];	/* +2e: like those in struct slot */
	char classes[2], races[2];	/* +36: bit sets of who can use it */
	char sexes;			/* +3a */
	unsigned char flags;		/* +3b: 2 can't be given up, 4 two hands, 8 fits the second hand */
	unsigned char kind, glyph;	/* +3c */
	unsigned char hide;		/* +3e: how hard it is to identify */
	unsigned char curse;		/* +3f: shown as a code by the identify spell */
	unsigned char range, poison;	/* +40: like those in struct slot */
	unsigned char heal, drain;	/* +42: hp per turn, like those in struct pc */
	unsigned char gift;		/* +44: effect when first put on, see equip_menu */
	unsigned char use;		/* +45: special effect when used */
	char ac, hit;			/* +46: bonuses */
	unsigned char ways;		/* +48: bit set of ways to attack */
	unsigned char f49;
} PACKED;

struct chest {			/* treasure database record (db_io 7), 0x28 bytes */
	struct {
		int16_t a, b;
		unsigned char kind;	/* 1 gold b to a, 2 item a + rnd(b), 4 experience a * b */
		unsigned char pct;
	} loot[6];
	char traps[2];			/* +24: bit set of possible traps */
	unsigned char f26;
	unsigned char pic;		/* +27: 0 = not in a chest */
} PACKED;

struct timed { int16_t time, power; } PACKED;	/* minutes left */
				/* effects[], spells on the party, by: */
#define DIRECTION 0			/* time: shows the compass; power: 1 = flying */
#define BLADE 1				/* better to-hit */
#define DETECT 2			/* percent chance of noticing secrets */
#define ARMORPLATE 3
#define SCREEN 4			/* magic screen */
#define LEVITATE 5			/* no damage from traps underfoot */

/* Maze data: DS:4faa -> map (0x542 bytes), DS:4fa8 -> events (0x6cc). */

struct maze {			/* DS:4faa -> */
	unsigned char mons[0x60];	/* monsters met: [group][4][3], the last index by rarity */
	unsigned char north[0xc0];	/* +060 2 bits a square: 0 open, 1 doorway, 2 wall, 3 door */
	unsigned char east[0xc0];	/* +120 the same for the east side */
	unsigned char ox[12];	/* +1e0 the map is 12 regions of 8 x 8; where they lie */
	unsigned char oy[12];	/* +1ec */
	unsigned char feature[0x180];	/* +1f8 4 bits a square: FEATURES in tools/data.py */
	unsigned char facing[0xc0];	/* +378 2 bits: side the feature is on, 0 north */
	char f438[2];
	unsigned char pit[0x60];	/* +43a 1 bit: falling in kills, on some maps water or a slide */
	unsigned char noceil[0x60];	/* +49a 1 bit: drawn without a ceiling */
	unsigned char lair_x[0x18];	/* +4fa 3-bit x [region][5]: monsters wait on this square and all open ones around it */
	unsigned char lair_y[0x18];	/* +512 3-bit y */
	unsigned char groups[12];	/* +52a 4 bits: two encounter groups a region... */
	unsigned char group_pct[12];	/* +536 ...and the percent chance of the first */
} PACKED;

struct mevents {		/* DS:4fa8 -> */
	int16_t msg[0x90];		/* +000 message shown first */
	int16_t delay[0x90];	/* +120 */
	int16_t bits[0x90];		/* +240 packed parameters */
	unsigned char kind[0x90];	/* +360: see run_events */
	unsigned char x[0x90];	/* +3f0 */
	unsigned char y[0x90];	/* +480 */
	unsigned char z[0x90];	/* +510 */
	unsigned char flag[0x90];	/* +5a0 */
	unsigned char arg[0x90];	/* +630 */
	unsigned char first[12];	/* +6c0 first event of each region */
} PACKED;

/* Combat data: groups 0 (party), 1-3 (monsters) and 6 (allies). */

struct member {			/* one monster of a group, 0x2c bytes */
	int level;
	int hp, maxhp, sp, maxsp;
	int arg[2];		/* +0a: of the action, and of its second attack */
	unsigned char cond[10];	/* +0e */
	unsigned char init[4];	/* +18: initiative of each attack, 0 = none */
	unsigned char hand[2];	/* +1c: attack number of each attack */
	unsigned char action;	/* +1e: 0 fight, 1 parry, 3 spell, 4 item, 8 breath... */
	unsigned char tgroup, tmember;	/* +1f: target */
	unsigned char nact;	/* +21: the attack it's at */
	unsigned char status;	/* +22: 2 can't act, 3 dead */
	unsigned char poison;	/* +23: strength */
	unsigned char blink;	/* +24: rounds left of blinking in and out */
	unsigned char blink_at;	/* +25: initiative at which it does */
	char ac_mod, hit_mod, dmg_mod, speed_mod;	/* +26 */
	char pos;		/* +2a: row*10 + col, -1 = none */
	char away;		/* +2b: 1 hidden, -1 being found, 2 fled, 3 blinked out */
};

struct group {			/* 0x1a0 bytes, DS:43a8 */
	struct member m[9];
	unsigned char wards[6];	/* +18c: magic shields; they wear off */
	unsigned char clouds[4];	/* +192: lingering clouds: power */
	unsigned char cloud_init[4];	/* +196: initiative at which they strike */
	unsigned char mon;	/* +19a */
	unsigned char slot;	/* +19b picture slot */
	unsigned char vague;	/* +19c: 1 until it's clear what they are */
	unsigned char count;	/* +19d */
	unsigned char nable[2];	/* +19e: [0] members able to act */
};

struct monster {		/* MONSTERS database record (db_io 4) */
	char name[2][2][16];	/* [identified][plural] */
	int32_t exp;		/* +40 */
	struct slot att[3];	/* +44: same layout as a party member's weapon slots */
	struct dice num;	/* +74 group size */
	struct dice hp;		/* +78 */
	struct dice sp;		/* +7c: stamina */
	unsigned char att_kind[3];	/* +80: kind of each attack, 0 = none */
	unsigned char weapon[3];	/* +83: item glyph of each attack, 0 = none */
	unsigned char stats[4];	/* +86: str int dex spd */
	unsigned char spells[10];	/* +8a: spells, likeliest first */
	unsigned char resist[0xe];	/* +94: in percent */
	unsigned char treasure[2];	/* +a2: chest record when met by chance, or not */
	unsigned char ally[2];	/* +a4 */
	unsigned char ally_pct[2];
	unsigned char cast_pct, fa9, breath_pct;	/* +a8: chance of doing it */
	unsigned char power_pct;	/* +ab: makes the group look stronger; always 0 */
	char fac[2];
	unsigned char part[2][8];	/* +ae: chance of hitting each body part, of being hit */
	char ac[8];		/* +be: by body part; 0 natural */
	char way_ac[10];	/* +c6: ac against each way of attacking */
	unsigned char type;	/* +d0: class, or 11 animal?, 14 undead, 15 demon, 16 ghost... */
	unsigned char pic;	/* +d1 */
	unsigned char music;	/* +d2 */
	unsigned char init;	/* +d3: initiative bonus */
	unsigned char swings;	/* +d4: per attack */
	unsigned char attacks;	/* +d5: per round */
	unsigned char sex;	/* +d6 */
	unsigned char regen;	/* +d7: hp per round */
	unsigned char breath;	/* +d8 */
	unsigned char special;	/* +d9: special hit: 3 tires, b drains hp */
	unsigned char kill_bit, fdb;	/* +da: in killed */
	unsigned char flags;	/* +dc: 1 note the kill, 4 leaves after cond[6] */
	unsigned char fdd;
} PACKED;				/* 0xde bytes */

struct frame { unsigned char anim, cel, ticks; };	/* ticks: time left */

struct sprite {			/* draw list entry, 0x18 bytes */
	int x, y;
	int left, right;	/* +4: cut off here */
	char str[12];
	unsigned char key;	/* +14: draw order */
	unsigned char slot, flip, f17;
};

/* People met in the maze (WMNPC overlay). */

struct npc {			/* database record (db_io 5), 0x8e bytes */
	char name[16];
	struct {		/* +10: what the npc reacts to, see npc_event */
		int16_t a;
		unsigned char b, c, kind, script;
	} ev[8];
	int16_t script[20];		/* +40: script steps (db_io 6) by script number */
	int16_t topics;		/* +68: first message about its own topics */
	int16_t greeting;		/* +6a: messages; 0 = none */
	int16_t hi, bye, rumors;
	int16_t sell_pct, buy_pct;	/* +72: of the list price */
	int16_t wants[2];		/* +76: items it takes even if they can't be given up */
	int32_t gold;		/* +7a */
	unsigned char start[8];	/* +7e: scripts run before each menu */
	unsigned char mon;	/* +86: monster it fights as */
	unsigned char pic;
	unsigned char f88;
	unsigned char level;	/* +89 */
	unsigned char f8a;
	unsigned char wares;	/* +8b: treasure record of what it sells */
	char music;		/* +8c: from 14 on music, below that a sound */
	unsigned char flags;	/* +8d: 2 no trade, 4 can't be charmed, 8 or mind-read */
} PACKED;

struct step {			/* of a script (db_io 6: 8 to a record) */
	int16_t a;
	unsigned char b, op;	/* see run_script */
} PACKED;

struct talk {			/* the sentence being parsed, 0x42 bytes */
	int topic, plural;	/* -1 = none */
	int verb;		/* index in verbs, -1 = none */
	int phrase;		/* in phrases */
	int last_topic, last_plural, last_verb, last_question;
	int who, what, when, where, which, why, how;
	int does;		/* starts with DO */
	int question;
	int aux;		/* an auxiliary follows the subject */
	int not;
	int yes, no, maybe, hi;
	int bye;		/* ends the conversation */
	int f30;
	int thank, swear;
	int subject, object, person;	/* in pronouns */
	int topic2, plural2, verb2;
};

struct topic {
	int link;		/* < 0: that many topics before this one is the same */
	unsigned char word[18];		/* singular, then how to make the plural */
};

struct rect { unsigned char x1, y1, x2, y2; };

/* Character view (WPCVW overlay). */


struct enc {				/* effects of the load, see burden */
	int ac;				/* penalties */
	int hit1, hit2;			/* to hit, by hand */
	int swings, attacks;
	int sp, regen;
};

struct range {			/* MSG.HDR: what messages a block has */
	int16_t first;		/* first message number in this block */
	int16_t offset;		/* offset of the first message in its page */
	unsigned char count;
	unsigned char page;	/* 1 KB page of the message file */
} PACKED;

struct msghdr {			/* MSG.HDR, 0x13ee bytes, DS:0848 */
	int16_t nblocks;		/* how many are in use */
	struct range blocks[850];
} PACKED;

/* Save files: NEWGAME.DBS, SAVEGAME.DBS and PCFILE.DBS (see FORMATS.md). They start
 * with struct scenhdr from hdr.h. */

struct savestate {		/* 0x42 bytes after the scenario records */
	int16_t map;
	int16_t x, y, lx, ly, region, facing;	/* lx, ly: inside the region */
	int16_t last_map;
	int16_t old_x, old_y, old_lx, old_ly, old_region, old_facing;	/* before the last step */
	int32_t clock, last_rest;	/* +1c */
	int32_t rested;		/* +24: time since the last rest */
	struct timed effects[6];	/* +28: spells on the party: time left, power */
	int16_t nparty;
} PACKED;

struct pchdr {			/* PCFILE.DBS header, 0x18 bytes, DS:4fd0 */
	int16_t recsize;
	int16_t count;		/* character slots */
	int32_t base;		/* offset of the first */
	unsigned char status[16];	/* of each slot: 0 free, 1 roster, 2 party */
} PACKED;

/* Maze view, see mazeview.c. */

struct dq {			/* maze draw queue entry, 11 bytes */
	int x, y, a, b;
	unsigned char slot, glyph, c;
};

struct seg { unsigned char x, y, c, n; };	/* line of the frame of a lock */
struct pronoun { char from[10], to[10]; };
struct recipe { int16_t a, b, result; };		/* items that can be merged */

/* The sizes in the files. */
#define SIZE(type, size) typedef char type##_has_its_size[sizeof(struct type) == (size) ? 1 : -1]
SIZE(masterhdr, 0x42);
SIZE(diskhdr, 0x2bc);
SIZE(scenhdr, 0x19e);
SIZE(pc, 0x1b0);
SIZE(maze, 0x542);
SIZE(mevents, 0x6cc);
SIZE(itemrec, 0x4a);
SIZE(monster, 0xde);
SIZE(npc, 0x8e);
SIZE(chest, 0x28);
SIZE(picslot, 0x13a);
SIZE(sound, 0xc);
SIZE(savestate, 0x42);
SIZE(pchdr, 0x18);
SIZE(msghdr, 0x13ee);
SIZE(item, 0x8);
SIZE(slot, 0x10);
SIZE(dice, 0x4);
SIZE(timed, 0x4);
SIZE(step, 0x4);
SIZE(range, 0x6);
#undef SIZE

#endif
