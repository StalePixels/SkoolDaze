/* The beeper of the original, on the DAC.
 *
 * The original stops for each sound. Here the sound goes in a queue, and its
 * length goes to the length of the pass (sound_time). The interrupt works out
 * when the speaker changes and makes a level of that for each video line. The
 * copper writes one level to the DAC on each line, so the DMA and the CPU stay
 * free. The copper also sets the scroll of Layer 2 to 0 for the panel.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "irq/irq.h"
#include "game.h"

#define DAC_REG    0x2D         /* DACs A and D */
#define LINE_T     224          /* T-states of a 48K Spectrum in a line */
#define SLOW_T     147          /* what is left of them for a program in slow memory */
#define LINES_MAX  320
#define AHEAD      8            /* lines from the beam to the first new level */

/* `count` changes of the speaker. The time between two is `period`, or for a
 * sweep 13 x pitch + 50, and `step` changes the pitch each time.
 *
 * The bell, the lines and the tunes have their loops below 0x8000, in the slow
 * memory of the Spectrum. While the beam draws the 192 lines of the screen, the
 * loop gets only 2 of 3 T-states. That makes the tone rough, and the sound a
 * quarter longer. */
typedef struct {
    uint16_t count;
    uint16_t period;            /* 0: a sweep */
    uint8_t pitch;
    int8_t step;
    uint8_t slow;               /* 1: the loop is in slow memory */
} wave_t;

#define QUEUE 64                /* a power of 2 */

static wave_t queue[QUEUE];
static volatile uint8_t queue_in, queue_out;
uint32_t sound_time;

static const uint8_t *tune;     /* the notes that follow the queue */
static uint8_t tune_part;       /* 0: the theme. 3, 2, 1: the parts of the other */

static wave_t now;
static uint8_t level;
static uint16_t edge;           /* T-states to the next change */
static uint8_t idle = 1;        /* nothing plays */
static uint8_t silent = 2;      /* frames of silence that the copper has: 2 is enough */

/* The copper's list: for each line a wait, and a move to the DAC with the
 * level in the last of its 4 bytes. It is in PAGE_UNDER from 0x1800, in MMU1. */
#define LIST ((uint8_t *)0x3800)
static uint8_t made[LINES_MAX];
static uint16_t lines, screen_lines;
static uint8_t whole = 0x80;    /* the level of a line in which nothing changes */

static uint16_t line_now(void)
{
    uint8_t high, low;

    /* the two bytes can change between two reads */
    do {
        high = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H);
        low = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
    } while (high != ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H));
    return (uint16_t)(high & 1) << 8 | low;
}

/* --- tunes: tables.tunes is the original from 32263 ---------------------- */

#define NOTES_THEME  90         /* 32353 */
#define NOTES_FIRST  171        /* 32434, played twice */
#define NOTES_SECOND 183        /* 32446 */
#define PAUSE_NOTE   61500U     /* T-states before a note */
#define PAUSE_PART   61500U     /* four of them after a first part */

static uint8_t pauses, pause_done;

/* The wave of a note. Returns 0 at the end of the tune. */
static uint8_t note_wave(const uint8_t *p, wave_t *w)
{
    const uint8_t *t;
    uint8_t n = *p, k;
    uint16_t c = 0;

    if (!n)
        return 0;
    t = tables.tunes + ((n >> 1 & 7) << 1);
    k = n >> 4;
    do
        c += *t;
    while (--k & 15);
    w->count = c >> 1;
    w->pitch = 0;
    w->step = 0;
    w->slow = 1;
    w->period = 13 * (uint16_t)t[1] + 51;
    return 1;
}

/* The next part of a tune. Returns 0 when there is nothing. */
static uint8_t tune_next(void)
{
    if (!tune)
        return 0;
    if (pauses) {
        --pauses;
        now.count = 0;
        edge = PAUSE_PART;
        return 1;
    }
    if (*tune & 1 && !pause_done) {
        pause_done = 1;
        now.count = 0;
        edge = PAUSE_NOTE;
        return 1;
    }
    pause_done = 0;
    if (note_wave(tune, &now)) {
        ++tune;
        edge = now.period;
        return 1;
    }
    tune = 0;
    if (tune_part > 1) {
        --tune_part;
        tune = tables.tunes + (tune_part == 2 ? NOTES_FIRST : NOTES_SECOND);
        pauses = 4;
        return tune_next();
    }
    return 0;
}

