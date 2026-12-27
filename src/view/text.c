/* Letters, and the panel. The font is the original's: a width, then a byte for
 * each pixel column, 256 bytes apart, with the top row in bit 7. */
#include <stdint.h>
#include "view/view.h"

/* A line of text in 8 rows of 8 bytes, centred as the original does it. */
void text_bits(uint8_t *bits, const uint8_t *text)
{
    const uint8_t *s;
    uint8_t used = 0, i, n, c, bit, *p;
    int8_t x;

    for (i = 0; i != 64; ++i)
        bits[i] = 0;
    for (s = text; *s; ++s)
        used += *ORIG(55552 + *s) + 1;
    x = 64 - used;
    if (used <= 62)
        x -= (uint8_t)(62 - used >> 1) + 1;
    for (; *text; ++text, ++x) {
        s = ORIG(55552 + *text);
        for (n = *s; n; --n, ++x) {
            s += 256;
            if (x < 0)
                continue;
            bit = 128 >> ((uint8_t)x & 7);
            p = bits + ((uint8_t)x >> 3);
            for (c = *s; c; c <<= 1, p += 8)
                if (c & 128)
                    *p |= bit;
        }
    }
}

/* 64 pixels a row, on Layer 2. */
void bits_draw(const uint8_t *bits, uint8_t rows, uint8_t x, uint8_t y, uint8_t ink, uint8_t paper)
{
    uint8_t *p, i, b, c;

    for (; rows; --rows, ++y) {
        win0(PAGE_L2 + (y >> 5));
        p = WIN0 + ((uint16_t)(y & 31) << 8) + x;
        for (i = 8; i; --i)
            for (b = *bits++, c = 8; c; --c, b <<= 1)
                *p++ = b & 128 ? ink : paper;
    }
}

/* --- the panel, rows 168 to 191 ------------------------------------------ */

#define PANEL_AT 0x0800         /* in the last page of Layer 2 */

void panel_draw(void)
{
    uint16_t n;

    win0(PAGE_L2 + 5);
    win1(PAGE_PANEL);
    for (n = 0; n != SIZE_PANEL; ++n)
        WIN0[PANEL_AT + n] = WIN1[n];
}

void *view_number(void)
{
    static uint8_t digits[5];
    uint8_t i, x, n, r, c, row = 1 + 8 * arg[0], *p;
    uint16_t v = arg[0] == NUMBER_SCORE ? g.score : arg[0] == NUMBER_LINES ? g.lines : g.hiscore;
    const uint8_t *column;

    win0(PAGE_L2 + 5);
    for (r = 0; r != 7; ++r) {
        p = WIN0 + PANEL_AT + ((uint16_t)(row + r) << 8) + 224;
        for (x = 24; x; --x)
            *p++ = C_PANEL;
    }
    i = 0;
    do {
        digits[i++] = '0' + v % 10;
        v /= 10;
    } while (v);
    x = 248;
    for (n = 0; n != i; ++n) {
        column = ORIG(55552 + digits[n]);
        for (r = *column; r && x > 224; --r) {
            --x;
            p = WIN0 + PANEL_AT + ((uint16_t)row << 8) + x;
            for (c = column[(uint16_t)r << 8] & 254; c; c <<= 1, p += 256)
                if (c & 128)
                    *p = C_PANEL_TEXT;
        }
        --x;
    }
    win_end();
    return 0;
}

static void lesson_box(const uint8_t *line1, const uint8_t *line2)
{
    static uint8_t bits[64];

    text_bits(bits, line1);
    bits_draw(bits, 8, 96, (uint8_t)(AREA_ROWS + 3), C_PANEL_TEXT, C_PANEL);
    text_bits(bits, line2);
    bits_draw(bits, 8, 96, (uint8_t)(AREA_ROWS + 13), C_PANEL_TEXT, C_PANEL);
    win_end();
}

void *view_lesson(void)
{
    uint8_t room = g.lesson & 7;

    if (!g.mode)
        lesson_box(ORIG(60384), ORIG(60400));
    else
        lesson_box(ORIG(room < 5 ? 55736 + 14 * (g.lesson >> 4) : room == 5 ? 55936 : 55945), ORIG(55936 + 16 * room));
    return 0;
}

void *view_text(void)
{
    const uint8_t *text = ORIG(arg[0] | (uint16_t)arg[1] << 8);

    lesson_box(text, text + 16);
    return 0;
}
