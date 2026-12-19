# What is different from the original

## Fixed bugs

These are the bugs of the original that are known so far; [BUGS.md](https://github.com/Daemongar/wiz6-decomp/blob/master/BUGS.md)
in wiz6-decomp explains where they come from.

### In play

| In the original | Now | Where |
|---|---|---|
| Giving a person 32,768 gold or more is refused, or gives another amount. | Any amount that the member has can be given. | `give`, `npc.c` |
| The weight that a character can carry never goes up, however much strength or vitality they gain. | It goes up with them, by the rule for new characters. Characters in old saved games get what they missed. It never goes down. | `burden`, `max_load`, `shared.c` |
| Forcing something open and picking a lock run as fast as the computer. On a fast one the bars are a blur, and the member who strains loses stamina so fast that they soon faint. | Each reading is shown for 50 ms, on every computer. A key counts for the reading that is on the screen. | `pick_lock` (by strength), `force_lock` (by skill), `event.c`; `wait_gauge`, `input.c` |
| The karma of a new character rolls too fast to be read on a fast computer. | 50 ms for each number. | `roll_karma`, `pcmk.c` |
| Monsters can be immune to Nuclear Blast, Deadly Air, Mind Flay and Word of Death, depending on the experience of the second member (the "level 7 spell bug"). Some copies of the game have a player's patch for it, others don't. | These spells work as in the patch, whatever copy of the game is used. | `cast_spell`, `exec2.c` |
| Cursed items are like any other: nothing makes them stick, so the spell Remove Curse has nothing to do. | A cursed item can't be taken off, dropped, traded or sold once it is equipped, and the game says that it is cursed. Remove Curse destroys what is cursed; items that are needed later are only freed. A cursed item that was already worn in an old saved game can still be taken off once. | `equip_menu`, `cvw3.c`; `cvw_cast_effect`, `cvw1.c` |
| Changing profession again before the old level is reached makes the game forget the highest level, so hit points, stamina and other gains start again too early. | The highest level counts. | `change_class`, `cvw2.c` |
| Going back to change a member's orders in combat can mark the wrong monsters as targets already taken, or write outside of the table. | The right ones are marked. | `mark_targets`, `pops.c` |
| "Block" can be offered in combat to a member with nothing in the second hand, depending on what is in memory. | Only with a shield. | `party_actions`, `pops.c` |
| Stamina above 327 is shown as a wrong percentage, 900 of 900 as 27%. | The right percentage. | `draw_sheet`, `cvw1.c`; `raise_vitals`, `cvw3.c` |
| Giving an item that can't be given up may end the trade, depending on what is left in a register. | The trade goes on. | `give`, `npc.c` |
| The mouse pointer leaves traces at the left edge after it was at the right one. | No traces. | `draw_pointer`, `screen.c` |

### Hangs and memory

| In the original | Now | Where |
|---|---|---|
| When too many things are to be drawn, the game beeps forever. In a big fight with many spells it can also write a picture's place over the first member, who suddenly loses health and stamina and gets many conditions at once (the "mass status condition bug"). | What is too much isn't drawn. | `queue_glyph`, `mazeview.c`; `add_sprite`, `shared.c`; `meet_add_sprite`, `npc.c` |
| Going up a level when all skills are at 100 never ends: the points can't be spent, and the skill screen can't be left. | The screen closes when nothing can go up any more. | `cvw_skills_screen`, `cvw3.c` |
| When treasure has an item that the party can't leave behind and everybody's hands and bags are full, the screen can't be left. | The member who is to take it can drop something for it. | `share_loot`, `make_room`, `trea.c` |
| When no monster can be picked as a target, the game beeps forever. | The first one is taken. | `pick_target`, `pops.c` |
| A fighter without a target looks at the status of one in a random place. | That is skipped. | `act`, `exec2.c` |
| The message when a monster blinks in or out gets a random number as its last argument. | It is always 0. | `run_round`, `exec2.c` |
| Records from the database are written a byte or two past the end of their buffer. | Only what fits is copied. | `db_io`, `msg.c` |
| Before the first event of a map, the table of events is read in front of its start. | It starts at the first one. | `find_event`, `mazeview.c` |

### Gone with the DOS code

- The game hangs while a sound plays, at some speeds of the computer.
- A Hercules card isn't found on a fast computer, and a missing graphics card opens a file with a random name.
- The game stops for a moment while some sounds play, because it needs their memory.

## Left out

- Floppy disks: no installation, no questions for disks, no paths in the options.
- CGA, Tandy and Hercules graphics, and all sound cards: the sounds are played like those of the PC speaker,
  but through your sound device.
- The question for the savegame disk if there is no saved game: the game just says so.
- The question from the manual. In the files sold today every answer is right anyway.

## New

- A window of any size, full screen, volume.
- Saved games are written next to the old one first, so a crash never costs the old one.
- The game's folder is only read.
- A click on a member's portrait opens their review screen, while walking and in the party options.
- Mouse and keyboard can be mixed: an arrow key shows what is selected, and moving the mouse brings the
  pointer back. In the original the selection isn't shown while the mouse is turned on.
- Holding an arrow key doesn't run on after it is let go.
- The speed is the same on every computer.
