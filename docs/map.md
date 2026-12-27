# The original

`skooldaze.tap`, 47971 bytes, CRC32 ACE3CBCD. `tools/map/map.json` has the place of every item, `tools/map/check.py` decodes them all into `build/map/`, and `tools/map/items.py` writes the table. This page says how the game works.

Richard Dymond's published disassembly, <https://github.com/skoolkid/skooldaze>, has the original's code with comments. Its bytes are those of this tape, but for variables. The numbers of commands and tasks in `src/rules/routines.h` are the addresses in it.

## The tape

| Offset | Length | What | In memory |
|---|---|---|---|
| 24 | 27 | the BASIC loader | |
| 76 | 6912 | the loading screen | 0x4000 |
| 6988 | 18 | machine code that loads the last block and jumps to 0x6900 | 0x5B00 |
| 7010 | 40960 | the game, in a block with no header | 0x6000 to 0xFFFF |

Nothing is packed, moved or protected. The offset of an address is 7010 + address - 0x6000.

## The skool

The skool is 96 cells wide and 21 high. The original counts its rows from 152, because row `y` of the table is in page `y`: 96 tile numbers from offset 0, and 96 attributes from 128. Columns 0 to 31, 32 to 63 and 64 to 95 each have 256 tiles of their own, at 0x8000, 0x8800 and 0x9000. The eight bytes of a tile are 256 apart.

The view is 32 cells wide. Its left column goes from 0 to 64 in steps of 8. When ERIC ends a step at column 22 of the view and faces right, the view goes 8 cells on. At column 9, facing left, it goes 8 cells back. The game stands still for the 28 frames that this takes.

The three floors are the rows 155, 162 and 169 for a person's top cell. Walls stop everybody between the columns 57 and 58 on the top floor, and 38 and 39 on the middle floor. The stairs at the left go from column 12 at the top to 19 at the bottom of a flight, those at the right from 77 to 70. Both flights of a side have the same columns.

The rooms are at 30608, a list for each floor with pairs of a column and a number: 0 private, 1 Reading Room, 2 Map Room, 3 White Room, 4 Exam Room, 5 library, 6 dinner hall, 7 none of these.

The three blackboards are 8 x 2 cells: Reading Room at column 42, row 155; White Room 26, 161; Exam Room 41, 161. Chalk goes into the tiles as cleared bits.

## The people

There are 21, in the order of drawing: little boys 1 to 11, MR WACKER, MR ROCKITT, MR WITHIT, MR CREAK, BOY WANDER, ANGELFACE, EINSTEIN, the two pellets, ERIC. The original's number is that plus 152, and the person's 32 bytes are at offset 96 of the page with that number. `person_t` in `src/rules/rules.h` has the same bytes.

A picture is 3 x 4 tiles. Its number is the person's state. Bit 7 is set when he faces right, and those pictures are mirrors of the others. The tile numbers are in the pages 173 to 184, a page for each cell, by columns. A tile has two bytes for each line, 256 apart: the ground is ORed with the first and ANDed with the second. Boys have their tiles at 0xB900 and teachers at 0xC900.

| Of each block of 8 states | |
|---|---|
| 0 to 3 | walk: 0 and 2 stand, 1 and 3 are in a stride |
| 5 | sits on a chair. Teachers: arm up |
| 6 | sits on the floor |
| 7 | lies on his back. Teachers: sit on the floor |

ERIC is 0, with 8 and 9 the catapult, 10 and 11 the fist, 12 and 13 the arm up. EINSTEIN is 16, ANGELFACE 32 (42 and 43 the fist), BOY WANDER 48 (56 and 57 the catapult, 60 and 61 writing), little boys 64, CREAK 72, WACKER 80, ROCKITT 88, WITHIT 96, the pellet 127.

## A pass

The main loop does this:

1. The clock of the lesson goes down by one. At 0 the next lesson starts.
2. The next three of the 20 others have a turn.
3. ERIC: what takes several passes goes on (a fall, a shot, a punch, a jump, a talk). If there is none, his timer goes down, and at 0 he ends a stride or takes a key.
4. The cells that changed are drawn again.
5. It waits for the next interrupt, if there was none since the last pass.

So a pass takes one frame, or longer when there is much to draw. In T-states it is close to 6446, plus 3265 for each cell drawn, plus 888 for each person who is in one of these cells, plus the sounds. `test/rules/time.py` fits these numbers to a log.

**Turns.** A person with bit 7 of `flags` moves only in every second turn. His `pace` counts down, and at 0 a random number gives the next count, 2 to 32, and for boys the pace. Teachers are always slow. Bit 5 keeps a person fast. In a turn a person does the first of these that he has:

1. `busy`: a fall, a punch, a shot, the search for a chair, the flight of a pellet.
2. `always`, beside the rest: trip people up, hit, fire, run, look for ERIC with the mumps.
3. `task`: a walk to a column, a staircase, speech, writing, wiping, the chase of ERIC.
4. His command. When it is over, the next one comes from his list.

**Random numbers.** The original adds 257 to a pointer, and takes the byte there XOR the frame counter. Here `chance()` in `src/main.c` gives them. The order in which the rules ask for them is part of the rules.

## Lessons

A lesson is 5376 passes. The timetable at 0xFE00 has 64 lessons, as numbers from 224 to 255. For a lesson, 0xAC00 + number has the teacher in the high half and the room in the low half. Each person has his own table at offset 224 of his page, with a command list for each lesson.

From 243 on, the lesson is a playtime. In a game, three playtimes of eight are special: ANGELFACE has mumps (243), EINSTEIN will tell on ERIC (244), BOY WANDER hid a pea-shooter (245).