static uint32_t notes_time(uint8_t at)
{
    static wave_t w;
    uint32_t t = 0;
    const uint8_t *p;

    for (p = tables.tunes + at; note_wave(p, &w); ++p) {
        t += (uint32_t)w.count * w.period;
        if (*p & 1)
            t += PAUSE_NOTE;
    }
    return t;
}

/* --- the interrupt ------------------------------------------------------- */

static void next_edge(void)
{
    if (now.count) {
        level ^= 1;
        --now.count;
        if (now.period)
            edge = now.period;
        else {
            edge = now.pitch ? 13 * (uint16_t)now.pitch + 50 : 3378;
            now.pitch += now.step;
        }
        return;
    }
    if (queue_out != queue_in) {
        now = queue[queue_out & (QUEUE - 1)];
        ++queue_out;
        edge = 1;
        return;
    }
    if (tune_next())
        return;
    level = 0;
    idle = 1;
    edge = 0x7FFF;              /* 32767 T-states: half a frame. It comes back here */
}

static uint8_t *make_to;
static uint16_t make_count;
static uint8_t make_room;       /* T-states in a line: LINE_T or SLOW_T */

/* A line in which the speaker changes. */
static uint8_t line_split(void)
{
    uint8_t room = make_room, on = 0;

    while (edge <= room) {
        if (level)
            on += (uint8_t)edge;
        room -= (uint8_t)edge;
        next_edge();
    }
    edge -= room;
    if (level)
        on += room;
    whole = level ? 0x80 + LINE_T / 2 : 0x80;
    on >>= 1;
    if (make_room != LINE_T)
        on += on >> 1;
    return 0x80 + on;           /* 0x80 is silence */
}

/* The levels of make_count lines, to make_to. */
static void levels_make(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,(_make_count)
    ld de,(_make_to)
    ld hl,(_edge)
levels_line:
    ld a,(_make_room)
    inc h
    dec h
    jr nz,levels_whole
    cp l
    jr nc,levels_split
levels_whole:
    neg
    add a,l
    ld l,a
    jr c,levels_store
    dec h
levels_store:
    ld a,(_whole)
levels_next:
    ld (de),a
    inc de
    dec bc
    ld a,b
    or c
    jr nz,levels_line
    ld (_edge),hl
    ld (_make_to),de
    ret
levels_split:
    ld (_edge),hl
    push bc
    push de
    call _line_split
    ld a,l
    pop de
    pop bc
    ld hl,(_edge)
    jr levels_next
__endasm;
}
/* The same in C:
static void levels_make(void)
{
    for (; make_count; --make_count, ++make_to)
        if (edge > make_room) {
            edge -= make_room;
            *make_to = whole;
        } else
            *make_to = line_split();
}
 */

static uint8_t *send_to;
static uint16_t send_count;

/* Puts send_count levels from `from` in the list at send_to, and sends these
 * lines of it to the copper, from the place that is set. */
static void levels_send(const uint8_t *from) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)from;
__asm
    ld bc,0x243B
    ld a,0x60                 ; the copper data, with a step after each byte
    out (c),a
    inc b
    ld de,(_send_count)
    ld a,d
    or e
    ret z
    push de
    ld de,(_send_to)
    ex (sp),hl                ; hl: the count, then the source on the stack
    ex de,hl                  ; de: the count, hl: the list
levels_out:
    ex (sp),hl
    ld a,(hl)
    inc hl
    ex (sp),hl
    outinb
    outinb
    outinb
    ld (hl),a
    outinb
    dec de
    ld a,d
    or e
    jr nz,levels_out
    pop hl
    ret
__endasm;
}
/* The same in C:
static void levels_send(const uint8_t *from)
{
    uint16_t n;
    uint8_t i;

    for (n = send_count; n; --n) {
        send_to[3] = *from++;
        for (i = 4; i; --i)
            ZXN_NEXTREGA(REG_COPPER_DATA, *send_to++);
    }
}
 */

static void send_from(uint16_t line, uint16_t n, const uint8_t *from)
{
    uint16_t at = line << 2;

    ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(at >> 8));
    ZXN_NEXTREGA(REG_COPPER_CONTROL_L, (uint8_t)at);
    send_to = LIST + at;
    send_count = n;
    levels_send(from);
}

