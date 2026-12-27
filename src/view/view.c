/* The skool on Layer 2.
 *
 * The whole skool is in RAM. Layer 2 has 32 columns of it, and column x of the
 * skool is always in column x & 31. So a cell has the same place in its page
 * of the skool and in its page of Layer 2, and a move of the view is a scroll
 * and some new columns. */
#include <stdint.h>
#include <string.h>
#include "view/view.h"

#include "sprite/sprite.h"
#include "layer2/layer2.h"

static uint8_t bubble_tiles[17][8];     /* the lip, then two rows of 8 */

#define CLEAN  0x0000           /* in PAGE_UNDER: 3 boards, 16 cells of 64 bytes */
#define UNDER  0x0C00           /* 17 cells under a bubble */

static uint8_t flash_y[16], flash_x[16], flashes, flash_on, flash_clock;

static const uint8_t board_y[3] = { 3, 9, 9 }, board_x[3] = { 42, 26, 41 };

/* --- cells --------------------------------------------------------------- */

/* The skool in WIN1 at a cell. y counts from 0. */
static uint16_t cell_open(uint8_t y, uint8_t x)
{
    win1(PAGE_SKOOL + 6 * (x >> 5) + (y >> 2));
    return (uint16_t)(y & 3) << 11 | (uint8_t)(x << 3);
}

static uint8_t in_view(uint8_t x)
{
    return (uint8_t)(x - g.left) < 32;
}

/* 8 x 8 pixels from 0x2000 + at to at. */
static void cell_out(uint16_t at) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)at;
__asm
    ld a,8
cell_row:
    ld d,h
    ld e,l
    set 5,h
    push de
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop hl
    inc h
    dec a
    jr nz,cell_row
    ret
__endasm;
}
/* The same in C:
static void cell_out(uint16_t at)
{
    uint8_t y, x;

    for (y = 0; y != 8; ++y, at += 256)
        for (x = 0; x != 8; ++x)
            WIN0[at + x] = WIN1[at + x];
}
 */

static void cell_show(uint8_t y, uint8_t x)
{
    uint16_t at;

    if (!in_view(x))
        return;
    at = cell_open(y, x);
    win0(PAGE_L2 + (y >> 2));
    cell_out(at);
}

/* A cell to or from 64 bytes of PAGE_UNDER. */
static void cell_keep(uint8_t y, uint8_t x, uint16_t to, uint8_t back)
{
    uint8_t *p = WIN1 + cell_open(y, x), *q = WIN0 + to, r, c;

    win0(PAGE_UNDER);
    for (r = 8; r; --r, p += 248)
        for (c = 8; c; --c, ++p, ++q)
            if (back)
                *p = *q;
            else
                *q = *p;
}

static void cell_bits(uint8_t y, uint8_t x, const uint8_t *bits)
{
    uint8_t *p = WIN1 + cell_open(y, x), r, b, c;

    for (r = 8; r; --r, p += 248) {
        b = *bits++;
        for (c = 8; c; --c, b <<= 1)
            *p++ = b & 128 ? C_INK : C_PAPER;
    }
}

/* --- the start ----------------------------------------------------------- */

/* The original's ink turns the bits of the mask over. */
static void ink_apply(uint8_t *p, const uint8_t *bits, uint16_t step)
{
    uint8_t r, b, c;

    for (r = 8; r; --r, bits += step, p += 248)
        for (b = *bits, c = 8; c; --c, b <<= 1, ++p)
            if (b & 128)
                *p = ~*p;
}

static void skool_load(void)
{
    uint8_t x, y;

    for (y = 0; y != 21; ++y)
        for (x = 0; x != 96; ++x) {
            ZXN_NEXTREGA(REG_MMU2, PAGE_SKOOL + 6 * (x >> 5) + (y >> 2));
            ink_apply((uint8_t *)0x4000 + ((uint16_t)(y & 3) << 11 | (uint8_t)(x << 3)),
                      ORIG(0x8000 + ((uint16_t)(x >> 5) << 11) + *ORIG(((uint16_t)(152 + y) << 8) + x)), 256);
        }
}

