/* ERIC: what the keys do, and what he does over several passes.
 *
 * In his person_t, `command` and `to_y` hold the picture and the place after
 * the stride that he is in, and `to_x` his picture before a shot, a punch or
 * a jump. */
#include "rules/rules.h"
#include "rules/routines.h"

#define he            (people[ERIC])
#define NEXT_STATE    (*(uint8_t *)&he.command)
#define NEXT_Y        (*((uint8_t *)&he.command + 1))
#define NEXT_X        he.to_y
#define BEFORE        he.to_x

/* --- walks ----------------------------------------------------------------*/

/* Into a stride. He is at the next place when it ends. */
static void stride(uint8_t state, uint8_t y, uint8_t x, uint8_t next_state, uint8_t next_y, uint8_t next_x)
{
    NEXT_STATE = next_state;
    NEXT_Y = next_y;
    NEXT_X = next_x;
    pose(&he, state, y, x);
    g.timer = g.stride = g.key & 32 ? 9 : 4;    /* a capital is fast */
    sound(SOUND_WALK);
}

static void turn(void)
{
    pose_state(&he, he.state ^ FACES_RIGHT);
    sound(SOUND_WALK);
    g.timer = 5;
}

/* The end of the stride. The view goes with him. */
void eric_stride(void)
{
    g.timer = g.stride;
    g.stride = 0;
    pose(&he, NEXT_STATE, NEXT_Y, NEXT_X);
}

static void walk(uint8_t faces)
{
    uint8_t x = he.x, next, odd = x & 1;

    if (faces) {
        if (x == 93 || (he.y == FLOOR_MIDDLE && (x == 78 || x == 37)) || (he.y == FLOOR_TOP && x == 56))
            return;
        next = x + 1;
    } else {
        if (!x || (he.y == FLOOR_TOP && x == 58) || (he.y == FLOOR_MIDDLE && x == 39))
            return;
        next = x - 1;
    }
    stride(faces + (odd ? 3 : 1), he.y, x, faces + (odd ? 0 : 2), he.y, next);
}

/* One stair. Up is to the outside on both sides of the skool. */
static void stair(uint8_t up)
{
    uint8_t right = (he.x >= 48) == up, faces = right ? FACES_RIGHT : 0;
    uint8_t odd = he.x & 1, y = he.y, next = right ? he.x + 1 : he.x - 1;

    if ((he.state & FACES_RIGHT) != faces) {
        turn();
        return;
    }
    if (up) {
        --y;
        /* Fault: always the fourth picture. */
        stride(faces + 3, y, he.x, faces + (odd ? 0 : 2), y, next);
    } else
        stride(faces + (odd ? 3 : 1), y, he.x, faces + (odd ? 0 : 2), y + 1, next);
}

static void key_down(void)
{
    uint8_t faces = he.state & FACES_RIGHT;

    if (he.y == FLOOR_BOTTOM || (on_floor(he.y) && !(he.x == 12 && faces) && !(he.x == 77 && !faces)))
        walk(faces);
    else
        stair(0);
}

static void key_up(void)
{
    uint8_t faces = he.state & FACES_RIGHT;

    if (he.y == FLOOR_TOP || (on_floor(he.y) && !(he.x == 19 && !faces) && !(he.x == 70 && faces)))
        walk(faces);
    else
        stair(1);
}

static void key_side(uint8_t faces)
{
    if (!on_floor(he.y)) {
        if ((he.x >= 48) == (faces != 0))
            key_up();
        else
            key_down();
        return;
    }
    if ((he.state & FACES_RIGHT) != faces)
        turn();
    else
        walk(faces);
}

/* --- sitting, and falls ---------------------------------------------------*/

static void key_sit(void)
{
    g.status ^= STATUS_SITS;
    if (!(g.status & STATUS_SITS)) {
        pose_state(&he, he.state & FACES_RIGHT);
        return;
    }
    mark(&he);
    if (!on_floor(he.y))
        pose_state(&he, he.x < 48 ? 133 : 5);
    else if (he.y != FLOOR_BOTTOM && !(he.state & FACES_RIGHT) && !chair(0, he.y, he.x))
        sit(&he);
    else
        pose_state(&he, (he.state & FACES_RIGHT) + 6);
}

