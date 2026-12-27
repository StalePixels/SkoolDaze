/* The names of the cast, and the control keys. */
#include <stdint.h>
#include <intrinsic.h>
#include "view/view.h"

#include "irq/irq.h"

#define LINE_TOP     16         /* where the original has its texts */
#define LINE_TITLE   56
#define LINE_NAME    136
#define LINE_MESSAGE 168

static void stage_rows(uint8_t from, uint8_t rows)
{
    uint8_t x;
    uint16_t at;

    for (; rows; --rows, ++from) {
        win0(PAGE_L2 + (from >> 5));
        win1(PAGE_STAGE + (from >> 5));
        at = (uint16_t)(from & 31) << 8;
        x = 0;
        do
            WIN0[at + x] = WIN1[at + x];
        while (++x);
    }
}

/* A line of text in the middle of the stage, with a shadow. */
static void line(uint8_t y, const uint8_t *s)
{
    const uint8_t *c;
    static uint8_t copy[48];
    uint8_t n, i, r, b, x, used = 0;

    for (i = 0; i != 47 && *s; ++i)
        copy[i] = *s++;
    copy[i] = 0;
    stage_rows(y, 9);
    for (i = 0; copy[i]; ++i)
        used += *ORIG(55552 + copy[i]) + 1;
    x = 255 - used - ((254 - used) >> 1);
    for (i = 0; copy[i]; ++i, ++x) {
        c = ORIG(55552 + copy[i]);
        for (n = *c; n; --n, ++x) {
            c += 256;
            for (b = *c, r = 0; b; b <<= 1, ++r)
                if (b & 128) {
                    win0(PAGE_L2 + (y + r + 1 >> 5));
                    if (WIN0[((uint16_t)(y + r + 1 & 31) << 8) + x + 1] < C_TEXT)
                        WIN0[((uint16_t)(y + r + 1 & 31) << 8) + x + 1] = 0;
                    win0(PAGE_L2 + (y + r >> 5));
                    WIN0[((uint16_t)(y + r & 31) << 8) + x] = C_TEXT + r;
                }
        }
    }
    win_end();
}

/* The colours of the stage wait in the second palette of the sprites. */
static void stage_colours(void)
{
    uint8_t i, a, b;

    for (i = 0; i != 224; ++i) {
        ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x64);
        ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
        a = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        b = ZXN_READ_REG(REG_PALETTE_VALUE_16);
        ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x14);
        ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, a);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x14);
    program_colours();
}

static uint8_t key_wait(void)
{
    uint8_t c;

    do {
        intrinsic_halt();
        c = key_get();
    } while (!c);
    return c;
}

/* 38 halves of a step to the right, from column x. */
static uint8_t walk(uint8_t state, uint8_t slice, uint8_t x)
{
    uint8_t i, f, half, gone;
    int16_t at;

    for (i = 0; i != 38; ++i) {
        half = (state & 1) ^ 1;
        state = state & 252 | state + 1 & 3;
        if (!half)
            ++x;
        /* the original takes 5.6 frames for each half */
        for (f = 0; f != 6; ++f) {
            gone = f < 5 ? f : 4;
            at = ((int16_t)x - 8) * 8 - 4 + gone;
            if (at >= -32)
                cast_one(state, slice, at, 96);
            ready = 1;
            intrinsic_halt();
        }
        sound(SOUND_WALK);
    }
    return state;
}

static void name_enter(uint16_t name)
{
    uint8_t *to = ORIG(name), n, c;

    line(LINE_MESSAGE, ORIG(44904));
    *to = ' ';
    for (n = 1; n != 14; ++n)
        to[n] = 0;
    n = 0;
    for (;;) {
        line(LINE_NAME, ORIG(name));
        c = key_wait();
        if (c == 13)
            return;
        to[n] = c;
        if (n != 12)
            ++n;
    }
}

static uint8_t change_wanted(void)
{
    line(LINE_MESSAGE, ORIG(44648));
    return (key_wait() | 32) == 'c';
}

void *front_names(void)
{
    static const uint8_t states[8] = { 128, 176, 160, 144, 208, 216, 224, 200 };
    static const uint8_t slice[8] = { 0, 3, 2, 1, 5, 6, 7, 4 };
    uint8_t i, c, s;
    uint16_t name;

    sound_stop();
    cast_reset();
    ready = 0;
    scroll = 0;
    ready = 1;
    intrinsic_halt();
    stage_colours();
    stage_rows(0, 192);
    win_end();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);     /* the stage's palette */
    line(LINE_TOP, ORIG(64108));
    do
        c = key_wait() | 32;
    while (c != 'y' && c != 'n');
    if (c == 'n')
        return 0;
    line(LINE_TOP, tables.controls);
    do
        c = key_wait();
    while (c != 'n' && c != 'c' && c != 'k' && c != 'i');
    kempston = c == 'k';
    for (i = 0; i != 10; ++i)
        tables.keys[48 + i] = tables.keys[(c == 'i' ? 150 : 140) + i];
    line(LINE_TOP, ORIG(44392));
    for (i = 0; i != 8; ++i) {
        name = 55680 + 14 * (uint16_t)i;
        line(LINE_TITLE, ORIG(((uint16_t)(176 + i) << 8) + 104));
        line(LINE_NAME, ORIG(name));
        line(LINE_MESSAGE, ORIG(46199));
        s = walk(states[i], slice[i], 3);
        while (change_wanted())
            name_enter(name);
        walk(s, slice[i], 22);
    }
    cast_hide();
    return 0;
}
