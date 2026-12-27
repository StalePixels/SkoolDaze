/* Inside the bank `view`. */
#ifndef VIEW_H
#define VIEW_H

#include <arch/zxn.h>
#include "game.h"
#include "view/ramps.h"

/* The view works through MMU0 and MMU1, and has the original from 0xC000 up in
 * MMU2 and MMU3, where ORIG() finds it. Each function that the rules can call
 * puts MMU0 and MMU1 back with win_end(). */
#define WIN0 ((uint8_t *)0x0000)
#define WIN1 ((uint8_t *)0x2000)
#define win0(page) ZXN_NEXTREGA(REG_MMU0, page)
#define win1(page) ZXN_NEXTREGA(REG_MMU1, page)
#define win_end()  { ZXN_NEXTREGA(REG_MMU0, PAGE_ORIG + 1); ZXN_NEXTREGA(REG_MMU1, PAGE_ORIG + 2); }

/* view.c */
void program_colours(void);     /* in the palette that is selected */

/* text.c */
void text_bits(uint8_t *bits, const uint8_t *text);
void bits_draw(const uint8_t *bits, uint8_t rows, uint8_t x, uint8_t y, uint8_t ink, uint8_t paper);
void panel_draw(void);

/* cast.c */
void cast_load(void);
void cast_reset(void);
void cast_hide(void);
void cast_one(uint8_t state, uint8_t slice, int16_t x, uint8_t y);
void cast_pass(void);
void cast_frame(uint8_t part);

#endif
