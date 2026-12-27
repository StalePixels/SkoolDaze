/* Places: the cells that the original draws again, floors, chairs, and the way
 * to somebody. These call nothing in the bank, so they are in main memory. */
#include "rules/rules.h"

/* --- the cells that the original draws again ------------------------------*/

const uint8_t bits[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };

/* The cells of a person where his picture has something. */
void mark(const person_t *p)
{
    const uint8_t *tiles = ORIG(173 << 8) + p->state;
    uint8_t *row, *d;
    uint8_t column, sx, n, bit;

    if (p->x > (uint8_t)(g.left + 31) || (uint8_t)(p->x + 2) < g.left)
        return;
    row = dirty + (uint8_t)((p->y - 152) << 2);
    sx = p->x - g.left;
    for (column = 0; column != 3; ++column, ++sx) {
        if (sx >= 32) {
            tiles += 1024;
            continue;
        }
        bit = bits[sx & 7];
        d = row + (sx >> 3);
        for (n = 4; n; --n, d += 4, tiles += 256)
            if (*tiles)
                *d |= bit;
    }
}

/* The pictures of people in the cells of `dirty`: each takes the original some
 * time more. */
uint8_t drawn_people(void)
{
    const person_t *p = people;
    const uint8_t *tiles, *d;
    uint8_t who, column, sx, n, bit, count = 0;

    for (who = PEOPLE; who; --who, ++p) {
        if (p->x > (uint8_t)(g.left + 31) || (uint8_t)(p->x + 2) < g.left)
            continue;
        tiles = ORIG(173 << 8) + p->state;
        sx = p->x - g.left;
        for (column = 3; column; --column, ++sx, tiles += 1024) {
            if (sx >= 32)
                continue;
            bit = bits[sx & 7];
            d = dirty + (uint8_t)((p->y - 152) << 2) + (sx >> 3);
            for (n = 0; n != 4; ++n, d += 4)
                if (*d & bit && tiles[(uint16_t)n << 8])
                    ++count;
        }
    }
    return count;
}

/* A cell and the one right of it. */
void mark_cells(uint8_t y, uint8_t x)
{
    uint8_t *d = dirty + (uint8_t)((y - 152) << 2);
    uint8_t sx = x - g.left;

    if (sx < 32)
        d[sx >> 3] |= bits[sx & 7];
    if (++sx < 32)
        d[sx >> 3] |= bits[sx & 7];
}

/* Eight cells from a multiple of 8. */
void mark_row(uint8_t y, uint8_t x)
{
    uint8_t sx = x - g.left;

    if (sx < 32)
        dirty[(uint8_t)((y - 152) << 2) + (sx >> 3)] = 0xFF;
}

void pose(person_t *p, uint8_t state, uint8_t y, uint8_t x)
{
    mark(p);
    p->state = state;
    p->y = y;
    p->x = x;
    mark(p);
}

void pose_state(person_t *p, uint8_t state)
{
    pose(p, state, p->y, p->x);
}

/* --- floors ---------------------------------------------------------------*/

uint8_t on_floor(uint8_t y)
{
    return y == FLOOR_TOP || y == FLOOR_MIDDLE || y == FLOOR_BOTTOM;
}

uint8_t near_floor(uint8_t y)
{
    return y < 158 ? FLOOR_TOP : y < 165 ? FLOOR_MIDDLE : FLOOR_BOTTOM;
}

/* The floor that ERIC jumped from. */
uint8_t jump_floor(uint8_t y)
{
    return y < 156 ? FLOOR_TOP : y < 163 ? FLOOR_MIDDLE : FLOOR_BOTTOM;
}

/* --- chairs ---------------------------------------------------------------*/

/* Is a chair here, or which way is one? */
uint8_t chair(uint8_t right, uint8_t y, uint8_t x)
{
    uint8_t first, last;

    if (right) {
        /* Fault: 55 on the top floor, one chair early, so nobody finds the
         * last chair of the Reading Room this way. */
        last = y == FLOOR_TOP ? (x < 58 ? 55 : 72) : x < 39 ? 37 : 68;
        return x < last ? CHAIR_ON : CHAIR_TURN;
    }
    if (y == FLOOR_TOP) {
        first = x < 58 ? 48 : 64;
        last = x < 58 ? 56 : 72;
    } else if (x < 39) {
        first = 29;
        last = 37;
    } else {
        first = 43;
        last = x < 60 ? 53 : 68;
    }
    if (x < first)
        return CHAIR_TURN;
    if (x > last || (uint8_t)(last - x) & 1)
        return CHAIR_ON;
    return CHAIR_HERE;
}

/* --- the way to somebody --------------------------------------------------*/

static uint8_t way_down_left(const person_t *p)
{
    if (p->x != 12)
        return p->x < 12 ? WAY_RIGHT : WAY_LEFT;
    return p->state & FACES_RIGHT ? WAY_DOWN : WAY_RIGHT;
}

static uint8_t way_down_right(const person_t *p)
{
    if (p->x != 77)
        return p->x < 77 ? WAY_RIGHT : WAY_LEFT;
    return p->state & FACES_RIGHT ? WAY_LEFT : WAY_DOWN;
}

/* Which way he goes to a place. */
uint8_t chase(const person_t *p, uint8_t to_y, uint8_t to_x)
{
    uint8_t wall, right, side;

    if (!on_floor(p->y))
        return ((uint8_t)(p->x + 80) ^ p->state) & 128 ? WAY_DOWN : WAY_UP;
    wall = p->y == FLOOR_MIDDLE ? 38 : 57;
    side = wall < p->x;
    if (p->y == to_y) {
        if (p->x == to_x)
            return WAY_HERE;
        if (p->y == FLOOR_BOTTOM || side == (wall < to_x))
            return p->x < to_x ? WAY_RIGHT : WAY_LEFT;
        return side ? way_down_right(p) : way_down_left(p);
    }
    if (p->y < to_y)
        return side ? way_down_right(p) : way_down_left(p);
    right = (to_y < FLOOR_MIDDLE ? 57 : 38) < to_x;
    if (p->y != FLOOR_BOTTOM && side != right)
        return side ? way_down_right(p) : way_down_left(p);
    wall = right ? 70 : 19;
    if (p->x != wall)
        return p->x < wall ? WAY_RIGHT : WAY_LEFT;
    if (right)
        return p->state & FACES_RIGHT ? WAY_UP : WAY_RIGHT;
    return p->state & FACES_RIGHT ? WAY_LEFT : WAY_UP;
}
