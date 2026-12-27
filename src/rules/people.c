/* Everybody but ERIC: turns, walks, and what goes with a walk. */
#include "rules/rules.h"
#include "rules/routines.h"

#define LOW(w)          (*(uint8_t *)&(w))
#define HIGH(w)         ((uint8_t)((w) >> 8))

/* --- command lists --------------------------------------------------------*/

static uint8_t fetch(person_t *p)
{
    return *ORIG(p->list++);
}

static uint16_t fetch_word(person_t *p)
{
    uint8_t low = fetch(p);

    return low | (uint16_t)fetch(p) << 8;
}

void lists_set(person_t *p, uint8_t id)
{
    uint8_t n = *ORIG(((uint16_t)(152 + (uint8_t)(p - people)) << 8) + id);

    p->flags |= FLAG_RESTART;
    p->list_start = *ORIG(0xFE00 + n) | (uint16_t)*ORIG(0xFE01 + n) << 8;
}

static uint8_t signal_up(uint8_t id)
{
    return g.signals[id >> 3] & bits[id & 7];
}

/* --- walks ----------------------------------------------------------------*/

static uint8_t turn(person_t *p)
{
    pose_state(p, p->state ^ FACES_RIGHT);
    return DONE;
}

/* The next half of a step, the way he faces. */
static void step(person_t *p)
{
    uint8_t s = p->state + 1, x = p->x;

    if (!(s & 1)) {
        x += p->state & FACES_RIGHT ? 1 : -1;
        s = (p->state & 252) | (s & 3);
    }
    pose(p, s, p->y, x);
}

static uint8_t task_walk(person_t *p)
{
    if (!--p->arg2 || (p->arg == p->x && !(p->state & 1))) {
        p->task = 0;
        return AGAIN;
    }
    if (p->x != p->arg && (p->x > p->arg) == (p->state >> 7))
        return turn(p);
    step(p);
    return DONE;
}

static uint8_t task_stairs(person_t *p, uint8_t up)
{
    uint8_t s = p->state + 1, y = p->y, x = p->x;

    if (!--p->arg) {
        p->task = 0;
        return AGAIN;
    }
    if (s & 1) {
        if (up)
            --y;
    } else {
        x += p->state & FACES_RIGHT ? 1 : -1;
        if (!(s & 2))
            s -= 4;
        if (!up)
            ++y;
    }
    pose(p, s, y, x);
    return DONE;
}

static uint8_t set_task(person_t *p, uint16_t task, uint8_t arg)
{
    p->task = task;
    p->arg = arg;
    p->arg2 = 9;
    return AGAIN;
}

#define WALK_TO(x) set_task(p, TASK_WALK, x)

/* To a staircase. At its end he turns to it, then takes it. */
static uint8_t to_stairs(person_t *p, uint8_t x, uint8_t faces, uint16_t task)
{
    if (p->x != x || p->state & 1)
        return WALK_TO(x);
    if ((p->state & FACES_RIGHT) != faces)
        return turn(p);
    return set_task(p, task, 15);
}

static uint8_t down_left(person_t *p)
{
    return to_stairs(p, 12, FACES_RIGHT, TASK_DOWN);
}

static uint8_t down_right(person_t *p)
{
    return to_stairs(p, 77, 0, TASK_DOWN);
}

static uint8_t up_left(person_t *p)
{
    return to_stairs(p, 19, 0, TASK_UP);
}

static uint8_t up_right(person_t *p)
{
    return to_stairs(p, 70, FACES_RIGHT, TASK_UP);
}

static uint8_t go_on(person_t *p)
{
    uint8_t to = p->to_x, wall = p->y == FLOOR_TOP ? 57 : 38;

    if (p->y == p->to_y) {
        if (p->x == to) {
            if (!(p->state & 1)) {
                p->command = 0;
                return AGAIN;
            }
            return WALK_TO(to);
        }
        if (p->y == FLOOR_BOTTOM || (wall < p->x) == (wall < to))
            return WALK_TO(to);
        return wall < p->x ? down_right(p) : down_left(p);
    }
    if (p->y == FLOOR_BOTTOM) {
        wall = p->to_y == FLOOR_MIDDLE ? 38 : 57;
        return wall < to ? up_right(p) : up_left(p);
    }
    if (p->y == FLOOR_TOP || p->to_y == FLOOR_BOTTOM)
        return wall < p->x ? down_right(p) : down_left(p);
    /* from the middle floor to the top */
    if (38 >= p->x)
        return 57 < to ? down_left(p) : up_left(p);
    return 57 >= to ? down_right(p) : up_right(p);
}

