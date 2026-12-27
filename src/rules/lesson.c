/* Lessons: what teachers and EINSTEIN do, the boards, speech, lines, the
 * shields and the main loop. */
#include "rules/rules.h"
#include "rules/routines.h"

/* Texts of the original. */
#define TEXT_TALE_HIT      61689
#define TEXT_TALE_ABSENT   61699
#define TEXT_TALE_BOARD    61714
#define TEXT_BIRTH         61741
#define TEXT_SIT_ROCKITT   61785
#define TEXT_SIT_WITHIT    61819
#define TEXT_SIT_CREAK     61847
#define TEXT_SIT_WACKER    61889
#define TEXT_HOME_LINES    61926
#define TEXT_PAGE_1        62050
#define TEXT_PAGE_2        62109
#define TEXT_ESSAY         62166
#define TEXT_HOME_MUMPS    64150
#define TEXT_2000          56832
#define TEXT_PRESS_U       60640
#define TEXT_ANGELFACE     65280
#define TEXT_EINSTEIN      65333
#define TEXT_WANDER        65423
#define TEXT_SPACES        55830

#define ME(p) ((uint8_t)((p) - people))

/* --- where ERIC is --------------------------------------------------------*/

void eric_position(uint8_t *y, uint8_t *x)
{
    *y = g.status & STATUS_JUMPS ? jump_floor(people[ERIC].y) : people[ERIC].y;
    *x = people[ERIC].x;
}

/* The room of a place on a floor: 0 private, 1 to 6 as in g.lesson, 7 none. */
uint8_t region_of(uint8_t y, uint8_t x)
{
    const uint8_t *r = tables.regions + (y == FLOOR_TOP ? 0 : y == FLOOR_MIDDLE ? 12 : 22);

    while (x >= *r)
        r += 2;
    return r[1];
}

uint8_t eric_present(void)
{
    uint8_t y, x;

    eric_position(&y, &x);
    return on_floor(y) && region_of(y, x) == (g.lesson & 7);
}

/* --- who sees whom --------------------------------------------------------*/

/* Ten cells to each side, but not through a wall. */
static void view_range(uint8_t y, uint8_t x, uint8_t *low, uint8_t *high)
{
    uint8_t wall = y == FLOOR_MIDDLE ? 38 : 57;

    *low = 0;
    *high = 96;
    if (x >= 10) {
        *low = x - 10;
        if (y != FLOOR_BOTTOM && wall >= *low && wall < x)
            *low = wall;
    }
    if (x >= 86)
        return;
    *high = x + 10;
    --wall;
    if (y != FLOOR_BOTTOM && wall < *high && wall >= x)
        *high = wall;
}

uint8_t seen_at(uint8_t y, uint8_t x)
{
    uint8_t low, high, n;
    const person_t *t = people + WACKER;

    view_range(y, x, &low, &high);
    for (n = WACKER; n != WANDER; ++n, ++t) {
        if (t->x > high || t->x < low || t->busy >> 8 || near_floor(t->y) != y)
            continue;
        if (t->x == x || (t->x < x) == (t->state >> 7))
            return n;
    }
    return NOBODY;
}

uint8_t seen(const person_t *p)
{
    return seen_at(near_floor(p->y), p->x);
}

/* --- score, shields and the safe ------------------------------------------*/

void score_add(uint8_t tens)
{
    g.score += tens;
    show_number(NUMBER_SCORE);
}

static uint8_t *attribute(uint8_t y, uint8_t x)
{
    return ORIG(((uint16_t)y << 8) + 128 + x);
}

uint8_t shield_hit(uint8_t y, uint8_t x)
{
    uint8_t points, *a;

    if (!(g.mode & 1))
        return 0;
    points = y == 154 ? 10 : y == 160 ? 20 : y == 166 ? 40 : 0;
    if (!points || (uint8_t)(x - g.left) >= 32)
        return 0;
    a = attribute(y, x);
    /* Fault: a speech bubble over a shield protects it. */
    if (!(*a & 56) || !(*a & 7) || (*a >> 7) != (g.mode >> 1))
        return 0;
    *a ^= 128;
    show_shield(y, x);
    score_add(points);
    sound(SOUND_SHIELD);
    if (!--g.shields)
        mode_next();
    return 1;
}

