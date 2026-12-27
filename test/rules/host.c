/* The rules on the computer, beside a log of the original. host TAPE LOG DEMO */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"
#include "rules/routines.h"

uint8_t orig_memory[65536];
static FILE *log_file;
static char line[8192];
static int ahead, pass;

static int cells(void);

static void next_line(void)
{
    do
        if (!fgets(line, sizeof line, log_file)) {
            printf("the log ends at pass %d\n", pass);
            exit(0);
        }
    while (*line == 'T');
    ahead = 1;
}

static int input(char kind)
{
    int v;

    if (!ahead)
        next_line();
    if (*line != kind)
        return -1;
    v = atoi(line + 2);
    ahead = 0;
    return v;
}

static int need(char kind)
{
    int v = input(kind);

    if (v < 0) {
        printf("pass %d: the rules want %c, the original has %.12s\n", pass, kind, line);
        exit(1);
    }
    return v;
}

uint8_t chance(void) { return need('R'); }
uint8_t frames_low(void) { return need('F'); }
uint8_t key_get(void)
{
    int v = input('K');

    return v < 0 || (v < 32 && v != 13) || v > 127 ? 0 : v;
}
static int walks, others;
void show_scroll(uint8_t right) { others += 100; g.left += right ? -8 : 8; }
void show_shield(uint8_t y, uint8_t x) {}
void show_flash_off(void) {}
void show_chalk(uint8_t b, uint8_t p, uint8_t c) {}
void show_wipe(uint8_t b, uint8_t c) {}
void show_bubble(void) {}
void show_bubble_letter(uint8_t c) {}
void show_bubble_off(void) {}
void show_lines(uint8_t w, uint8_t n, uint8_t t, uint8_t y, uint8_t x) {}
void show_letter(uint8_t c, uint8_t y, uint8_t x) {}
void show_number(uint8_t n) {}
void show_lesson(void) {}
void show_text(uint16_t t) {}
void sound(uint8_t n) { if (n == SOUND_WALK) ++walks; else ++others; }

static int hexbyte(const char *p)
{
    int v;

    sscanf(p, "%2x", &v);
    return v;
}

static int bad;
static void same(const char *name, int n, int ours, int original)
{
    if (ours == original)
        return;
    printf("pass %d: %s", pass, name);
    if (n >= 0)
        printf(" of %d", n);
    printf(" is %d, the original has %d\n", ours, original);
    bad = 1;
}

static void compare(void)
{
    static const struct { const char *name; int at; void *ours; int size; } state[] = {
        { "left", 0, &g.left, 1 }, { "lip_x", 100, &g.lip_x, 1 }, { "lip_y", 101, &g.lip_y, 1 },
        { "battle", 154, &g.battle, 1 }, { "year", 155, g.year, 4 }, { "code", 159, g.code, 4 },
        { "letters", 163, g.letters, 4 }, { "text 0", 168, g.boards[0].text, 5 }, { "text 1", 174, g.boards[1].text, 5 },
        { "text 2", 180, g.boards[2].text, 5 }, { "stand_delay", 193, &g.stand_delay, 1 }, { "score", 196, &g.score, 2 },
        { "lines", 198, &g.lines, 2 }, { "signals", 200, g.signals, 4 }, { "year_asked", 218, &g.year_asked, 1 },
        { "timer", 232, &g.timer, 1 }, { "stride", 233, &g.stride, 1 }, { "mode", 234, &g.mode, 1 },
        { "shields", 235, &g.shields, 1 }, { "board 0", 236, &g.boards[0], 2 }, { "board 1", 238, &g.boards[1], 2 },
        { "board 2", 240, &g.boards[2], 2 }, { "lines_delay", 242, &g.lines_delay, 1 }, { "lines_teacher", 243, 0, 1 },
        { "lesson", 244, &g.lesson, 1 }, { "down_delay", 245, &g.down_delay, 1 }, { "action", 246, &g.action, 1 },
        { "clock", 247, &g.clock, 2 }, { "lesson_number", 249, &g.lesson_number, 1 }, { "status", 251, &g.status, 1 },
        { "key", 252, &g.key, 1 },
    };
    static const char *names[30] = { "state", "y", "x", "command", "command", "to_y", "to_x", "walks", "repeat", "task", "task",
        "arg", "arg2", "sub", "sub", "busy", "busy", "count", "before", 0, 0, "list", "list", "list_start", "list_start", 0,
        "flags", "pace", "always", "always" };
    char *p = strchr(line + 2, ' ') + 1;
    int n, i, b[30], k;
    unsigned s;

    for (n = 0; n != PEOPLE; ++n, p += 60) {
        const uint8_t *o = (const uint8_t *)&people[n];
        for (i = 0; i != 30; ++i)
            b[i] = hexbyte(p + 2 * i);
        for (i = 0; i != 30; ++i) {
            if (!names[i])
                continue;
            /* a shield under ERIC's hand writes this byte, and nothing reads it */
            if (n == ERIC && i == 17)
                continue;
            /* the low byte says nothing when the high byte is 0 */
            if (n != ERIC && (i == 3 || i == 9 || i == 13 || i == 15) && !b[i + 1] && !o[i + 1])
                continue;
            same(names[i], n, o[i], b[i]);
        }
    }
    ++p;
    for (s = 0; s != sizeof state / sizeof *state; ++s)
        for (k = 0; k != state[s].size; ++k)
            if (state[s].ours)
                same(state[s].name, -1, ((uint8_t *)state[s].ours)[k], hexbyte(p + 2 * (state[s].at + k)));
}