/* He stands up first. */
static uint8_t go(person_t *p)
{
    p->command = GO_ON;
    if ((p->state & 7) >= 4) {
        pose_state(p, p->state & 248);
        return DONE;
    }
    return go_on(p);
}

static uint8_t go_random(person_t *p)
{
    uint8_t n = chance() & 6;

    p->to_y = tables.places[n];
    p->to_x = tables.places[n + 1];
    return go(p);
}

/* Up and down, at most 7 cells left of where he came to, until a signal. */
static uint8_t stroll(person_t *p)
{
    uint8_t to = p->to_x;

    if (signal_up(p->to_y)) {
        if (p->x == to && !(p->state & 1)) {
            p->command = 0;
            return AGAIN;
        }
    } else
        to += (chance() & 7) - 7;
    p->task = TASK_WALK;
    p->arg = to;
    p->arg2 = 30;
    return AGAIN;
}

/* --- chairs ---------------------------------------------------------------*/

/* He sits down on the chair beside him, and pushes off who sits there. */
void sit(person_t *p)
{
    uint8_t n;
    person_t *o;

    for (n = 0; n != PEOPLE; ++n) {
        if (n == WACKER)
            n = WANDER;
        else if (n == PELLET_WANDER)
            n = ERIC;
        o = people + n;
        if (o->x != p->x || o->y != p->y || (o->state & 15) != 5)
            continue;
        if (n == ERIC)
            g.status |= STATUS_DOWN;
        else if (HIGH(o->busy)) {
            /* somebody else pushes him: on to the next chair */
            pose_state(p, p->state + 1);
            return;
        } else
            o->busy = BUSY_PUSHED;
        break;
    }
    p->busy = 0;
    pose_state(p, (p->state & 248) + 5);
}

static uint8_t busy_seat(person_t *p)
{
    uint8_t c;

    if (p->state & 1) {
        step(p);
        return DONE;
    }
    c = chair(p->state & FACES_RIGHT, p->y, p->x);
    if (c == CHAIR_HERE)
        sit(p);
    else
        pose_state(p, c == CHAIR_TURN ? p->state ^ FACES_RIGHT : p->state + 1);
    return DONE;
}

/* --- falls, punches and pellets -------------------------------------------*/

static void knock(person_t *p)
{
    p->busy = BUSY_DOWN;
    p->count = 20;
}

static uint8_t busy_down(person_t *p)
{
    uint8_t n = p - people;

    switch (--p->count) {
    case 0:
        p->busy = 0;
        return AGAIN;
    case 19:
        p->before = p->state;
        pose_state(p, (p->state & 248) + 7);
        break;
    case 18:
        if (g.mode == MODE_SAFE && n >= WACKER && n < CREAK)
            letter_reveal(p);
        break;
    case 9:
        if (n >= WACKER && n < WANDER)
            lines_nearest(p);
        break;
    case 1:
        pose_state(p, p->before);
        break;
    }
    return DONE;
}

/* Little boys who run knock over whom they meet. */
static void always_trip(person_t *p)
{
    uint8_t n;
    person_t *o = people + WACKER;

    if (!on_floor(p->y))
        return;
    for (n = WACKER; n != PEOPLE; ++n, ++o) {
        if (n == PELLET_WANDER) {
            n = ERIC;
            o = people + ERIC;
        }
        if (o->x != p->x || o->y != p->y)
            continue;
        if (n == ERIC)
            g.status |= STATUS_DOWN;
        else if (!HIGH(o->busy))
            knock(o);
    }
}

/* Is he at this place, and does he look at the fist? */
static uint8_t in_reach(const person_t *o, uint8_t state, uint8_t y, uint8_t x)
{
    return o->x == x && o->y == y && (o->state ^ state) & FACES_RIGHT && !HIGH(o->busy);
}

/* Who of the boys is in reach. */
static uint8_t boy_in_reach(uint8_t state, uint8_t y, uint8_t x, uint8_t boys)
{
    uint8_t n;

    for (n = EINSTEIN; n >= WANDER; --n)
        if (in_reach(people + n, state, y, x))
            return n;
    for (n = 0; n != boys; ++n)
        if (in_reach(people + n, state, y, x))
            return n;
    return NOBODY;
}