static void flash_off(void)
{
    uint8_t y, x;

    for (y = 154; y != 167; ++y)
        for (x = 0; x != 96; ++x)
            *attribute(y, x) &= 127;
    show_flash_off();
}

/* A new code for the safe, and a new year for MR CREAK. */
static void secrets_new(void)
{
    uint8_t i, r, n, who, b;
    const uint8_t *year;

    for (i = 0; i != 4; ++i)
        g.letters[i] = 0;
    for (b = 0; b != 3; ++b)
        for (i = 0; i != 5; ++i)
            (&g.boards[b].text[0])[i] = 0;
    /* MR WACKER has the last letter, from the first 16 of the alphabet */
    n = 4;
    r = chance() & 15;
    who = 0;
    for (;;) {
        g.code[n & 3] = r + 'A';
        g.letters[who] = r + 'A';
        if (!--n)
            break;
        do {
            r = chance();
            who = (r & 1) << 1 | (r >> 1 & 1);
            r = r >> 2 & 31;
        } while (r >= 26 || g.letters[who]);
    }
    do
        r = chance();
    while (r >= 21);
    g.battle = 213 + 2 * r;
    year = ORIG(57088 + 12 * (uint16_t)(uint8_t)(g.battle - 129));
    for (i = 0; i != 4; ++i)
        g.year[i] = year[i];
    g.mode = MODE_FLASH;
}

static void score_set(uint16_t score)
{
    g.score = score;
    show_number(NUMBER_SCORE);
}

/* The last shield, or the safe. */
void mode_next(void)
{
    g.shields = 15;
    switch (++g.mode) {
    case 4:
        score_set(g.score + 500);
        show_text(65248);
        g.clock = 12 << 8 | (uint8_t)g.clock;
        /* a year up: as a new game */
    case MODE_FLASH:
        secrets_new();
        flash_off();
        sound(TUNE_THEME);
        break;
    default:
        score_set(g.score + (g.mode == MODE_SAFE ? 200 : 100));
        sound(TUNE_SHIELDS);
    }
}

/* --- lines ----------------------------------------------------------------*/

void lines_check(void)
{
    person_t *w = people + WACKER;

    if (g.lines < 1000)
        return;
    w->list_start = 64226;
    w->flags |= FLAG_RESTART;
    g.clock |= 0xFF00;
}

static uint8_t text_place(uint8_t *y, uint8_t *x)
{
    *x &= 248;
    *y = *y < 155 ? 0 : *y - 155;
    return (uint8_t)(*x - g.left) < 32;
}

void give_lines(uint8_t who, uint8_t text, uint8_t y, uint8_t x)
{
    uint8_t tens;

    if (g.no_lines || !text_place(&y, &x))
        return;
    tens = ((chance() & 14) + 2) * 5;
    if (who == ERIC) {
        g.lines += tens;
        show_number(NUMBER_LINES);
        lines_check();
    } else if (who != WANDER)
        score_add(tens);
    show_lines(who, tens, text, y, x);
}

/* A teacher who was knocked down blames who is near. */
void lines_nearest(const person_t *teacher)
{
    static const uint8_t kids[4] = { ERIC, WANDER, ANGELFACE, EINSTEIN };
    uint8_t low, high, i, y, x, d, best = 255, who = NOBODY;

    view_range(teacher->y, teacher->x, &low, &high);
    for (i = 0; i != 4; ++i) {
        x = people[kids[i]].x;
        y = people[kids[i]].y;
        y = !i && g.status & STATUS_JUMPS ? jump_floor(y) : near_floor(y);
        if (y != teacher->y || x > high || x < low)
            continue;
        d = x < teacher->x ? teacher->x - x : x - teacher->x;
        if (d < best) {
            best = d;
            who = kids[i];
        }
    }
    if (who != NOBODY)
        give_lines(who, 8, teacher->y + 1, teacher->x);
}

