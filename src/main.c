/* The start, the clock, and what the rules call in main memory. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "file/file.h"
#include "game.h"

uint16_t frame_time = 256;
uint8_t clock50;
uint8_t arg[5];

static volatile uint8_t frames;
static uint8_t frames_seen;
static uint8_t vectors[32 + 31];
static uint8_t demo;

#define RULES SP_BANK16(BANK_RULES)
#define VIEW  SP_BANK16(BANK_VIEW)

static void frame_interrupt(void)
{
    ++frames;
    send_frame();
    keys_scan();
    sound_frame();
}

/* Shows what the view has made. Returns the units since the last picture. */
static uint16_t frame_next(void)
{
    uint8_t n;

    ready = 1;
    while (ready || frames == frames_seen)      /* never two at once: columns would be lost */
        intrinsic_halt();
    n = frames - frames_seen;
    frames_seen += n;
    if (n > 4)
        n = 4;
    return frame_time * n;
}

/* --- the time of a pass -------------------------------------------------- *
 *
 * The original waits for the interrupt after a pass that is shorter than a
 * frame. After a longer one it goes on at once. */
#define PASS_BASE   6446U       /* T-states: test/rules/time.py */
#define PASS_CELL   3265U       /* for each cell that it draws again */
#define PASS_PERSON 888U        /* and for each person that a cell has a part of */

uint32_t phase;                 /* T-states since the original's last interrupt */
static uint16_t over;           /* units that the last picture was too long */

/* The original's frames in t T-states more. */
static uint8_t frames_of(uint32_t t)
{
    uint8_t n = 0;

    phase += t;
    if (phase < FRAME_T) {
        phase = 0;
        return 1;
    }
    while (phase >= FRAME_T && n != 255) {
        phase -= FRAME_T;
        ++n;
    }
    return n;
}

/* Pictures for n of the original's frames. */
static void pictures(uint8_t n)
{
    uint32_t total = (uint32_t)n << 8, at = over;

    while (at < total) {
        sp_far16_u8(view_frame, (uint8_t)((at << 4) / total), VIEW);
        at += frame_next();
    }
    over = (uint16_t)(at - total);
    clock50 += n;
}

static uint8_t cells(void)
{
    uint8_t n = 0, i, b, *d = dirty;

    for (i = 84; i; --i, ++d)
        if (*d) {
            for (b = *d; b; b &= b - 1)
                ++n;
            *d = 0;
        }
    return n;
}

void wait_time(uint32_t t)
{
    uint16_t n = (uint16_t)(t / (FRAME_T / 256) >> 8) + 1;

    while (n--)
        pictures(1);
}

/* --- what the rules ask for ---------------------------------------------- */

uint8_t chance(void)
{
    static uint16_t seed = 0xACE1;
    uint8_t bit = (uint8_t)seed & 1;

    seed >>= 1;
    if (bit)
        seed ^= 0xB400;
    return (uint8_t)seed ^ frames ^ ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
}

uint8_t frames_low(void)
{
    return clock50;
}

#define SCROLL_TIME 7248        /* units for 8 cells: 1979000 T-states */

void show_scroll(uint8_t right)
{
    uint16_t at = 0;
    uint8_t to, done = 0;

    while (done != 64) {
        at += frame_time;
        to = at >= SCROLL_TIME ? 64 : (uint8_t)(((uint32_t)at << 6) / SCROLL_TIME);
        arg[0] = right;
        arg[1] = to - done;
        done = to;
        sp_far16(view_scroll, VIEW);
        frame_next();
    }
    g.left += right ? -8 : 8;
}

void show_shield(uint8_t y, uint8_t x)
{
    arg[0] = y;
    arg[1] = x;
    sp_far16(view_shield, VIEW);
}

void show_flash_off(void)
{
    sp_far16(view_flash_off, VIEW);
}

void show_chalk(uint8_t board, uint8_t position, uint8_t letter)
{
    arg[0] = board;
    arg[1] = position;
    arg[2] = letter;
    sp_far16(view_chalk, VIEW);
}

void show_wipe(uint8_t board, uint8_t column)
{
    arg[0] = board;
    arg[1] = column;
    sp_far16(view_wipe, VIEW);
}

void show_bubble(void)
{
    sp_far16(view_bubble, VIEW);
}

void show_bubble_letter(uint8_t letter)
{
    arg[0] = letter;
    sp_far16(view_bubble_letter, VIEW);
}

void show_bubble_off(void)
{
    sp_far16(view_bubble_off, VIEW);
}

/* A sound, and a still picture for its time. */
static void sound_wait(uint8_t which)
{
    uint32_t before = sound_time;

    sound_time = 0;
    sound(which);
    wait_time(sound_time);
    sound_time = before;
}

/* The original takes this long to put a line of letters in its bubble. */
#define TEXT_TIME 200000UL

