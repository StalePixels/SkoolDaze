/* Everybody as hardware sprites.
 *
 * A picture is 24 x 32 pixels, so it takes four 4-bit patterns of 16 x 16. Each
 * person has four sprites and four patterns of his own, by his number, so the
 * last one is in front, as in the original. Right is the mirror of left.
 *
 * A person moves half a cell at a time. The picture in a stride is half a cell
 * further on already. So after each half, the sprite starts 4 pixels back, and
 * goes on to its place until his next turn. */
#include <stdint.h>
#include "view/view.h"

#define PICTURES 72
#define NO_PICTURE 0xFF

/* The pictures in the order of tools/scene.py: a first state, and a bit for
 * each of the next that is there. */
static const uint8_t row_first[10] = { 0, 8, 16, 32, 40, 48, 56, 64, 72, 80 };
static const uint8_t row_bits[10] = { 0xEF, 0x3F, 0xEF, 0xEF, 0x0C, 0xEF, 0x33, 0xEF, 0xAF, 0xAF };

static uint8_t picture_of[128];

typedef struct {
    uint8_t state, y, x;        /* at the last pass */
    uint8_t loaded;             /* the picture in his patterns */
    int8_t back_x, back_y;      /* which way he starts back: -1, 0, 1 */
    int8_t end_y;               /* pixels from his place at the end */
    uint8_t length;               /* pixels that he goes */
    uint8_t rate;               /* pixels in 16 passes */
    uint8_t age;                /* passes since */
} move_t;

static move_t moves[PEOPLE];

static const uint8_t slices[PEOPLE] = {
    8, 9, 10, 11, 12, 8, 9, 10, 11, 12, 8,
    5, 6, 7, 4, 3, 2, 1, 13, 13, 0
};

/* --- the start ----------------------------------------------------------- */

/* One tile of 8 x 8 of a picture: its half bytes XOR 15 where the original
 * has ink, and 3 where it shows the ground. */
static void tile_make(uint8_t *to, uint16_t tile)
{
    uint8_t r, i, ink, none, m;
    const uint8_t *t = ORIG(tile);

    for (r = 8; r; --r, to += 4) {
        if (tile) {
            ink = ~t[256];
            none = ~*t & t[256];
            t += 512;
        } else {
            ink = 0;
            none = 255;
        }
        for (i = 4; i; --i, ++to) {
            m = *to;
            if (ink & 128) m ^= 0xF0;
            if (ink & 64) m ^= 0x0F;
            if (none & 128) m = m & 0x0F | 0x30;
            if (none & 64) m = m & 0xF0 | 0x03;
            *to = m;
            ink <<= 2;
            none <<= 2;
        }
    }
}

static void picture_make(uint8_t n, uint8_t state)
{
    uint8_t *to = (uint8_t *)0x6000 + ((uint16_t)(n & 15) << 9), row, column, ref;
    uint16_t set = state >= 72 && state < 104 ? 201 << 8 : 185 << 8;

    picture_of[state] = n;
    ZXN_NEXTREGA(REG_MMU3, PAGE_CAST + (n >> 4));
    for (row = 0; row != 4; ++row)
        for (column = 0; column != 4; ++column) {
            ref = column == 3 ? 0 : *ORIG(((uint16_t)(173 + 4 * column + row) << 8) + state);
            tile_make(to + ((uint16_t)(row >> 1) << 8) + (column >> 1 ? 128 : 0) + (row & 1 ? 64 : 0) + (column & 1 ? 4 : 0),
                      ref ? set + ref : 0);
        }
}

void cast_load(void)
{
    uint8_t i, b, s, n = 0;

    for (i = 0; i != 128; ++i)
        picture_of[i] = NO_PICTURE;
    for (i = 0; i != 12; ++i) {
        s = i < 10 ? row_first[i] : 8 * i + 8;
        for (b = i < 10 ? row_bits[i] : 0xAF; b; b >>= 1, ++s)
            if (b & 1)
                picture_make(n++, s);
    }
    picture_make(n, 127);
    for (i = 0; i != PEOPLE; ++i)
        moves[i].x = 150;       /* nowhere */
    ZXN_NEXTREGA(REG_MMU3, PAGE_ORIG + 4);
}

/* --- sprites ------------------------------------------------------------- */

static void sprite_hide(uint8_t *s)
{
    s[3] = s[8] = s[13] = s[18] = 0x40;
}

/* x and y in pixels of the view. */
static void sprite_put(uint8_t n, int16_t x, int16_t y, uint8_t slice, uint8_t right)
{
    uint8_t *s = sprites + 20 * (uint16_t)n, i, a;
    uint16_t sx = x + 32;
    uint8_t sy = (uint8_t)(y + 32);

    for (i = 0; i != 4; ++i, s += 5) {
        /* mirrored, the wide half is at the right */
        a = i & 1 ? (right ? 0xF8 : 16) : right ? 8 : 0;
        x = sx + (int8_t)a;
        s[0] = (uint8_t)x;
        s[1] = sy + (i & 2 ? 16 : 0);
        s[2] = slice << 4 | (right ? 8 : 0) | (uint8_t)((uint16_t)x >> 8) & 1;
        s[3] = 0xC0 | (uint8_t)(2 * n + (i >> 1));
        s[4] = 0x80 | (i & 1 ? 0x40 : 0);
    }
}