/* Is ERIC where he must be, and as he must be? */
void lines_eric(void)
{
    uint8_t y, x, room, text, t, hidden = 0, check, started = 0, s;

    if (g.lines_delay && g.lines_delay-- >= 75)
        return;
    eric_position(&y, &x);
    if (!on_floor(y) && g.status & STATUS_SITS)
        text = 0;
    else {
        /* Fault: on the stairs it takes a number from the table of rooms. */
        room = on_floor(y) ? region_of(y, x) : tables.regions[22];
        if (!room)
            text = 1;
        else {
            check = g.signals[0] & 128 || (room < 5 && (uint8_t)(g.clock >> 8) < 19);
            if (check && (g.lesson & 7) != room)
                text = 2;
            else {
                if (check)
                    started = g.signals[0] & 64;
                s = people[ERIC].state;
                if (started) {
                    if ((s & 15) == 5)
                        return;
                    text = 3;
                } else {
                    if ((s & 7) < 6)
                        return;
                    text = 4;
                }
            }
        }
    }
    /* not the same teacher again so soon */
    if (g.lines_delay) {
        hidden = people[g.lines_teacher].x;
        people[g.lines_teacher].x = 255;
    }
    t = seen_at(near_floor(y), x);
    if (g.lines_delay)
        people[g.lines_teacher].x = hidden;
    if (t == NOBODY)
        return;
    g.lines_delay = 150;
    g.lines_teacher = t;
    if (text == 2 && (g.lesson >> 4) + WACKER == t) {
        text = 5;
        if (g.signals[0] & 32) {
            g.signals[0] ^= 16;
            text = g.signals[0] & 16 ? 6 : 7;
        }
        g.signals[0] |= 32;
    }
    give_lines(ERIC, text, people[t].y, people[t].x);
}

void letter_reveal(const person_t *t)
{
    uint8_t y = t->y, x = t->x;

    if (text_place(&y, &x))
        show_letter(g.letters[ME(t) - WACKER], y, x);
}

/* --- texts ----------------------------------------------------------------*/

/* The next letter of what he says or writes. A code can stand for a name or
 * a word in the middle of the text. */
uint8_t next_letter(person_t *p)
{
    uint8_t c;
    uint16_t *text = (uint16_t *)&p->arg;

    if (p->sub >> 8) {
        c = *ORIG(p->sub);
        if (c) {
            ++p->sub;
            return c;
        }
        p->sub = 0;
    }
    c = *ORIG((*text)++);
    if (c & 128)
        p->sub = 57088 + 12 * (uint16_t)(c & 127);
    else if (c >= 32 || c < 16)
        return c;
    else
        p->sub = 55680 + 14 * (uint16_t)(c - 16);
    return *ORIG(p->sub++);
}

static void say(person_t *p, uint16_t text)
{
    *(uint16_t *)&p->arg = text;
}

/* --- blackboards ----------------------------------------------------------*/

static const uint8_t board_y[3] = { 155, 161, 161 }, board_x[3] = { 42, 26, 41 };

uint8_t board_of(const person_t *p)
{
    return p->y < 160 ? 0 : p->x < 37 ? 1 : 2;
}

/* One letter, in the first free columns. */
void chalk(uint8_t b, uint8_t *position, uint8_t letter)
{
    uint8_t w = *ORIG(55552 + letter), at = *position;

    if ((at & 63) + w >= 63)
        at = (at & 64) ^ 64;
    mark_cells(board_y[b] + (at >> 6), board_x[b] + (at >> 3 & 7));
    show_chalk(b, at, letter);
    *position = at + w + 1;
}

/* Returns 0 at the end of the text. */
static uint8_t write_letter(person_t *p)
{
    uint8_t c = next_letter(p), b = board_of(p);

    if (!c) {
        g.boards[b].position = 255;
        return 0;
    }
    if (c == 2)
        g.boards[b].position = (g.boards[b].position & 64) ^ 64;
    else
        chalk(b, &g.boards[b].position, c);
    return 1;
}