static void panel_load(void)
{
    uint8_t x, y, b = 0, c, *p;
    const uint8_t *bits;

    ZXN_NEXTREGA(REG_MMU2, PAGE_PANEL);
    for (x = 0; x != 2; ++x) {
        bits = ORIG(x ? 60928 + 24 : 61184 + 24);
        for (y = 0; y != 24; ++y) {
            p = (uint8_t *)0x4000 + ((uint16_t)y << 8) + (x ? 192 : 0);
            for (c = 0; c != 64; ++c, ++p) {
                if (!(c & 7))
                    b = *bits++;
                if (b & 128)
                    *p = ~*p;
                b <<= 1;
            }
        }
    }
}

/* Colours as 0xRGB in the palette that is selected. */
static void colours(uint8_t first, const uint16_t *c, uint8_t n, uint8_t front)
{
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    for (; n; --n, ++c) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)(*c >> 3) & 0xE0 | (uint8_t)(*c >> 2) & 0x1C | (uint8_t)*c >> 1 & 3);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)*c & 1 | front);
    }
}

void program_colours(void)
{
    static const uint16_t skool[3] = { V_CHALK, V_PAPER, V_INK };
    static const uint16_t text[8] = { V_TEXT };
    static const uint16_t lines[5] = { V_LINES, V_LINES_BACK };

    colours(C_CHALK, skool, 3, 0);
    colours(C_TEXT, text, 8, 0);
    colours(C_LINES, lines, 5, 128);
}

void *view_load(void)
{
    uint8_t b, i, r;

    skool_load();
    panel_load();
    ZXN_NEXTREGA(REG_MMU2, PAGE_ORIG + 3);
    for (i = 0; i != 17; ++i)
        for (r = 0; r != 8; ++r)
            bubble_tiles[i][r] = *ORIG(0x8000 + ((uint16_t)r << 8) + 239 + i);
    cast_load();
    for (b = 0; b != 3; ++b)
        for (i = 0; i != 16; ++i)
            cell_keep(board_y[b] + (i >> 3), board_x[b] + (i & 7), CLEAN + ((uint16_t)b << 10) + ((uint16_t)i << 6), 0);
    win_end();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x50);     /* writes Layer 2's second */
    program_colours();
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU);
    sp_spr_transparency_set(0x33);
    sp_spr_clip_set(0, 255, 0, (uint8_t)(AREA_ROWS - 1));
    cast_hide();
    return 0;
}

void *view_game(void)
{
    uint8_t page;
    uint16_t n;

    cast_reset();
    flashes = 0;
    for (page = 0; page != 6; ++page) {
        win0(PAGE_L2 + page);
        for (n = page == 5 ? 2048 : 8192; n; --n)
            WIN0[n - 1] = 0;
    }
    panel_draw();
    win_end();
    scroll = 0;
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x54);     /* and shows it */
    return 0;
}

/* --- a pass and a frame -------------------------------------------------- */

static void flash_cell(uint8_t i, uint8_t on)
{
    static uint8_t ink[8];
    uint8_t y = flash_y[i], x = flash_x[i], r, c, b, *p;
    const uint8_t *bits;
    uint16_t at;

    if (!in_view(x))
        return;
    win_end();
    bits = ORIG(0x8000 + ((uint16_t)(x >> 5) << 11) + *ORIG(((uint16_t)(152 + y) << 8) + x));
    /* a speech bubble is over it */
    if (!(*ORIG(((uint16_t)(152 + y) << 8) + 128 + x) & 128))
        on = 0;
    for (r = 0; r != 8; ++r, bits += 256)
        ink[r] = on ? *bits : 0;
    at = cell_open(y, x);
    win0(PAGE_L2 + (y >> 2));
    cell_out(at);
    p = WIN0 + at;
    for (r = 0; r != 8; ++r, p += 248)
        for (b = ink[r], c = 8; c; --c, b <<= 1, ++p)
            if (b & 128)
                *p = C_FLASH;
}

static void flash_all(void)
{
    uint8_t i;

    for (i = 0; i != flashes; ++i)
        flash_cell(i, flash_on);
}