static void fall(void)
{
    if (g.down_delay) {
        if (!--g.down_delay)
            g.status = STATUS_SITS;
        else if (g.down_delay == 38)
            sound(SOUND_DOWN);
        return;
    }
    g.down_delay = 40;
    g.stride = 0;
    g.status = STATUS_SITS | STATUS_DOWN;
    pose(&he, he.state == 5 ? 6 : (he.state & FACES_RIGHT) + 7, jump_floor(he.y), he.x);
}

/* --- shots, punches and jumps ---------------------------------------------*/

static void action_start(uint8_t status, uint8_t clock, uint8_t state)
{
    if (g.status & STATUS_SITS)
        return;
    g.status = status;
    g.action = clock;
    BEFORE = he.state;
    pose_state(&he, (he.state & FACES_RIGHT) + state);
}

static void action_end(void)
{
    g.status = 0;
    pose_state(&he, BEFORE);
}

/* A teacher who sees it gives him lines. */
static void caught(uint8_t text)
{
    uint8_t t = seen(&he);

    if (t != NOBODY)
        give_lines(ERIC, text, people[t].y, people[t].x);
}

static void fire(void)
{
    switch (--g.action) {
    case 0:
        action_end();
        break;
    case 18:
        pose_state(&he, he.state + 1);
        break;
    case 12:
        launch(people + PELLET_ERIC, he.state | 127, he.y, he.x);
        sound(SOUND_SHOT);
        caught(13);
        break;
    case 6:
        pose_state(&he, he.state - 1);
        break;
    }
}

static void hit(void)
{
    switch (--g.action) {
    case 0:
        action_end();
        break;
    case 12:
        pose_state(&he, he.state + 1);
        break;
    case 11:
        if (punch(&he) == ANGELFACE)
            score_add(3);
        sound(SOUND_HIT);
        caught(14);
        break;
    }
}

/* His hand is at the safe or at a shield. */
static void touch(uint8_t y, uint8_t x)
{
    uint8_t b, i;

    if (g.mode != MODE_SAFE) {
        shield_hit(y, x);
        return;
    }
    if (y != 161 || x != 10)
        return;
    for (b = 0; b != 3; ++b) {
        if (g.boards[b].writer != ORIG_NUMBER(ERIC))
            continue;
        for (i = 0; i != 4 && (g.boards[b].text[i] & 95) == g.code[i]; ++i)
            ;
        if (i != 4)
            continue;
        mode_next();
        *ORIG((161 << 8) + 138) |= 128;
        show_shield(161, 10);
        return;
    }
}

/* A boy on his back, under ERIC's feet. */
static uint8_t on_a_boy(void)
{
    uint8_t n;
    const person_t *o;

    for (n = 0; n != PELLET_WANDER; ++n) {
        if (n == WACKER)
            n = WANDER;
        o = people + n;
        if (o->y == he.y + 1 && (o->state & 15) == 7 && o->x + 1 >= he.x && o->x < he.x + 2)
            return 1;
    }
    return 0;
}

static void jump_from_boy(uint8_t standing)
{
    uint8_t key, faces;

    if (standing && !on_a_boy())
        return;
    key = standing ? key_get() : 0;
    g.action = 7;
    if (!key)
        return;
    key |= 32;
    if (key == 'j') {
        g.action = 144;
        return;
    }
    faces = key == 'o' ? 0 : FACES_RIGHT;
    if ((key != 'o' && key != 'p') || (BEFORE & FACES_RIGHT) == faces)
        return;
    BEFORE ^= FACES_RIGHT;
    pose_state(&he, he.state ^ FACES_RIGHT);
}

static void jump(void)
{
    uint8_t clock = --g.action, y;

    /* 128 and more: a jump from the back of a boy */
    if (clock > 128 && clock != 134)
        clock -= 128;
    switch (clock) {
    case 0:
        action_end();
        break;
    case 14:
        sound(SOUND_JUMP);
        break;
    case 13:
        y = he.y - 1;
        pose(&he, he.state + 1, y, he.x);
        touch(y, he.state & FACES_RIGHT ? he.x + 2 : he.x);
        break;
    case 12:
        caught(15);
        break;
    case 9:
        pose_state(&he, he.state - 1);
        break;
    case 6:
        jump_from_boy(1);
        break;
    case 3:
        pose(&he, he.state, he.y + 1, he.x);
        break;
    case 128:
        jump_from_boy(0);
        break;
    }
}