static uint8_t task_write(person_t *p)
{
    uint8_t s = p->state;

    if (!write_letter(p)) {
        s &= 248;
        if (!(s & 64))
            s &= 240;
        pose_state(p, s);
        p->task = 0;
        return AGAIN;
    }
    if (s & 64)
        s = (s & 248) == s ? s + 5 : s & 248;
    else
        s = (s & FACES_RIGHT) + ((s & 127) == 60 ? 61 : 60);
    pose_state(p, s);
    return DONE;
}

static uint8_t task_write_start(person_t *p)
{
    board_t *b = g.boards + board_of(p);
    uint8_t n = ORIG_NUMBER(ME(p));

    if (b->writer) {
        p->task = 0;
        return AGAIN;
    }
    b->writer = n;
    p->sub = 0;
    p->arg2 = ME(p) >= WANDER ? 229 : n + 67;
    p->arg = chance() & 224;
    p->task = TASK_WRITE_ON;
    return task_write(p);
}

/* 8 times: two halves of a step, arm up, arm down. */
static uint8_t task_wipe(person_t *p)
{
    uint8_t b = board_of(p), s = p->state;

    if (p->task == TASK_WIPE) {
        p->task = TASK_WIPE_ON;
        p->arg = 32;
        p->arg2 = board_x[b] + 7;
        *(uint8_t *)&p->sub = board_y[b];
    }
    if (--p->arg & 128) {
        g.boards[b].position = 1;
        g.boards[b].writer = 0;
        p->task = 0;
        return AGAIN;
    }
    if (!(p->arg & 1)) {
        pose(p, s & 248, p->y, p->arg & 2 ? p->x - 1 : p->x);
        return DONE;
    }
    if (p->arg & 2) {
        pose_state(p, s + 1);
        return DONE;
    }
    pose_state(p, s + 5);
    mark_cells(board_y[b], p->arg2);
    mark_cells(board_y[b] + 1, p->arg2);
    show_wipe(b, p->arg2 - board_x[b]);
    --p->arg2;
    return DONE;
}

/* --- speech ---------------------------------------------------------------*/

static uint8_t bubble_under[18];        /* the attributes that it covers */

static void bubble_attributes(uint8_t put)
{
    uint8_t i, *a = attribute(g.lip_y - 2, g.lip_x & 120), *u = bubble_under;

    for (i = 0; i != 17; ++i, ++a, ++u) {
        if (i == 8)
            a += 248;
        else if (i == 16)
            a = attribute(g.lip_y, g.lip_x);
        if (put) {
            *u = *a;
            *a = 56;
        } else
            *a = *u;
    }
}

static void bubble_mark(void)
{
    mark_row(g.lip_y - 2, g.lip_x & 120);
    mark_row(g.lip_y - 1, g.lip_x & 120);
    mark_cells(g.lip_y, g.lip_x);
}

static uint8_t bubble_in_view(void)
{
    return (uint8_t)((g.lip_x & 120) - g.left) < 32;
}

/* His bubble, when he is in view and nobody else speaks. */
static uint8_t task_speak_wait(person_t *p)
{
    if ((uint8_t)(p->x + 1 - g.left) >= 32) {
        p->task = 0;
        return AGAIN;
    }
    p->task = TASK_SPEAK_WAIT;
    if (g.lip_y)
        return DONE;
    g.lip_x = p->x + 1;
    g.lip_y = ME(p) < WANDER ? p->y - 1 : p->y;
    bubble_attributes(1);
    bubble_mark();
    show_bubble();
    p->task = TASK_SPEAK_ON;
    return DONE;
}

void speech_end(void)
{
    if (!g.lip_y)
        return;
    if (bubble_in_view())
        bubble_mark();
    bubble_attributes(0);
    show_bubble_off();
    g.lip_x = g.lip_y = 0;
}

static uint8_t say_letter(person_t *p)
{
    uint8_t c = next_letter(p);

    if (!c)
        return 0;
    if (c == 3) {
        say(p, TEXT_SPACES);
        c = ' ';
    } else if (c == 2)
        c = ' ';
    if (!bubble_in_view())
        return 0;
    show_bubble_letter(c);
    return 1;
}