static int cells(void)
{
    int n = 0, i, b;

    for (i = 0; i != 88; ++i)
        for (b = dirty[i]; b; b &= b - 1)
            ++n;
    memset(dirty, 0, sizeof dirty);
    return n;
}

/* The tiles of people in a cell list: what the original puts together. */
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"), *costs = argc > 4 ? fopen(argv[4], "w") : 0;
    int demo = atoi(argv[3]), a, v;

    fseek(f, 7010, SEEK_SET);
    fread(orig_memory + 0x6000, 1, 40960, f);
    fclose(f);
    log_file = fopen(argv[2], "r");
    memcpy(tables.regions, orig_memory + 30608, 28);
    memcpy(tables.places, orig_memory + 27082, 8);
    memcpy(tables.questions, orig_memory + 31256, 26);
    memcpy(tables.keys, orig_memory + 26624, 160);
    g.lesson_number = orig_memory[32761];
    rules_new(demo);
    g.left = 32;
    for (;;) {
        ++pass;
        walks = others = 0;
        if (!ahead)
            next_line();
        while (*line == 'W') {
            sscanf(line + 2, "%d %d", &a, &v);
            if (a == 32512) g.left = v;
            else if (a >= 38912 && a < 44290 && (a & 255) >= 96 && (a & 255) < 126)
                ((uint8_t *)&people[(a >> 8) - 152])[(a & 255) - 96] = v;
            else if (a >= 65024 && a < 65088) orig_memory[a] = v;       /* the timetable */
            else if (a == 32708) g.score = v;
            else if (a == 32711) g.lines = (g.lines & 255) | v << 8;
            else if (a == 32746) g.mode = v;
            else if (a == 32747) g.shields = v;
            else if (a == 32760) g.clock = (((g.clock - 1) & 255) | v << 8) + 1;    /* after the count of this pass */
            else if (a == 32761) g.lesson_number = v;
            else if (a == 32763) g.status = v;
            else if (a == 32749 || a == 32751 || a == 32753) g.boards[(a - 32749) / 2].writer = v;
            else if (a >= 32667 && a < 32671) g.year[a - 32667] = v;
            else if (a >= 32680 && a < 32696) g.boards[(a - 32680) / 6].text[(a - 32680) % 6] = v;
            else if (a >= 32671 && a < 32675) g.code[a - 32671] = v;
            else { printf("poke %d is not in host.c\n", a); return 1; }
            next_line();
        }
        a = (int)(long)rules_pass();
        if (a) {
            printf("pass %d: the rules end with %d\n", pass, a);
            return 0;
        }
        if (costs)
            {
            int p = drawn_people();
            fprintf(costs, "%d %d %d %d %d\n", pass, cells(), walks, others, p);
        }
        else
            cells();
        if (!ahead)
            next_line();
        if (*line != 'P') {
            printf("pass %d: the original has %.12s more\n", pass, line);
            return 1;
        }
        compare();
        if (bad)
            return 1;
        ahead = 0;
    }
}
