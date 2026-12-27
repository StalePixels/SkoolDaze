/* The rules of the game. They change the state and never draw. What must be
 * seen or heard, they ask for with the functions at the end of this file.
 * Nothing here is hardware, so the rules compile for the computer too.
 *
 * docs/map.md has the rules in words. The numbers of the routines, such as
 * GO_TO, are the addresses that the original's command lists have for them.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The original's memory, 0x8000 to 0xFFFF. The rules run with it in MMU0 to
 * MMU3, so an address of the original less 0x8000 is a pointer. */
#ifdef HOST
extern uint8_t orig_memory[65536];
#define ORIG(a) (orig_memory + (uint16_t)(a))
#define PACKED __attribute__((packed))
#else
#define ORIG(a) ((uint8_t *)((uint16_t)(a) - 0x8000))
#define PACKED
#endif

/* --- everybody ------------------------------------------------------------
 *
 * The numbers are those of the original less 152. The order is the order of
 * drawing: ERIC is in front. */
enum {
    BOY_1 = 0, BOY_10 = 9, BOY_11 = 10,
    WACKER = 11, ROCKITT, WITHIT, CREAK,
    WANDER = 15, ANGELFACE, EINSTEIN,
    PELLET_WANDER = 18, PELLET_ERIC, ERIC,
    PEOPLE
};
#define NOBODY 0xFF
#define ORIG_NUMBER(n) ((uint8_t)((n) + 152))

/* Bytes 96 to 127 of the original's character buffers, in their order. */
typedef struct PACKED {
    uint8_t state;              /* the picture. Bit 7: faces right */
    uint8_t y, x;               /* in cells; y counts from 152 */
    uint16_t command;           /* the command of his list that runs. High byte 0: none */
    uint8_t to_y, to_x;         /* where a command sends him. ERIC: see eric.c */
    uint8_t walks;
    uint8_t repeat;
    uint16_t task;              /* what the command waits for */
    uint8_t arg, arg2;          /* of the task: a distance, or a text */
    uint16_t sub;               /* a text inside the text */
    uint16_t busy;              /* what goes before all else, such as a fall */
    uint8_t count;              /* of `busy` */
    uint8_t before;             /* the picture before `busy` */
    uint8_t unused[2];
    uint16_t list;              /* the next byte of his command list */
    uint16_t list_start;
    uint8_t unused2;
    uint8_t flags;
    uint8_t pace;               /* passes to the next choice of a pace */
    uint16_t always;            /* what he does beside his command */
    uint8_t unused3[2];
} person_t;

#define FACES_RIGHT   0x80      /* in state */
#define FLAG_RESTART  0x01      /* in flags: takes his list from the start */
#define FLAG_ADULT    0x10
#define FLAG_FAST     0x20      /* always fast */
#define FLAG_SLOW     0x80      /* moves in every second turn */

extern person_t people[PEOPLE];

/* --- the state ------------------------------------------------------------*/

#define STATUS_FIRES   0x01
#define STATUS_HITS    0x02
#define STATUS_JUMPS   0x04
#define STATUS_TOLD    0x08     /* little boy 10 speaks to him */
#define STATUS_DOWN    0x10
#define STATUS_WRITES  0x20
#define STATUS_SITS    0x80

enum { MODE_DEMO, MODE_FLASH, MODE_SAFE, MODE_UNFLASH };

typedef struct {
    uint8_t position;           /* the next free column, 0 to 127. Bit 6: the lower line */
    uint8_t writer;             /* the original's number, or 0: clean */
    uint8_t text[4];            /* the first four letters of ERIC. Bit 7: free */
    uint8_t eric_position;
} board_t;

typedef struct {
    uint8_t left;               /* the first column of the view, 0 to 64 */
    uint8_t lip_x, lip_y;       /* the lip of the speech bubble. 0: nobody speaks */
    uint8_t battle;             /* the year of MR CREAK's birth */
    uint8_t year[4];
    uint8_t code[4];            /* of the safe */
    uint8_t letters[4];         /* that each teacher knows */
    board_t boards[3];
    uint8_t stand_delay;        /* demo */
    uint16_t hiscore, score, lines;     /* all in tens */
    uint8_t signals[4];         /* events of the lesson, see docs/map.md */
    uint8_t year_asked;
    uint8_t timer, stride;      /* passes to ERIC's next move; not 0: he is in a stride */
    uint8_t mode;
    uint8_t shields;            /* that are left */
    uint8_t lines_delay, lines_teacher;
    uint8_t lesson;             /* teacher in the high half, room in the low */
    uint8_t down_delay;
    uint8_t action;             /* the clock of a shot, a punch or a jump */
    uint16_t clock;             /* passes to the bell */
    uint8_t lesson_number;
    uint8_t status;             /* of ERIC */
    uint8_t key;                /* the last one, as the key table has it */
    uint8_t moved;              /* the last one who had his turn */
    uint8_t no_lines;
    uint8_t over;               /* ERIC goes home */
} state_t;