static uint8_t task_speak_on(person_t *p)
{
    p->pace = 4;
    p->flags |= FLAG_SLOW;
    if (say_letter(p) && say_letter(p))
        return DONE;
    speech_end();
    p->task = 0;
    return AGAIN;
}

uint8_t lesson_task(person_t *p)
{
    switch (p->task) {
    case TASK_WIPE:
    case TASK_WIPE_ON:    return task_wipe(p);
    case TASK_WRITE:      return task_write_start(p);
    case TASK_WRITE_ON:   return task_write(p);
    case TASK_SPEAK:
        p->sub = 0;
    case TASK_SPEAK_WAIT: return task_speak_wait(p);
    case TASK_SPEAK_ON:   return task_speak_on(p);
    case TASK_LISTEN:
        if (g.signals[1] & 128)
            return DONE;
        break;
    }
    p->task = 0;
    return AGAIN;
}

/* --- the commands of a lesson ---------------------------------------------
 *
 * A command goes on at `next` when its task is over. */

static uint8_t wait_for(person_t *p, uint16_t task, uint16_t next)
{
    p->task = task;
    p->command = next;
    return AGAIN;
}

static uint8_t speak(person_t *p, uint16_t text, uint16_t next)
{
    say(p, text);
    return wait_for(p, TASK_SPEAK, next);
}

/* EINSTEIN speaks, and the teacher waits. */
static uint8_t einstein(person_t *p, uint16_t next)
{
    g.signals[1] |= 128;
    wait_for(p, TASK_LISTEN, next);
    return DONE;
}

static uint8_t tale(person_t *p, uint16_t text, uint16_t next)
{
    say(people + EINSTEIN, text);
    return einstein(p, next);
}

static void scold(person_t *p, uint8_t who, uint8_t text)
{
    give_lines(who, text, p->y, p->x);
}

/* A teacher does not always like tales. */
static uint8_t tale_punished(person_t *p)
{
    if (chance() >= (uint8_t)((ME(p) - WACKER) << 4))
        return 0;
    scold(p, EINSTEIN, 9);
    return 1;
}

static uint8_t speak_page(person_t *p, uint16_t next)
{
    uint8_t r = chance(), n, *to;
    uint16_t text = r & 128 ? TEXT_PAGE_1 : TEXT_PAGE_2;

    to = ORIG(r & 128 ? 62063 : 62138);
    r |= 128;
    n = r / 100;
    *to++ = '0' + n;
    r -= n * 100;
    *to++ = '0' + r / 10;
    *to = '0' + r % 10;
    return speak(p, text, next);
}

static uint8_t to_middle(person_t *p, uint16_t next)
{
    p->arg = p->arg2 = p->x + 3;
    return wait_for(p, TASK_WALK, next);
}

/* There is no board in the Map Room. */
static uint8_t in_map_room(const person_t *p)
{
    return p->y < 160 && p->x >= 58;
}

/* Is ERIC in class? With EINSTEIN not on his chair, the teacher waits. */
enum { ABSENT, PRESENT, WAIT };

static uint8_t class_ready(person_t *p, uint16_t again)
{
    if (people[EINSTEIN].state != 21) {
        p->command = again;
        return WAIT;
    }
    return eric_present();
}

static uint8_t two_digits(uint8_t *to)
{
    uint8_t r;

    do
        r = chance() & 127;
    while (r >= 100 || r < 32);
    to[0] = '0' + r / 10;
    to[1] = '0' + r % 10;
    return r;
}