void sound_frame(void)
{
    uint16_t line;
    uint8_t slot1;

    if (idle && (tune || queue_in != queue_out)) {
        idle = 0;
        edge = 1;
        now.slow = queue[queue_out & (QUEUE - 1)].slow;
    }
    if (idle) {
        if (silent == 2)
            return;
        ++silent;
        edge = 0x7FFF;
    } else
        silent = 0;
    make_to = made;
    make_count = lines;
    make_room = LINE_T;
    if (tune || now.slow) {
        make_count = screen_lines;
        make_room = SLOW_T;
        levels_make();
        make_count = lines - screen_lines;
        make_room = LINE_T;
    }
    levels_make();
    line = line_now() + AHEAD;
    if (line >= lines)
        line = 0;
    slot1 = ZXN_READ_REG(REG_MMU1);
    ZXN_NEXTREGA(REG_MMU1, PAGE_UNDER);
    send_from(line, lines - line, made);
    if (line)
        send_from(0, line, made + (lines - line));
    ZXN_NEXTREGA(REG_MMU1, slot1);
}

void sound_start(void)
{
    uint16_t *pair = (uint16_t *)LIST;
    uint16_t n, last = 0;

    sp_scanline_wait(1);
    for (;;) {
        n = line_now();
        if (n < last)
            break;
        last = n;
    }
    lines = last + 1;
    if (lines > LINES_MAX)
        lines = LINES_MAX;
    screen_lines = lines < 290 ? 161 : 192;     /* 192 of 312 */
    frame_time = lines < 290 ? 213 : 256;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREGA(REG_MMU1, PAGE_UNDER);
    for (n = 0; n != lines; ++n, pair += 2) {
        pair[0] = SP_COPPER_WAIT(n, 0);
        pair[1] = SP_COPPER_MOVE(DAC_REG, 0x80);
        /* In the right border above the panel, the scroll goes to 0. The
         * level of that line and of the next one come a little early. */
        if (n == AREA_ROWS)
            pair[0] = SP_COPPER_WAIT(AREA_ROWS - 1, 34);
        else if (n == AREA_ROWS + 1)
            pair[0] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, 0);
    }
    sp_copper_load(0, (uint16_t *)LIST, lines << 1);
    n = SP_COPPER_HALT;
    sp_copper_load(lines << 1, &n, 1);
    ZXN_NEXTREGA(REG_MMU1, PAGE_ORIG + 2);
    edge = 0x7FFF;
    sp_copper_mode(SP_COPPER_FRAME);
}

/* --- the sounds ---------------------------------------------------------- */

void sound_stop(void)
{
    queue_out = queue_in;
    tune = 0;
    now.count = 0;
}

static void add(uint16_t count, uint16_t period, uint8_t pitch, int8_t step, uint8_t slow)
{
    wave_t *w = &queue[queue_in & (QUEUE - 1)];

    if ((uint8_t)(queue_in - queue_out) == QUEUE)
        return;
    w->count = count;
    w->period = period;
    w->pitch = pitch;
    w->step = step;
    w->slow = slow;
    ++queue_in;
}

static uint32_t slow_time(uint32_t t)
{
    return t + (t >> 2) + (t >> 6);
}

static void play(uint16_t count, uint16_t period, uint8_t slow)
{
    uint32_t t = (uint32_t)count * period;

    add(count, period, 0, 0, slow);
    sound_time += slow ? slow_time(t) : t;
}

static void sweep(uint8_t count, int8_t step)
{
    uint8_t n = count, pitch = 0;

    add(count ? count : 256, 0, 0, step, 0);
    do {
        sound_time += pitch ? 13 * (uint16_t)pitch + 50 : 3378;
        pitch += step;
    } while (--n);
}

static void tune_start(uint8_t at, uint8_t part)
{
    pauses = pause_done = 0;
    tune_part = part;
    tune = tables.tunes + at;
}

void sound(uint8_t which)
{
    uint8_t i;

    switch (which) {
    case SOUND_WALK:
    case SOUND_JUMP:
        play(8, 2532, 0);
        break;
    case SOUND_HIT:
        play(16, 2532, 0);
        break;
    case SOUND_SHOT:
        sweep(128, -8);
        break;
    case SOUND_DOWN:
        sweep(0, 1);
        break;
    case SOUND_SHIELD:
        for (i = 16; i; --i)
            sweep(64, -2);
        break;
    case SOUND_BELL:
        play(4600, 1718, 1);
        break;
    case SOUND_LINES_1:
        play(10240, 296, 1);
        break;
    case SOUND_LINES_2:
        play(5120, 686, 1);
        break;
    case TUNE_THEME:
        sound_time += slow_time(notes_time(NOTES_THEME));
        tune_start(NOTES_THEME, 0);
        break;
    case TUNE_SHIELDS:
        sound_time += slow_time(2 * notes_time(NOTES_FIRST) + 8UL * PAUSE_PART + notes_time(NOTES_SECOND));
        tune_start(NOTES_FIRST, 3);
        break;
    }
}
