# What is different from the original

## Fixed bugs

| In the original | Where |
|---|---|
| Stamina above 327 is shown as a wrong percentage, and going up a level then gives the wrong stamina: 16-bit numbers run over. | `view_member`, `cvw1.c`; `cvw3.c` |
| Going back to change a member's orders in combat can mark the wrong monsters as targets, or write outside of the table. | `mark_targets`, `pops.c` |
| Giving a person 32,768 gold or more is refused, or gives another amount. | `give`, `npc.c` |
| A member without a second hand weapon can be offered an option for one, depending on what is in memory. | `party_actions`, `pops.c` |
| Monsters that blink: the message gets a random number as its last argument. | `run_round`, `exec2.c` |
| A fighter without a target reads the status of one from a random place. | `act`, `exec2.c` |
| When too many things are to be drawn, or no monster can be picked as a target, the game hangs and beeps. | `queue_glyph`, `add_sprite`, `pick_target` |
| Records from the database are written a byte or two past the end of their buffer. | `db_io`, `msg.c` |
| The mouse pointer leaves traces at the left edge after it was at the right one. | |
| The game stops for a moment while some sounds play, because it needs the memory. | |
| "Insert the savegame disk" if there is no saved game. | `load_game`, `base.c` |

## Left out

- Floppy disks: no installation, no questions for disks, no paths in the options.
- CGA, Tandy and Hercules graphics, and all sound cards: the sounds are played like those of the PC speaker,
  but through your sound device.
- The question from the manual. In the files sold today every answer is right anyway.

## New

- A window of any size, full screen, volume.
- Saved games are written next to the old one first, so a crash never costs the old one.
- The game's folder is only read.
- Mouse and keyboard can be mixed: an arrow key shows what is selected, and moving the mouse brings the
  pointer back. In the original the selection isn't shown while the mouse is turned on.
- Holding an arrow key doesn't run on after it is let go.
- The speed is the same on every computer.