/* The next question of a teacher, and the answer. */
static uint8_t ask(person_t *p)
{
    const uint8_t *t = tables.questions;
    uint8_t subject = ME(p) - WACKER, r, i, *to;
    uint16_t n;

    if (!subject) {
        n = two_digits(ORIG(61448));
        n *= two_digits(ORIG(61453));
        to = ORIG(61467);
        for (i = 4; i; --i) {
            *--to = '0' + n % 10;
            n /= 10;
        }
    } else {
        if (subject == CREAK - WACKER && (g.mode == MODE_FLASH || g.mode == MODE_SAFE) && !g.year_asked) {
            g.year_asked = 1;
            *ORIG(61687) = g.battle;
            say(people + EINSTEIN, 61665);
            return speak(p, TEXT_BIRTH, QUESTION_ASKED);
        }
        do
            r = chance();
        while (r >= 42);
        r += 86 + 42 * subject;
        t += 8 * subject - 6;
        if (r & 1)
            t += 4;
        *ORIG(0xF000 + *t++) = r;
        *ORIG(0xF000 + *t++) = r ^ 1;
    }
    say(people + EINSTEIN, 0xF000 + t[0]);
    return speak(p, 0xF000 + t[1], QUESTION_ASKED);
}

/* MR CREAK sees the year of his birth on the board. */
static void creak_year(person_t *p)
{
    uint8_t i;
    const board_t *b = g.boards + board_of(p);

    if (ME(p) != CREAK || (g.mode != MODE_FLASH && g.mode != MODE_SAFE) || (p->y < 160 && p->x & 64)
        || b->writer != ORIG_NUMBER(ERIC))
        return;
    for (i = 0; i != 4; ++i)
        if (b->text[i] != g.year[i])
            return;
    letter_reveal(p);
}

static uint8_t dinner_walk(person_t *p, uint8_t to, uint16_t next)
{
    if (!eric_present()) {
        p->task = TASK_SEARCH;
        return AGAIN;
    }
    p->arg = to;
    p->arg2 = 0;
    return wait_for(p, TASK_WALK, next);
}

/* A lesson that ERIC must be in. `at` is the point where it goes on. */
static uint8_t class_eric(person_t *p, uint16_t at)
{
    uint8_t in, b, who;

    for (;;) {
        switch (at) {
        case CLASS_ERIC:
            in = class_ready(p, CLASS_ERIC);
            if (in == WAIT)
                return DONE;
            at = in ? CLASS_CHECK - 8 : ABSENT_TOLD - 6;
            continue;
        case ABSENT_TOLD - 6:
            return tale(p, TEXT_TALE_ABSENT, ABSENT_TOLD);
        case ABSENT_TOLD:
            tale_punished(p);
            return speak_page(p, ABSENT_PAGE);
        case ABSENT_PAGE:
            if (!eric_present()) {
                g.signals[0] |= 128;
                p->task = TASK_SEARCH;
                return AGAIN;
            }
            scold(p, ERIC, g.signals[0] & 128 ? 11 : 10);
        case CLASS_CHECK - 8:
            g.signals[0] |= 192;
        case CLASS_CHECK:
            in = class_ready(p, CLASS_CHECK);
            if (in == WAIT)
                return DONE;
            if (!in) {
                at = ABSENT_TOLD - 6;
                continue;
            }
            if (chance() >= 226)
                return tale(p, TEXT_TALE_HIT, HIT_TOLD);
            at = HIT_CHECK + 5;
            continue;
        case HIT_TOLD:
            if (!tale_punished(p))
                scold(p, ERIC, 8);
        case HIT_CHECK:
            in = class_ready(p, HIT_CHECK);
            if (in == WAIT)
                return DONE;
            if (!in) {
                at = ABSENT_TOLD - 6;
                continue;
            }
        case HIT_CHECK + 5:
            if (in_map_room(p)) {
                at = CLASS_ESSAY + 2;
                continue;
            }
            b = g.boards[board_of(p)].writer;
            if (b >= ORIG_NUMBER(WANDER)) {
                who = b == ORIG_NUMBER(WANDER) && chance() < 200 ? 17 : 16;
                *ORIG(TEXT_TALE_BOARD + 1) = who;
                return tale(p, TEXT_TALE_BOARD, BOARD_TOLD);
            }
            return wait_for(p, TASK_WIPE, CLASS_WIPED);
        case BOARD_TOLD:
            if (!tale_punished(p))
                scold(p, *ORIG(TEXT_TALE_BOARD + 1) & 1 ? WANDER : ERIC, 12);
            return wait_for(p, TASK_WIPE, CLASS_WIPED);
        case CLASS_WIPED:
            return to_middle(p, CLASS_MIDDLE);
        case CLASS_MIDDLE:
            if (chance() >= 180)
                return wait_for(p, TASK_WRITE, CLASS_WROTE);
            at = CLASS_ESSAY + 2;
            continue;
        case CLASS_WROTE:
            if (chance() >= 160)
                return speak(p, TEXT_ESSAY, CLASS_ESSAY);
        case CLASS_ESSAY + 2:
            if (chance() < 240) {
                p->command = QUESTIONS;
                return AGAIN;
            }
            return speak_page(p, CLASS_WALK);
        default:                /* CLASS_ESSAY, CLASS_WALK, CLASS_WALKED */
            in = class_ready(p, CLASS_WALK);
            if (in == WAIT)
                return DONE;
            if (!in) {
                at = ABSENT_TOLD - 6;
                continue;
            }
            p->arg = p->arg2 = p->x ^ 3;
            return wait_for(p, TASK_WALK, CLASS_WALKED);
        }
    }
}