The 48 command lists have their addresses at 0xFE80. A command is a routine's address with its operands. `command_do` in `src/rules/people.c` and `lesson_command` in `src/rules/lesson.c` have all of them. Lists wait for each other with 32 signals (`g.signals`). A signal is up when its bit is set:

| Signal | |
|---|---|
| 0 | the end of the lesson. It never comes up |
| 6, 7 | ERIC's lesson has started; EINSTEIN could tell that ERIC is absent |
| 4, 5 | what his teacher says next to ERIC when he finds him |
| 8 to 11 | the teacher is at the Map, Reading, Exam, White Room |
| 15 | EINSTEIN must speak |
| 16, 17 | the leader of the stampede is ready |
| 24 | little boy 10 waits for the answer |
| 26 to 29 | the special playtimes |

**A class with ERIC.** The teacher waits until EINSTEIN sits. If ERIC is absent, EINSTEIN says so, the teacher gives a page to read, and goes to find ERIC. When ERIC is in his room again, the teacher goes back to the start of the lesson in his list. If ERIC is there, EINSTEIN may tell (30 of 256) that ERIC hit him. Then he tells who wrote on the board: ERIC, or, when it was BOY WANDER, him in 200 of 256 and ERIC in the rest. The teacher wipes the board, writes a title (76 of 256), and then asks questions (240 of 256) or walks up and down. A teacher punishes EINSTEIN for a tale with a chance of 0, 16, 32 or 48 of 256, in the order WACKER, ROCKITT, WITHIT, CREAK.

**Questions.** WACKER multiplies two numbers from 32 to 99. The others take one of 21 pairs of words from 57088, 12 bytes each, and ask for the first or the second word. CREAK asks once in a lesson for the year of his birth, while ERIC needs his letter.

## Lines, points and the safe

All counts are in tens. A teacher sees ERIC when he is on the nearest floor, at most 10 cells away with no wall between them, faces him or stands on the same spot, and is not `busy`. Lines are 100 to 800: 5 x ((random & 14) + 2). At 10000 lines WACKER finds ERIC and the game is over.

| For | |
|---|---|
| a private room, a wrong room, no seat in class, the floor, the stairs | lines, from the check in each pass (`lines_eric`). It rests for 75 passes after a scolding, and the same teacher for 150 |
| a shot, a punch, a jump in sight of a teacher | lines at once |
| a teacher knocked down | he gives lines to the nearest of ERIC, BOY WANDER, ANGELFACE and EINSTEIN. For the last two they are points for ERIC |
| a pellet on ANGELFACE, a fist on him | 10, 30 |
| a shield on the top, middle, bottom floor | 100, 200, 400 |
| all 15 shields flash; the safe is open; all shields are dark again | 2000, 1000, 5000 |

`g.mode` goes 1 shields to hit, 2 the safe, 3 shields to hit again, and then back to 1 with a new year. In mode 2, WACKER, ROCKITT and WITHIT show their letter when they are knocked down. CREAK shows his when he comes to a class and ERIC wrote the year of CREAK's birth on the board. ERIC opens the safe with a jump at column 10 on the middle floor, when a board that he wrote on last starts with the four letters in the right order. WACKER's letter is the first, and it is one of A to P.

A pellet flies 13 cells and can hit from the 6th on. From the head of a teacher who sits on the floor, it goes 5 cells up, and can hit a shield there. ERIC can also stand on a boy who lies on his back, and jump from there.

## Keys

The table at 26656 has an entry for each letter, in a list with the letter that it stands for and its routine. O P Q A or 5 to 8 walk, S sits, F C 0 fire, H hits, J L jump, W writes until ENTER, U answers. A capital walks fast: 4 passes for each half of a step, and 9 for small letters. The keys come from the ROM, so a held key counts once, then after 35 frames, then every 5 frames. A Kempston joystick counts each time.

## Text and pictures

The font is at 0xD900 + letter for the width and at the next five pages for the pixel columns, the top row in bit 7. A text ends with 0. In speech, 3 goes on with eight spaces, 2 is a new line on a board, 16 to 24 stand for a name or for EINSTEIN's opening words, and 128 up for a word of the questions. ERIC and the seven others have their names at 55680, 14 bytes each, and the player can change them.

The boxes of the panel and the two bubbles of the teachers have 24 attributes, then 24 lines of 8 bytes: 60160, 60416, 60672, 60928, 61184. The speech bubble is in the tiles 239 to 255 of each part of the skool.

## Sounds

All are loops that switch the speaker, in T-states between two changes:

| Sound | Changes | Time | Code in slow memory |
|---|---|---|---|
| a step, a jump | 8 | 2532 | |
| a punch | 16 | 2532 | |
| the catapult | 128 | 13 p + 50; p from 256 down by 8 | |
| ERIC falls | 256 | the same; p from 256, then 1 up | |
| a shield | 16 times 64 | the same; p from 256 down by 2 | |
| the bell | 4600 | 1718 | yes |
| lines, first and second bubble | 10240, 5120 | 296, 686 | yes |
| the tunes at 32353, 32434, 32446 | from the table at 32263 | 13 p + 51 | yes |

A note is a byte: bits 7 to 4 the length, 3 to 1 the pitch in the table, bit 0 a pause before it. In slow memory the loop gets 147 of 224 T-states in each of the 192 lines of the screen, so these sounds are 1.27 times as long and have a rough tone. The original stops for every sound.

## Faults that are in the new game too

- ERIC always has his fourth picture in a stride up the stairs.
- Nobody who comes from the left finds the last chair of the Reading Room.
- A speech bubble protects a shield under it.
- After a special playtime's own list ends in a restart, a person takes the list of the ordinary playtime.
- A teacher who runs after ERIC to the left repeats two of his four pictures.
- The boards keep their chalk when a new game starts.
- The jump sounds like a step.