/* --- blackboards ----------------------------------------------------------*/

static void arm_up(void)
{
    g.key = 'W';
    stride((he.state & FACES_RIGHT) + 13, he.y, he.x, he.state, he.y, he.x);
}

static void key_write(void)
{
    static const uint8_t first[3] = { 44, 28, 43 };
    uint8_t b, i, clean;
    board_t *board;

    if (g.status & STATUS_SITS || !on_floor(he.y) || he.y == FLOOR_BOTTOM)
        return;
    b = he.y == FLOOR_TOP ? 0 : he.x < 40 ? 1 : 2;
    if (he.x < first[b] || he.x >= first[b] + 4)
        return;
    g.status |= STATUS_WRITES;
    board = g.boards + board_of(&he);
    clean = board->writer ^ 128;
    board->writer = ORIG_NUMBER(ERIC);
    for (i = 0; i != 4; ++i)
        board->text[i] = clean;
    board->eric_position = 1;
    arm_up();
}

void eric_write(uint8_t key)
{
    uint8_t b, i;
    board_t *board;

    if (key == 13) {
        g.status &= ~STATUS_WRITES;
        return;
    }
    b = board_of(&he);
    board = g.boards + b;
    if (board->text[3] & 128) {
        for (i = 0; !(board->text[i] & 128); ++i)
            ;
        board->text[i] = key;
    }
    chalk(b, &board->eric_position, key);
    arm_up();
}

/* --- keys -----------------------------------------------------------------*/

/* The original's table gives an entry for each key: a letter that stands for
 * it, and the routine. */
void eric_key(uint8_t key)
{
    uint8_t at = tables.keys[key];
    uint16_t routine;

    g.key = tables.keys[at];
    routine = tables.keys[at + 1] | (uint16_t)tables.keys[at + 2] << 8;
    if (g.status & STATUS_SITS && routine != 27823)
        return;
    switch (routine) {
    case 26194: key_side(0); break;
    case 26282: key_side(FACES_RIGHT); break;
    case 26084: key_up(); break;
    case 25983: key_down(); break;
    case 27823: key_sit(); break;
    case 62574:
        if (people[PELLET_ERIC].x & 128)
            action_start(STATUS_FIRES, 24, 8);
        break;
    case 62610: action_start(STATUS_HITS, 18, 10); break;
    case 62617:
        if (on_floor(he.y))
            action_start(STATUS_JUMPS, 16, 12);
        break;
    case 63056: key_write(); break;
    }
}

/* What he does over several passes. Returns 0 when the keys are free. */
uint8_t eric_do(void)
{
    uint8_t key;

    lines_eric();
    if (!(g.status & 31))
        return 0;
    if (g.status & STATUS_TOLD) {
        if (g.signals[3] & 1) {
            key = key_get();
            if ((key | 32) == 'u')
                g.status &= ~STATUS_TOLD;
        }
    } else if (g.status & STATUS_DOWN)
        fall();
    else if (g.status & STATUS_FIRES)
        fire();
    else if (g.status & STATUS_HITS)
        hit();
    else
        jump();
    return 1;
}

/* The demo: ERIC follows little boy 11. */
uint8_t demo_key(void)
{
    static const uint8_t keys[5] = { 0, 'Q', 'A', 'O', 'P' };
    const person_t *boy = people + BOY_11;
    uint8_t way;

    if (he.state == 5) {
        if (boy->state == 69) {
            g.stand_delay = 0;
            return 0;
        }
        if (!g.stand_delay) {
            g.stand_delay = 29;
            return 0;
        }
        return --g.stand_delay ? 0 : 's';
    }
    g.stand_delay = 0;
    if (g.status & STATUS_SITS)
        return 's';
    way = chase(&he, boy->y, boy->x);
    if (!way) {
        if (boy->state != 69)
            return 0;
        if (!(he.state & FACES_RIGHT))
            return 's';
        way = 3;
    }
    return keys[way] + (frames_low() & 128 ? 32 : 0);
}