void show_lines(uint8_t who, uint8_t tens, uint8_t text, uint8_t y, uint8_t x)
{
    arg[0] = who;
    arg[1] = tens;
    arg[2] = text;
    arg[3] = y;
    arg[4] = x;
    wait_time(TEXT_TIME);
    sp_far16(view_lines, VIEW);
    sound_wait(SOUND_LINES_1);
    wait_time(2 * TEXT_TIME);
    sp_far16(view_reprimand, VIEW);
    sound_wait(SOUND_LINES_2);
    sp_far16(view_lines_off, VIEW);
}

void show_letter(uint8_t letter, uint8_t y, uint8_t x)
{
    arg[0] = letter;
    arg[3] = y;
    arg[4] = x;
    wait_time(2 * TEXT_TIME);
    sp_far16(view_letter, VIEW);
    sound_wait(SOUND_LINES_2);
    sp_far16(view_lines_off, VIEW);
}

void show_number(uint8_t which)
{
    arg[0] = which;
    sp_far16(view_number, VIEW);
}

void show_lesson(void)
{
    sp_far16(view_lesson, VIEW);
}

void show_text(uint16_t text)
{
    arg[0] = (uint8_t)text;
    arg[1] = (uint8_t)(text >> 8);
    sp_far16(view_text, VIEW);
}

/* --- a game -------------------------------------------------------------- */

/* Returns what rules_pass returned: 1 the end, 2 a key in the demo. */
static uint8_t game(void)
{
    uint8_t r, i;

    keys_forget();
    sound_time = 0;
    sp_far16_u8(rules_new, demo, RULES);
    if (sound_time)
        wait_time(sound_time);
    sound_time = 0;
    sp_far16(view_game, VIEW);
    if (g.hiscore)
        show_number(NUMBER_HISCORE);
    for (i = 4; i; --i)
        show_scroll(0);
    cells();
    phase = 0;
    over = 0;
    for (;;) {
        r = (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)rules_pass, RULES);
        if (r)
            break;
        sp_far16(view_pass, VIEW);
        i = drawn_people();
        i = frames_of(PASS_BASE + (uint32_t)PASS_PERSON * i + (uint32_t)PASS_CELL * cells() + sound_time);
        sound_time = 0;
        pictures(i);
    }
    sp_far16((sp_far16_fn_t)speech_end, RULES);
    if (r == 1 && g.score > g.hiscore)
        g.hiscore = g.score;
    return r;
}

/* A table of the original below 0x8000. */
static void table_get(void *to, uint16_t from, uint8_t n)
{
    uint8_t *p = to;

    for (; n; --n, ++from)
        *p++ = sp_peek(from & 0x1FFF, PAGE_ORIG);
}

/* The game's own data from the NEX, by pages. */
static void own_read(uint8_t page, uint16_t size)
{
    uint16_t n;

    for (; size; size -= n, ++page) {
        n = size > 8192 ? 8192 : size;
        sp_mmu_slot_map(3, page);
        sp_nex_data_read((void *)0x6000, n);
    }
}

static void load(void)
{
    uint8_t i, old = sp_mmu_slot_get(3);

    load_group(GROUP_GAME);
    load_palette(SET_SKOOL, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    /* kept here until the loading screen has gone (front.c) */
    load_palette(SET_STAGE, RPC_SELECT_SPRITES_PALETTE_1);
    sp_nex_data_seek(0UL - SIZE_OWN);
    for (i = 0; i != 3; ++i)
        own_read(PAGE_SKOOL + 6 * i, SIZE_SKOOL);
    own_read(PAGE_PANEL, SIZE_PANEL);
    own_read(PAGE_CAST, SIZE_CAST);
    own_read(PAGE_STAGE, SIZE_STAGE);
    sp_mmu_slot_map(3, old);
    table_get(tables.regions, 30608, 28);
    table_get(tables.places, 27082, 8);
    table_get(tables.questions, 31256, 26);
    table_get(tables.keys, 26624, 160);
    table_get(tables.tunes, 32263, 206);
    table_get(tables.edges, 30115, 17);
    table_get(tables.controls, 26836, 44);
    table_get(&g.lesson_number, 32761, 1);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load();

    /* From here on the original is in MMU0 to MMU3, and no file is read. */
    ZXN_NEXTREGA(REG_MMU0, PAGE_ORIG + 1);
    ZXN_NEXTREGA(REG_MMU1, PAGE_ORIG + 2);
    ZXN_NEXTREGA(REG_MMU2, PAGE_ORIG + 3);
    ZXN_NEXTREGA(REG_MMU3, PAGE_ORIG + 4);
    sp_far16(view_load, VIEW);
    sound_start();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & ~31), frame_interrupt);
    sound_time = 0;
    sound(TUNE_THEME);
    wait_time(sound_time);
    for (;;) {
        demo = 1;
        if (game() == 2) {
            sp_far16(front_names, VIEW);
            demo = 0;
            game();
        }
    }
}