void *view_pass(void)
{
    cast_pass();
    return 0;
}

void *view_frame(uint8_t part)
{
    if (++flash_clock == 16) {
        flash_clock = 0;
        flash_on ^= 1;
        flash_all();
        win_end();
    }
    cast_frame(part);
    return 0;
}

/* arg[0]: 1 to the left end of the skool. arg[1]: pixels. */
void *view_scroll(void)
{
    uint8_t n = arg[1];

    if (arg[0]) {
        scroll -= n;
        column_x = scroll;
    } else {
        column_x = scroll + 256;
        scroll += n;
    }
    column_count = n;
    cast_frame(16);
    return 0;
}

void *view_shield(void)
{
    uint8_t y = arg[0] - 152, x = arg[1], i;

    for (i = 0; i != flashes; ++i)
        if (flash_y[i] == y && flash_x[i] == x) {
            --flashes;
            flash_y[i] = flash_y[flashes];
            flash_x[i] = flash_x[flashes];
            cell_show(y, x);
            win_end();
            return 0;
        }
    if (flashes != 16) {
        flash_y[flashes] = y;
        flash_x[flashes] = x;
        flash_cell(flashes++, flash_on);
        win_end();
    }
    return 0;
}

void *view_flash_off(void)
{
    flash_on = 0;
    flash_all();
    flashes = 0;
    win_end();
    return 0;
}

/* --- blackboards --------------------------------------------------------- */

void *view_chalk(void)
{
    uint8_t b = arg[0], at = arg[1], y = board_y[b] + (at >> 6), x, n, r, c, *p;
    const uint8_t *column = ORIG(55552 + arg[2]);

    at &= 63;
    x = board_x[b] + (at >> 3);
    for (n = *column; n; --n, ++at) {
        column += 256;
        c = *column;
        p = WIN1 + cell_open(y, board_x[b] + (at >> 3)) + (at & 7);
        for (r = 8; r; --r, p += 256, c <<= 1)
            if (c & 128)
                *p = C_CHALK;
    }
    cell_show(y, x);
    if (at > 1 && board_x[b] + (at - 1 >> 3) != x)
        cell_show(y, x + 1);
    win_end();
    return 0;
}

void *view_wipe(void)
{
    uint8_t b = arg[0], c = arg[1], i, y, x = board_x[b] + c;

    for (i = 0; i != 2; ++i) {
        y = board_y[b] + i;
        cell_keep(y, x, CLEAN + ((uint16_t)b << 10) + ((uint16_t)(8 * i + c) << 6), 1);
        cell_show(y, x);
    }
    win_end();
    return 0;
}

/* --- speech -------------------------------------------------------------- */

static uint8_t bubble_y, bubble_x;      /* its first cell */

/* Cell i of a bubble: two rows of 8, then the lip. */
static void bubble_cell(uint8_t i, uint8_t *y, uint8_t *x)
{
    *y = bubble_y + (i >> 3);
    *x = i == 16 ? g.lip_x : bubble_x + (i & 7);
}

void *view_bubble(void)
{
    static uint8_t tile[8];
    uint8_t i, r, y, x;
    const uint8_t *from;

    bubble_y = g.lip_y - 154;
    bubble_x = g.lip_x & 120;
    for (i = 0; i != 17; ++i) {
        bubble_cell(i, &y, &x);
        cell_keep(y, x, UNDER + ((uint16_t)i << 6), 0);
        from = bubble_tiles[i == 16 ? 0 : i + 1];
        for (r = 0; r != 8; ++r)
            tile[r] = from[r];
        if (i >= 8 && i != 16)
            tile[7] = (i & 7) == (g.lip_x & 7) ? 129 : 126;     /* open above the lip */
        cell_bits(y, x, tile);
        cell_show(y, x);
    }
    win_end();
    return 0;
}