uint8_t punch(person_t *p)
{
    uint8_t x = p->state & FACES_RIGHT ? p->x + 2 : p->x - 2, n;

    if (!g.status && in_reach(people + ERIC, p->state, p->y, x)) {
        g.status |= STATUS_DOWN;
        return ERIC;
    }
    n = boy_in_reach(p->state, p->y, x, 11);
    if (n != NOBODY)
        knock(people + n);
    return n;
}

/* ANGELFACE hits. The result is not 0 when he starts. */
static uint8_t always_hit(person_t *p)
{
    uint8_t x;

    if (HIGH(p->busy) || p->state & 1 || !on_floor(p->y) || seen(p) != NOBODY)
        return 0;
    x = p->state & FACES_RIGHT ? p->x + 3 : p->x - 3;
    /* He never aims at little boys 8 to 11. */
    if (!in_reach(people + ERIC, p->state, p->y, x) && boy_in_reach(p->state, p->y, x, 7) == NOBODY)
        return 0;
    p->count = p->state;
    p->busy = BUSY_HIT_1;
    return 1;
}

/* BOY WANDER fires. */
static uint8_t always_fire(person_t *p)
{
    if (p->x & 3 || p->state & 1 || HIGH(p->busy) || !(chance() & 1) || !on_floor(p->y) || seen(p) != NOBODY)
        return 0;
    if (!(people[PELLET_WANDER].x & 128))
        return 0;
    p->busy = BUSY_FIRE_1;
    return 1;
}

void launch(person_t *pellet, uint8_t state, uint8_t y, uint8_t x)
{
    pellet->state = state;
    pellet->y = y;
    pellet->x = x;
    pellet->busy = BUSY_PELLET;
    pellet->count = 13;
}

static void pellet_off(person_t *p)
{
    p->x = 150;
    p->busy = 0;
}

static void pellet_shield(person_t *p)
{
    if (shield_hit(p->y + 1, p->x + 1))
        p->count = 1;
}

static uint8_t busy_pellet(person_t *p)
{
    uint8_t x = p->state & FACES_RIGHT ? p->x + 1 : p->x - 1, n;
    person_t *o;

    mark(p);
    if (!--p->count || x >= 96 || (p->y == FLOOR_TOP && x == 57) || (p->y == FLOOR_MIDDLE && x == 38)) {
        pellet_off(p);
        return DONE;
    }
    pose(p, p->state, p->y, x);
    if (!on_floor(p->y)) {
        pellet_shield(p);
        return DONE;
    }
    if (p->count >= 8)
        return DONE;
    if (people[ERIC].x == p->x && people[ERIC].y == p->y) {
        g.status |= STATUS_DOWN;
        p->count = 1;
        return DONE;
    }
    for (n = EINSTEIN; n >= WACKER; --n) {
        o = people + n;
        if (o->x != p->x || o->y != p->y)
            continue;
        if (!HIGH(o->busy)) {
            knock(o);
            p->count = 1;
            if (n == ANGELFACE)
                score_add(1);
            return DONE;
        }
        if ((o->state & 127) >= 72 && (o->state & 7) == 7) {
            /* off the head of a teacher who sits on the floor */
            p->busy = BUSY_PELLET_UP;
            p->count = 5;
            return DONE;
        }
    }
    return DONE;
}

static uint8_t busy_pellet_up(person_t *p)
{
    mark(p);
    if (p->y == 152 || !--p->count) {
        pellet_off(p);
        return DONE;
    }
    pose(p, p->state, p->y - 1, p->x);
    pellet_shield(p);
    return DONE;
}

/* --- the search for ERIC --------------------------------------------------*/

static void fast(person_t *p)
{
    p->pace = 4;
    p->flags &= ~FLAG_SLOW;
}

/* The first half of a step of the search. */
static void search_step(person_t *p, uint8_t way)
{
    uint8_t y = p->y, right = p->state & FACES_RIGHT;

    if ((way == WAY_LEFT && right) || (way == WAY_RIGHT && !right)) {
        turn(p);
        return;
    }
    p->arg = right ? 1 : 0xFF;
    p->arg2 = way == WAY_DOWN;
    if (way == WAY_UP)
        --y;
    LOW(p->task) = LOW_SEARCH_STRIDE;
    pose(p, p->state + 1, y, p->x);
}

static uint8_t search_stride(person_t *p)
{
    LOW(p->task) = LOW_SEARCH;
    /* Fault: on the way left, the legs go back to the picture before. */
    pose(p, (p->state & 252) | ((p->arg + p->state) & 3), p->y + p->arg2, p->x + p->arg);
    return DONE;
}