extern state_t g;

/* Tables of the original below 0x8000. */
typedef struct {
    uint8_t regions[28];        /* 30608: rooms, top, middle and bottom floor */
    uint8_t places[8];          /* 27082 */
    uint8_t questions[26];      /* 31256 */
    uint8_t keys[160];          /* 26624: what a key does */
    uint8_t tunes[206];         /* 32263 */
    uint8_t edges[17];          /* 30115: the sides of a teacher's bubble */
    uint8_t controls[44];       /* 26836: the question for the keys */
} tables_t;

extern tables_t tables;

#define FLOOR_TOP    155
#define FLOOR_MIDDLE 162
#define FLOOR_BOTTOM 169

/* Cells of the view to draw again in the original, for the time of a pass:
 * a bit for each, 4 bytes for each of 21 rows, and a spare row. */
extern uint8_t dirty[88];
uint8_t drawn_people(void);

/* --- the rules ------------------------------------------------------------*/

void *rules_new(uint8_t demo);  /* a new game */
void *rules_pass(void);         /* one turn of the main loop */

/* Between the files of the rules. */
#define DONE  0                 /* his turn is over */
#define AGAIN 1                 /* he goes on with what is next */

extern const uint8_t bits[8];           /* 1 << n */
enum { CHAIR_HERE, CHAIR_TURN, CHAIR_ON };
enum { WAY_HERE, WAY_UP, WAY_DOWN, WAY_LEFT, WAY_RIGHT };

void mark(const person_t *p);
void mark_cells(uint8_t y, uint8_t x);
void mark_row(uint8_t y, uint8_t x);
void pose(person_t *p, uint8_t state, uint8_t y, uint8_t x);
void pose_state(person_t *p, uint8_t state);
void people_move(void);
void lists_set(person_t *p, uint8_t id);
uint8_t on_floor(uint8_t y);            /* not on a staircase */
uint8_t near_floor(uint8_t y);
uint8_t jump_floor(uint8_t y);
uint8_t chase(const person_t *p, uint8_t to_y, uint8_t to_x);
uint8_t chair(uint8_t right, uint8_t y, uint8_t x);
void sit(person_t *p);
uint8_t punch(person_t *p);             /* who it hit, or NOBODY */
void launch(person_t *pellet, uint8_t state, uint8_t y, uint8_t x);
uint8_t seen_at(uint8_t y, uint8_t x);  /* the teacher who sees it, or NOBODY */
uint8_t seen(const person_t *p);
uint8_t region_of(uint8_t y, uint8_t x);
uint8_t shield_hit(uint8_t y, uint8_t x);
void score_add(uint8_t tens);
void mode_next(void);
void lines_check(void);
void give_lines(uint8_t who, uint8_t text, uint8_t y, uint8_t x);
void lines_nearest(const person_t *teacher);
void lines_eric(void);
void letter_reveal(const person_t *teacher);
uint8_t board_of(const person_t *p);
void chalk(uint8_t board, uint8_t *position, uint8_t letter);
void speech_end(void);
uint8_t speak_start(person_t *p);
uint8_t speak_wait(person_t *p);
uint8_t speak_on(person_t *p);
uint8_t next_letter(person_t *p);
void eric_position(uint8_t *y, uint8_t *x);
uint8_t eric_present(void);
uint8_t lesson_command(person_t *p);
uint8_t eric_do(void);
void eric_stride(void);
void eric_key(uint8_t key);
void eric_write(uint8_t key);
uint8_t demo_key(void);

/* --- what the rules ask for -----------------------------------------------*/

uint8_t chance(void);           /* a random byte */
uint8_t frames_low(void);       /* the low byte of the Spectrum's frame count */
uint8_t key_get(void);          /* a new key as ASCII, or 0 */

void show_scroll(uint8_t right);        /* the view goes 8 cells to the right or the left */
void show_shield(uint8_t y, uint8_t x); /* its FLASH bit changed */
void show_flash_off(void);
void show_chalk(uint8_t board, uint8_t position, uint8_t letter);
void show_wipe(uint8_t board, uint8_t column);
void show_bubble(void);                 /* at g.lip_x, g.lip_y */
void show_bubble_letter(uint8_t letter);
void show_bubble_off(void);
void show_lines(uint8_t who, uint8_t tens, uint8_t text, uint8_t y, uint8_t x);
void show_letter(uint8_t letter, uint8_t y, uint8_t x);
void show_number(uint8_t which);
void show_lesson(void);                 /* g.lesson, or the demo's text */
void show_text(uint16_t text);          /* two lines in the lesson box */

enum { NUMBER_SCORE, NUMBER_LINES, NUMBER_HISCORE };
enum { SOUND_WALK, SOUND_HIT, SOUND_JUMP, SOUND_SHOT, SOUND_DOWN, SOUND_SHIELD, SOUND_BELL,
       SOUND_LINES_1, SOUND_LINES_2, TUNE_THEME, TUNE_SHIELDS };
void sound(uint8_t which);

#endif
