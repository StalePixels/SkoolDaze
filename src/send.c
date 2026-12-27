/* What goes to the hardware in the vertical blank: the scroll, the columns
 * that come into view, the pictures of the cast and the sprites. The interrupt
 * calls it, so it is in main memory and puts MMU0 and MMU1 back. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game.h"

uint8_t sprites[SPRITES * 5];
uint8_t upload_slot[UPLOADS], upload_picture[UPLOADS], uploads;
uint16_t scroll, column_x;
uint8_t column_count;
volatile uint8_t ready;

/* A picture of the cast, 512 bytes, to the pattern RAM. */
static void picture_out(const uint8_t *from) __naked __z88dk_fastcall __preserves_regs(d,e,iyl,iyh)
{
    (void)from;
__asm
    ld bc,0x5B
    ld a,32
picture_block:                ; 16 bytes
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jp nz,picture_block
    ret
__endasm;
}
/* The same in C:
static void picture_out(const uint8_t *from)
{
    uint16_t n;

    for (n = 512; n; --n)
        IO_SPRITE_PATTERN = *from++;
}
 */

static uint8_t rows;

/* `rows` rows of column_count pixels, from 0x2000 + at to at. */
static void columns_out(uint16_t at) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)at;
__asm
    ld a,(_rows)
columns_row:
    ld d,h
    ld e,l
    set 5,h
    ld bc,(_column_count)
    ld b,0
    push de
    ldir
    pop hl
    inc h
    dec a
    jr nz,columns_row
    ret
__endasm;
}
/* The same in C:
static void columns_out(uint16_t at)
{
    uint8_t y, x;

    for (y = 0; y != rows; ++y, at += 256)
        for (x = 0; x != column_count; ++x)
            *(uint8_t *)(at + x) = *(uint8_t *)(0x2000 + at + x);
}
 */

void send_frame(void)
{
    uint8_t slot0, slot1, i, page, n;

    if (!ready)
        return;
    slot0 = ZXN_READ_REG(REG_MMU0);
    slot1 = ZXN_READ_REG(REG_MMU1);
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (uint8_t)scroll);
    if (column_count) {
        page = PAGE_SKOOL + 6 * (uint8_t)(column_x >> 8);
        for (i = 0; i != 6; ++i) {
            ZXN_NEXTREGA(REG_MMU0, PAGE_L2 + i);
            ZXN_NEXTREGA(REG_MMU1, page + i);
            rows = i == 5 ? AREA_ROWS - 160 : 32;
            columns_out((uint8_t)column_x);
        }
        column_count = 0;
    }
    for (i = 0; i != uploads; ++i) {
        n = upload_picture[i];
        ZXN_NEXTREGA(REG_MMU1, PAGE_CAST + (n >> 4));
        IO_SPRITE_SLOT = upload_slot[i] << 1;
        picture_out((const uint8_t *)0x2000 + ((uint16_t)(n & 15) << 9));
    }
    uploads = 0;
    IO_SPRITE_SLOT = 0;
    z80_otir(sprites, 0x57, 210U);
    z80_otir(sprites + 210, 0x57, (uint8_t)(SPRITES * 5 - 210));
    ZXN_NEXTREGA(REG_MMU0, slot0);
    ZXN_NEXTREGA(REG_MMU1, slot1);
    ready = 0;
}