uint8_t lesson_command(person_t *p)
{
    uint8_t n;

    switch (p->command) {
    case ANSWER:
        if (!(g.signals[1] & 128))
            return DONE;
        return wait_for(p, TASK_SPEAK, ANSWERED);
    case ANSWERED:
        p->command = ANSWER;
        g.signals[1] &= 127;
        return DONE;
    case DINNER:
        g.signals[0] |= 128;
    case DINNER_RIGHT:
        return dinner_walk(p, 33, DINNER_LEFT);
    case DINNER_LEFT:
        return dinner_walk(p, 62, DINNER_RIGHT);
    case CLASS:
        if ((g.lesson >> 4) + WACKER != ME(p)) {
            p->command = CLASS_ALONE;
            return AGAIN;
        }
        p->command = CLASS_ERIC;
        g.signals[0] = 0;
        return AGAIN;

    case CLASS_ALONE:
        if (in_map_room(p))
            return speak_page(p, ALONE_PAGE);
        return wait_for(p, TASK_WIPE, ALONE_WIPED);
    case ALONE_WIPED:
        return to_middle(p, ALONE_MIDDLE);
    case ALONE_MIDDLE:
        if (chance() < 160)
            return speak_page(p, ALONE_PAGE);
        return wait_for(p, TASK_WRITE, ALONE_WROTE);
    case ALONE_WROTE:
        if (chance() < 160)
            return speak_page(p, ALONE_PAGE);
        return speak(p, TEXT_ESSAY, ALONE_ESSAY);
    case ALONE_ESSAY:
    case ALONE_PAGE:
    case ALONE_WALKED:
        p->arg = p->x ^ 3;
        return wait_for(p, TASK_WALK, ALONE_WALKED);

    case SIT_DOWN:
        creak_year(p);
        n = ME(p) - WACKER;
        return speak(p, !n ? TEXT_SIT_WACKER : n == 1 ? TEXT_SIT_ROCKITT : n == 2 ? TEXT_SIT_WITHIT : TEXT_SIT_CREAK,
                     SIT_DOWN_SAID);
    case WRITE:
        return wait_for(p, TASK_WRITE, WROTE);

    case QUESTIONS:
    case QUESTIONS_CHECK:
    case QUESTION_NEXT:
        n = class_ready(p, QUESTIONS_CHECK);
        if (n == WAIT)
            return DONE;
        return n ? ask(p) : class_eric(p, ABSENT_TOLD - 6);
    case QUESTION_ASKED:
        return einstein(p, QUESTION_NEXT);

    case LINES_2000:
        return speak(p, TEXT_2000, LINES_2000_SAID);
    case LINES_2000_SAID:
        g.lines += 200;
        show_number(NUMBER_LINES);
        lines_check();
        g.clock = 1 << 8 | (uint8_t)g.clock;
        break;

    case TELL_ERIC:
        g.status |= STATUS_TOLD;
        break;
    case TOLD_ERIC:
        p->repeat = 40;
        g.signals[3] |= 1;
        return speak(p, TEXT_PRESS_U, TOLD_PRESS_U);
    case TOLD_PRESS_U:
        if (!(g.status & STATUS_TOLD)) {
            g.clock = 12 << 8 | (uint8_t)g.clock;
            break;
        }
        if (--p->repeat)
            return DONE;
        g.signals[3] &= ~1;
        break;

    case SEND_HOME:
        g.no_lines = 1;
        return speak(p, ME(p) == WACKER ? TEXT_HOME_LINES : TEXT_HOME_MUMPS, SENT_HOME);
    case SENT_HOME:
        g.no_lines = 0;
        g.over = 1;
        return DONE;
    case SIT_DOWN_SAID:
    case WROTE:
        break;
    default:
        return class_eric(p, p->command);
    }
    if (p->command == TELL_ERIC || (p->command == TOLD_PRESS_U && g.status & STATUS_TOLD)) {
        g.clock |= 0xFF00;
        return speak(p, people[ROCKITT].list_start >> 8 == 250 ? TEXT_ANGELFACE
                        : (uint8_t)people[WACKER].list < 60 ? TEXT_EINSTEIN : TEXT_WANDER, TOLD_ERIC);
    }
    p->command = 0;
    return AGAIN;
}