void cast_hide(void)
{
    uint8_t n;

    for (n = 0; n != PEOPLE; ++n)
        sprite_hide(sprites + 20 * (uint16_t)n);
    uploads = 0;
    column_count = 0;
    ready = 1;
}

void cast_reset(void)
{
    uint8_t n;

    for (n = 0; n != PEOPLE; ++n) {
        moves[n].loaded = NO_PICTURE;
        moves[n].state = people[n].state;
        moves[n].y = people[n].y;
        moves[n].x = people[n].x;
        moves[n].length = 0;
        moves[n].end_y = 0;
    }
    cast_hide();
}

/* Loads a picture into the patterns of n. Returns 0 when there is no time for
 * it in this frame. */
static uint8_t picture_load(uint8_t n, uint8_t picture)
{
    if (moves[n].loaded == picture)
        return 1;
    if (uploads == UPLOADS)
        return 0;
    upload_slot[uploads] = n;
    upload_picture[uploads++] = picture;
    moves[n].loaded = picture;
    return 1;
}

/* One picture alone, for the stage. */
void cast_one(uint8_t state, uint8_t slice, int16_t x, uint8_t y)
{
    cast_hide();
    ready = 0;
    picture_load(0, picture_of[state & 127]);
    if (x < 256)
        sprite_put(0, x, y, slice, state & FACES_RIGHT);
}

/* --- moves --------------------------------------------------------------- */

/* Does the second half of this stride go down a stair? */
static uint8_t goes_down(uint8_t n)
{
    const person_t *p = people + n;

    if (n == ERIC)
        return (uint8_t)(p->command >> 8) > p->y;
    return p->task == 25488 || (p->task == 31739 && p->arg2);
}

/* After a pass: from where, and how fast. */
void cast_pass(void)
{
    move_t *m = moves;
    const person_t *p = people;
    uint8_t n, slow, climbs;
    int8_t dy, way;

    for (n = 0; n != PEOPLE; ++n, ++m, ++p) {
        if (m->age != 255)
            ++m->age;
        if (m->state == p->state && m->x == p->x && m->y == p->y)
            continue;
        dy = p->y - m->y;
        way = p->state & FACES_RIGHT ? 1 : -1;
        slow = n == ERIC ? g.key & 32 : p->flags & FLAG_SLOW;
        climbs = m->end_y && m->back_y > 0;     /* the first half went up */
        m->length = 0;
        m->back_x = -way;
        m->back_y = 0;
        m->end_y = 0;
        if (n == PELLET_WANDER || n == PELLET_ERIC) {
            if (m->x != 150 && p->x != 150) {
                m->length = 8;
                m->rate = 19;
                m->back_x = m->x == p->x ? 0 : -way;
                m->back_y = -dy;
            }
        } else if (!((m->state ^ p->state) & 0xFC) && (m->state ^ p->state) & 1) {
            /* a half step */
            m->length = 4;
            m->rate = n == ERIC ? (slow ? 7 : 16) : slow ? 5 : 10;
            if (p->state & 1) {
                if (dy < 0) {
                    m->end_y = 4;
                    m->back_y = 1;
                } else if (goes_down(n)) {
                    m->end_y = 4;
                    m->back_y = -1;
                }
            } else if (dy > 0)
                m->back_y = -1;
            else if (climbs)
                m->back_y = 1;
        } else if (dy == 1 || dy == -1) {
            /* a jump */
            m->length = 8;
            m->rate = 40;
            m->back_x = 0;
            m->back_y = -dy;
        }
        m->age = 0;
        m->state = p->state;
        m->x = p->x;
        m->y = p->y;
    }
}

void cast_frame(uint8_t part)
{
    const move_t *m = moves;
    uint8_t n, left, picture;
    uint16_t gone;
    int16_t x, y;

    uploads = 0;
    for (n = 0; n != PEOPLE; ++n, ++m) {
        /* two cells more on each side: their pictures load before they show */
        if (m->x >= 96 || (uint8_t)(m->x - g.left + 5) >= 40) {
            sprite_hide(sprites + 20 * (uint16_t)n);
            continue;
        }
        x = (int16_t)((uint16_t)m->x << 3) - scroll;
        y = (uint8_t)(m->y - 152) << 3;
        y += m->end_y;
        if (m->length && m->age < 32) {
            gone = ((uint16_t)m->age << 4) + part;
            gone = gone * m->rate >> 8;
            if (gone < m->length) {
                left = m->length - (uint8_t)gone;
                if (m->back_x) x += m->back_x < 0 ? -(int16_t)left : left;
                if (m->back_y) y += m->back_y < 0 ? -(int16_t)left : left;
            }
        }
        picture = picture_of[m->state & 127];
        if (picture == NO_PICTURE || !picture_load(n, picture) || x <= -32 || x >= 256) {
            sprite_hide(sprites + 20 * (uint16_t)n);
            continue;
        }
        sprite_put(n, x, y, slices[n], m->state & FACES_RIGHT);
    }
}