static uint8_t task_search(person_t *p)
{
    uint8_t y, x, way, n;

    eric_position(&y, &x);
    fast(p);
    way = chase(p, y, x);
    if (way == WAY_HERE || way >= WAY_LEFT) {
        if (p->flags & FLAG_RESTART) {
            p->task = 0;
            return AGAIN;
        }
        if (eric_present()) {
            /* back to the last GO_TO but one of his list */
            for (n = 2; n; --n)
                do
                    --p->list;
                while (*ORIG(p->list) != (uint8_t)GO_TO);
            p->task = 0;
            p->command = 0;
            return AGAIN;
        }
    }
    if (way != WAY_HERE)
        search_step(p, way);
    else if (!frames_low())
        turn(p);
    return DONE;
}

/* To ERIC, to tell him something. */
static uint8_t busy_find(person_t *p)
{
    uint8_t y, x, far_y, far_x;

    if (p == people + WACKER)
        fast(p);
    if (LOW(p->task) == LOW_SEARCH_STRIDE)
        return search_stride(p);
    eric_position(&y, &x);
    far_y = p->y < y ? y - p->y : p->y - y;
    far_x = p->x < x ? x - p->x : p->x - x;
    if (far_y < 4 && far_x < 4 && on_floor(p->y)) {
        if (g.status & 127)
            return DONE;
        p->busy = 0;
        p->task = 0;
        p->command = 0;
        return AGAIN;
    }
    search_step(p, chase(p, y, x));
    return DONE;
}

/* ANGELFACE has mumps. */
static void always_mumps(person_t *p)
{
    if (!(g.signals[3] & 16))
        return;
    fast(p);
    if (people[ERIC].x == p->x && people[ERIC].y == p->y)
        g.signals[3] |= 32;
}

/* --- his turn -------------------------------------------------------------*/

static uint8_t busy_do(person_t *p)
{
    uint8_t faces = p->state & FACES_RIGHT;

    switch (p->busy) {
    case BUSY_DOWN:      return busy_down(p);
    case BUSY_PUSHED:
        p->count = 4;
        p->busy = BUSY_PUSHED_2;
        pose_state(p, p->state + 1);
        break;
    case BUSY_PUSHED_2:
        if (--p->count)
            break;
        p->busy = BUSY_SEAT;
        /* EINSTEIN takes the same chair back; the others go to the left */
        pose(p, p->state & 248, p->y, p == people + EINSTEIN ? p->x : p->x - 1);
        break;
    case BUSY_SEAT:      return busy_seat(p);
    case BUSY_PELLET:    return busy_pellet(p);
    case BUSY_PELLET_UP: return busy_pellet_up(p);
    case BUSY_HIT_1:
        p->busy = BUSY_HIT_2;
        pose_state(p, faces + 42);
        break;
    case BUSY_HIT_2:
        p->busy = BUSY_HIT_3;
        pose_state(p, p->state + 1);
        punch(p);
        break;
    case BUSY_HIT_3:
        p->busy = BUSY_HIT_4;
        pose_state(p, p->count);
        break;
    case BUSY_FIRE_1:
        p->busy = BUSY_FIRE_2;
        p->count = p->state;
        pose_state(p, faces + 56);
        break;
    case BUSY_FIRE_2:
        p->busy = BUSY_FIRE_3;
        pose_state(p, p->state + 1);
        break;
    case BUSY_FIRE_3:
        p->busy = BUSY_FIRE_4;
        launch(people + PELLET_WANDER, p->state + 70, p->y, p->x);
        break;
    case BUSY_FIRE_4:
        p->busy = BUSY_FIRE_5;
        pose_state(p, p->state - 1);
        break;
    case BUSY_FIRE_5:
        p->busy = BUSY_FIRE_6;
        pose_state(p, p->count);
        break;
    case BUSY_FIND:      return busy_find(p);
    default:                    /* BUSY_HIT_4, BUSY_FIRE_6 */
        p->busy = 0;
        return AGAIN;
    }
    return DONE;
}

static uint8_t always_do(person_t *p)
{
    switch (p->always) {
    case ALWAYS_TRIP:  always_trip(p); break;
    case ALWAYS_HIT:   return always_hit(p);
    case ALWAYS_FIRE:  return always_fire(p);
    case ALWAYS_FAST:  fast(p); break;
    case ALWAYS_MUMPS: always_mumps(p); break;
    }
    return 0;
}

