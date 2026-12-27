/* What the program is made of: the memory plan, the clock, the sound and the
 * view. rules/rules.h has the rules. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- Memory: 8K pages. SPO/OGE's own are in spooge.h ----------------------
 *
 * 18 to 23    Layer 2
 * 44, 45      the bank `rules`
 * 46, 47      the bank `view`
 * 48 to 52    the original, 0x6000 to 0xFFFF (gfx/pictures.json)
 * 53 to 70    the skool, one byte a pixel: 3 parts of 256 x 168, 6 pages each,
 *             with the rows as Layer 2 has them
 * 71 to 75    the cast as sprite patterns, 512 bytes a picture
 * 76          the panel, 256 x 24
 * 77 to 82    the stage, 256 x 192
 * 83          the clean boards from 0, what a speech bubble covers from 0x0C00 to
 *             0x103F, and the copper's list from 0x1800
 */
#define PAGE_L2     SPO_PAGE_L2
#define BANK_RULES  22
#define BANK_VIEW   23
#define PAGE_ORIG   48
#define PAGE_SKOOL  53
#define PAGE_CAST   71
#define PAGE_PANEL  76
#define PAGE_STAGE  77
#define PAGE_UNDER  83

/* The data of the game's own in the NEX, in this order (tools/scene.py). */
#define SIZE_SKOOL  43008U      /* one of three */
#define SIZE_PANEL  6144U
#define SIZE_CAST   36864U
#define SIZE_STAGE  49152U
#define SIZE_OWN    (3UL * SIZE_SKOOL + SIZE_PANEL + SIZE_CAST + SIZE_STAGE)

#define AREA_ROWS   168         /* the skool; the panel is below it */

/* --- The clock: main.c ----------------------------------------------------
 *
 * A pass of the rules takes the time that it took the original. The unit is
 * 1/256 of a frame of the 48K Spectrum, 69888 T-states. */
#define FRAME_T 69888UL

extern uint16_t frame_time;     /* units in a video frame: 256 at 50 Hz */
extern uint8_t clock50;         /* the original's frame counter */

void wait_time(uint32_t t);     /* T-states of the original, with a still picture */

/* --- Sound: sound.c ------------------------------------------------------ */

void sound_start(void);
void sound_frame(void);         /* in the interrupt */
void sound_stop(void);
extern uint32_t sound_time;     /* T-states of the sounds since it was cleared */

/* --- Keys: keys.c -------------------------------------------------------- */

void keys_scan(void);           /* in the interrupt */
void keys_forget(void);
extern uint8_t kempston;

/* --- To the hardware in the vertical blank: send.c ----------------------- */

#define SPRITES     (PEOPLE * 4)
#define UPLOADS     6           /* pictures of the cast in one frame */

extern uint8_t sprites[SPRITES * 5];
extern uint8_t upload_slot[UPLOADS], upload_picture[UPLOADS], uploads;
extern uint16_t scroll;         /* the first pixel column of the view */
extern uint16_t column_x;       /* columns of the skool that come into view */
extern uint8_t column_count;
extern volatile uint8_t ready;  /* 1: send all this in the next blank */

void send_frame(void);

/* --- The view: bank view ------------------------------------------------- */

extern uint8_t arg[5];          /* of the functions below */

void *view_load(void);          /* once: masks and originals become pictures */
void *view_game(void);          /* an empty skool, and the panel */
void *view_pass(void);          /* after a pass: who moves, and how far */
void *view_frame(uint8_t part); /* `part` 16ths of the pass */
void *view_flash(uint8_t on);
void *view_scroll(void);        /* the columns up to scroll + arg[0], or - arg[1] */
void *view_shield(void);
void *view_flash_off(void);
void *view_chalk(void);
void *view_wipe(void);
void *view_bubble(void);
void *view_bubble_letter(void);
void *view_bubble_off(void);
void *view_lines(void);
void *view_reprimand(void);
void *view_letter(void);
void *view_lines_off(void);
void *view_number(void);
void *view_lesson(void);
void *view_text(void);
void *front_names(void);

#endif