/* The text goes to the left, and the letter comes in at the right. */
void *view_bubble_letter(void)
{
    const uint8_t *column = ORIG(55552 + arg[0]);
    uint8_t w = *column + 1, r, c, keep = 48 - w, *p, bit = 128, y, i;

    for (r = 4; r != 12; ++r, bit >>= 1) {
        y = bubble_y + (r >> 3);
        p = WIN1 + cell_open(y, bubble_x) + ((uint16_t)(r & 7) << 8) + 8;
        memcpy(p, p + w, keep);         /* upwards, so it can overlap */
        p += keep;
        for (c = 1; c != w; ++c)
            *p++ = column[(uint16_t)c << 8] & bit ? C_INK : C_PAPER;
        *p = C_PAPER;
    }
    for (i = 1; i != 7; ++i) {
        cell_show(bubble_y, bubble_x + i);
        cell_show(bubble_y + 1, bubble_x + i);
    }
    win_end();
    return 0;
}

void *view_bubble_off(void)
{
    uint8_t i, y, x;

    for (i = 0; i != 17; ++i) {
        bubble_cell(i, &y, &x);
        cell_keep(y, x, UNDER + ((uint16_t)i << 6), 1);
        cell_show(y, x);
    }
    win_end();
    return 0;
}

/* --- a teacher's bubble, 8 x 3 cells, on Layer 2 only -------------------- */

static uint8_t bubble[192];
static uint8_t lines_back;

static void lines_draw(void)
{
    bits_draw(bubble, 24, (uint8_t)(arg[4] << 3), arg[3] << 3, C_LINES, lines_back);
    win_end();
}

/* A line of text from row r on, between the two edges. */
static void lines_text(uint8_t r, const uint8_t *text)
{
    uint8_t *p = bubble + (uint8_t)(r << 3), i;

    text_bits(p, text);
    for (i = 0; i != 16; i += 2, p += 8) {
        p[0] |= tables.edges[i] + 1;
        p[7] |= tables.edges[i + 1];
    }
}

static void lines_template(uint16_t from)
{
    uint8_t i;

    for (i = 0; i != 192; ++i)
        bubble[i] = *ORIG(from + i);
}

void *view_lines(void)
{
    static const uint8_t name[4] = { 14, 28, 42, 0 };
    static uint8_t number[4];
    uint8_t who = arg[0] == ERIC ? 3 : arg[0] - WANDER, n = arg[1], x, i, r, c, *p;
    const uint8_t *column;

    lines_back = C_LINES_BACK + (who == 3 ? 0 : who == 0 ? 1 : 2);
    lines_template(60184);
    lines_text(12, ORIG(55680 + name[who]));
    /* the number: tens, so it has a 0 of the template after it */
    p = bubble + 33;
    for (r = 7; r; --r, p += 8)
        p[0] = p[1] = 0;
    number[0] = '0' + n / 10;
    number[1] = '0' + n % 10;
    x = 24;
    for (i = 2; i; --i) {
        column = ORIG(55552 + number[i - 1]);
        if (i == 1 && number[0] == '0')
            break;
        for (n = *column; n; --n) {
            --x;
            c = column[(uint16_t)n << 8];
            p = bubble + 32 + (x >> 3);
            for (r = 7; r; --r, p += 8, c <<= 1)
                if (c & 128)
                    *p |= 128 >> (x & 7);
        }
        --x;
    }
    lines_draw();
    return 0;
}

void *view_reprimand(void)
{
    const uint8_t *text = ORIG(56192 + ((uint16_t)(arg[2] >> 2) << 8) + ((arg[2] & 3) << 5));

    lines_template(60440);
    lines_text(3, text);
    lines_text(11, text + 16);
    lines_draw();
    return 0;
}

void *view_letter(void)
{
    static uint8_t text[2];

    text[0] = arg[0];
    lines_back = (uint8_t)(C_LINES_BACK + 3);
    lines_template(60440);
    lines_text(3, text + 1);
    lines_text(11, text);
    lines_draw();
    return 0;
}

void *view_lines_off(void)
{
    uint8_t y, x;

    for (y = 0; y != 3; ++y)
        for (x = 0; x != 8; ++x)
            cell_show(arg[3] + y, arg[4] + x);
    win_end();
    return 0;
}