static uint8_t task_do(person_t *p)
{
    switch (p->task) {
    case TASK_WALK:          return task_walk(p);
    case TASK_UP:            return task_stairs(p, 1);
    case TASK_DOWN:          return task_stairs(p, 0);
    case TASK_SEARCH:        return task_search(p);
    case TASK_SEARCH_STRIDE: return search_stride(p);
    }
    return lesson_task(p);
}

static uint8_t command_do(person_t *p)
{
    uint8_t n;

    switch (p->command) {
    case NOTHING:
        return DONE;
    case STROLL:
        p->flags &= 159;
        p->to_y = fetch(p);
        p->command = STROLL_ON;
        return stroll(p);
    case STROLL_ON:
        return stroll(p);
    case GO_TO:
        p->flags &= 159;
        p->to_y = fetch(p);
        p->to_x = fetch(p);
        return go(p);
    case GO_ON:
        return go_on(p);
    case GO_RANDOM:
        p->flags &= 159;
        return go_random(p);
    case STAMPEDE:
        p->flags = (p->flags & 31) | FLAG_FAST;
        p->always = ALWAYS_TRIP;
        return go_random(p);
    case STAMPEDE_AFTER:
        p->flags = (p->flags & 31) | FLAG_FAST;
        if (HIGH(people[BOY_1].always) != ALWAYS_TRIP >> 8)
            return DONE;
        p->always = ALWAYS_TRIP;
        p->to_y = people[BOY_1].to_y;
        p->to_x = people[BOY_1].to_x;
        return go(p);
    case STROLLS_ON:
        if (!--p->walks)
            break;
        return stroll(p);
    case STROLLS:
        p->flags &= 159;
        p->command = STROLLS_ON;
        p->walks = fetch(p);
        p->to_y = fetch(p);
        return stroll(p);
    case SIGNAL_DOWN:
        n = fetch(p);
        g.signals[n >> 3] &= ~bits[n & 7];
        break;
    case SIGNAL_UP:
        n = fetch(p);
        g.signals[n >> 3] |= bits[n & 7];
        break;
    case FIND_SEAT:
        p->command = 0;
        p->busy = BUSY_SEAT;
        return busy_seat(p);
    case RESTART_EARLY:
        if (g.clock >> 8 < 15)
            break;
    case RESTART:
        /* Fault: in a special playtime, this is the list of the timetable's
         * playtime, not of the special one. */
        lists_set(p, *ORIG(0xFE00 + g.lesson_number));
        return AGAIN;
    case MUMPS_AGAIN:
        p->list = 64257;
    case SET_ALWAYS:
    case SET_ALWAYS_2:
        p->always = fetch_word(p);
        p->command = fetch_word(p);
        return AGAIN;
    case WRITE_IF_EARLY:
        if (signal_up(fetch(p)))
            break;
        p->command = WRITE;
        return AGAIN;
    case FIND_ERIC:
        g.clock = 0xFF00 | (uint8_t)g.clock;
        mark(p);
        p->state &= 250;
        LOW(p->task) = LOW_SEARCH;
        p->busy = BUSY_FIND;
        return busy_find(p);
    default:
        return lesson_command(p);
    }
    p->command = 0;
    return AGAIN;
}

/* Is it time for him to move? A slow one misses every second turn. */
static uint8_t due(person_t *p)
{
    uint8_t r;

    if (--p->pace)
        return !(p->pace & 1) || !(p->flags & FLAG_SLOW);
    r = (chance() & 61) + 4;
    p->pace = r >> 1;
    p->flags &= ~FLAG_SLOW;
    if (p->flags & 0x50 || (r & 1 && !(p->flags & FLAG_FAST)))
        p->flags |= FLAG_SLOW;
    return 1;
}

static void person_move(person_t *p)
{
    uint8_t more = AGAIN;

    if (!due(p))
        return;
    if (HIGH(p->busy))
        more = busy_do(p);
    else if (always_do(p))
        return;
    while (more && !g.over) {
        if (HIGH(p->task)) {
            more = task_do(p);
            continue;
        }
        if ((p->flags & 3) == FLAG_RESTART) {
            p->flags &= ~FLAG_RESTART;
            p->list = p->list_start;
            p->command = 0;
        }
        if (!HIGH(p->command)) {
            p->always = NOTHING;
            p->command = fetch_word(p);
        }
        more = command_do(p);
    }
}

void people_move(void)
{
    uint8_t n;

    for (n = 3; n; --n) {
        if (++g.moved >= ERIC)
            g.moved = 0;
        person_move(people + g.moved);
    }
}