/* --- the lesson and the main loop -----------------------------------------*/

static void lesson_next(void)
{
    uint8_t id, i, r;

    g.clock = 5376;
    g.lesson_number = (g.lesson_number + 1) & 63;
    id = *ORIG(0xFE00 + g.lesson_number);
    if (id >= 243 && g.mode) {
        /* three playtimes of eight are special */
        r = (chance() & 7) + 238;
        if (r >= 243)
            id = r;
    }
    if (id < 254)
        sound(SOUND_BELL);
    for (i = 0; i != 4; ++i)
        g.signals[i] = 0;
    g.year_asked = 0;
    g.lesson = *ORIG(0xAC00 + id);
    show_lesson();
    for (i = 0; i != ERIC; ++i)
        lists_set(people + i, id);
}

void *rules_new(uint8_t demo)
{
    uint8_t i, n, *b;
    uint16_t hiscore = g.hiscore;
    uint8_t lesson = (g.lesson_number & 48) + 15;
    person_t *p = people;

    flash_off();
    b = (uint8_t *)&g;
    for (n = sizeof g; n; --n)
        *b++ = 0;
    g.moved = 255;
    g.timer = 17;
    g.lesson_number = lesson;
    g.clock = 1;
    if (!demo)
        mode_next();
    g.hiscore = hiscore;
    for (i = 0; i != PEOPLE; ++i, ++p) {
        b = (uint8_t *)p;
        for (n = sizeof(person_t); n; --n)
            *b++ = 0;
        p->state = *ORIG(0xDB00 + i);
        p->y = FLOOR_BOTTOM;
        p->x = *ORIG(0xDC00 + i);
        p->flags = *ORIG(0xDD00 + i);
        p->always = NOTHING;
    }
    return 0;
}

/* Returns 0, 1 when the game is over, or 2 when a key ends the demo. */
void *rules_pass(void)
{
    uint8_t key, sx;

    if (!--g.clock)
        lesson_next();
    people_move();
    if (g.over)
        return (void *)1;
    if (eric_do() || --g.timer)
        return 0;
    if (g.stride) {
        eric_stride();
        sound(SOUND_WALK);
        sx = people[ERIC].x - g.left;
        if (people[ERIC].state & FACES_RIGHT) {
            if (g.left != 64 && sx == 22)
                show_scroll(0);
        } else if (g.left && sx == 9)
            show_scroll(1);
        return 0;
    }
    g.timer = 9;
    if (!g.mode) {
        g.score = g.lines = 0;
        if (key_get())
            return (void *)2;
        key = demo_key();
    } else
        key = key_get();
    if (!key)
        return 0;
    if (g.status & STATUS_WRITES)
        eric_write(key);
    else if (key >= 32)
        eric_key(key);
    return 0;
}
