/* Day 12: one-dimensional cellular automata, with a whole row in one number
 *
 * The Game of Life (in the game-of-life folder) has a 2D world. This is
 * its simpler cousin: a single row of 64 cells, each alive (#) or dead,
 * and every generation is printed under the one before, so time goes
 * down the screen.
 *
 * A cell's next state depends on 3 cells: its left neighbour, itself and
 * its right neighbour. That is 3 bits, so there are 8 patterns, from
 * 111 (= 7) down to 000 (= 0). A RULE says for each pattern whether the
 * cell is alive next time, so a rule is 8 bits: a number from 0 to 255.
 * For Rule 30 = 00011110 in binary:
 *
 *     pattern:   111  110  101  100  011  010  001  000
 *     next:       0    0    0    1    1    1    1    0
 *
 * so the new cell is just bit number `pattern` of the rule:
 * (rule >> pattern) & 1. Some rules worth trying:
 *
 *     30   chaos from one cell; its middle column looks so random that
 *          it has been used to make random numbers
 *     90   the Sierpinski triangle: each cell is left XOR right
 *     110  patterns that move and crash into each other; it can work
 *          as a whole computer, given a long enough row
 *     184  traffic: a car (#) moves right if the space in front is free
 *
 * The 64 cells of a row are the 64 bits of one uint64_t, with bit 63 on
 * the left. The ends are joined, so the left neighbour of the leftmost
 * cell is the rightmost cell. Because a row is one number, comparing
 * two rows is one ==, so the program keeps every row and notices when a
 * row comes back: from then on the pattern repeats for ever. Rule 90
 * from one cell even dies out completely at generation 32, because 64
 * is a power of 2 and the two sides of the triangle meet and cancel.
 *
 * Shows: a uint64_t used as 64 flags, shifting and masking to read and
 *        set one bit, a number read as a table of bits, and storing
 *        every generation in an array to find a loop.
 */

#include <stdio.h>
#include <stdlib.h>   /* rand, srand, strtol */
#include <string.h>   /* strchr, strcspn, strspn */
#include <stdint.h>   /* uint64_t */
#include <time.h>     /* time */

#define CELLS 64
#define MAX_GENERATIONS 200
#define MIDDLE 32         /* the bit printed in the middle of the row */

/* Is cell i alive? Cell i is bit i, and i can go one past either end,
 * because the ends are joined. */
int alive(uint64_t row, int i)
{
    i = (i + CELLS) % CELLS;
    return (int)((row >> i) & 1);
}

uint64_t next_row(uint64_t row, int rule)
{
    uint64_t next = 0;
    for (int i = 0; i < CELLS; i++) {
        /* Bit 63 is on the left, so the left neighbour is bit i + 1. */
        int pattern = alive(row, i + 1) << 2 | alive(row, i) << 1 | alive(row, i - 1);
        if ((rule >> pattern) & 1) {
            next |= (uint64_t)1 << i;
        }
    }
    return next;
}

int count_alive(uint64_t row)
{
    int count = 0;
    while (row != 0) {
        row &= row - 1;   /* this clears the lowest bit that is set */
        count++;
    }
    return count;
}

void print_row(int generation, uint64_t row)
{
    printf("%4d |", generation);
    for (int i = CELLS - 1; i >= 0; i--) {
        putchar(alive(row, i) ? '#' : ' ');
    }
    printf("|\n");
}

/* Show the rule as its table of 8 patterns. */
void print_rule(int rule)
{
    printf("\nRule %d is ", rule);
    for (int bit = 7; bit >= 0; bit--) {
        putchar((rule >> bit) & 1 ? '1' : '0');
    }
    printf(" in binary. For each left, middle and right cell, the new middle is:\n\n  ");
    for (int pattern = 7; pattern >= 0; pattern--) {
        for (int b = 2; b >= 0; b--) {
            putchar((pattern >> b) & 1 ? '#' : '.');
        }
        printf("  ");
    }
    printf("\n  ");
    for (int pattern = 7; pattern >= 0; pattern--) {
        printf(" %c   ", (rule >> pattern) & 1 ? '#' : '.');
    }
    printf("\n\n");
}

/* ---------- input ---------- */

int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

/* Ask for a whole number from min to max, with Enter for the default.
 * Returns -1 when the input has ended. */
long ask_whole(const char *question, long min, long max, long default_value)
{
    char line[100];
    while (1) {
        if (!read_line(question, line, sizeof line)) {
            return -1;
        }
        if (line[strspn(line, " \t")] == '\0') {
            return default_value;
        }
        char *end;
        long v = strtol(line, &end, 10);
        if (end != line && end[strspn(end, " \t")] == '\0' && v >= min && v <= max) {
            return v;
        }
        printf("  Please type a whole number from %ld to %ld, or press Enter for %ld.\n", min, max,
               default_value);
    }
}

int main(void)
{
    static uint64_t history[MAX_GENERATIONS + 1];

    printf("A row of %d cells, one generation under the other (the ends are joined).\n", CELLS);
    while (1) {
        printf("\nRules to try: 30 (chaos), 90 (Sierpinski triangle), 110 (moving patterns),\n");
        printf("184 (traffic), or any rule from 0 to 255.\n");
        long rule = ask_whole("Rule (Enter for 30): ", 0, 255, 30);
        if (rule < 0) {
            break;
        }
        long generations = ask_whole("Generations (1 to 200, Enter for 32): ", 1, MAX_GENERATIONS, 32);
        if (generations < 0) {
            break;
        }
        long start = ask_whole("Start with 1 for one cell in the middle, 2 for random cells (Enter for 1): ",
                               1, 2, 1);
        if (start < 0) {
            break;
        }
        uint64_t row = (uint64_t)1 << MIDDLE;
        if (start == 2) {
            long seed = ask_whole("Seed number (Enter or 0 for a new one each time): ", 0, 1000000000, 0);
            if (seed < 0) {
                break;
            }
            if (seed == 0) {
                seed = (long)(time(NULL) % 1000000000) + 1;
            }
            srand((unsigned)seed);
            row = 0;
            for (int i = 0; i < CELLS; i++) {
                if (rand() % 2) {
                    row |= (uint64_t)1 << i;
                }
            }
            printf("  (seed %ld)\n", seed);
        }

        print_rule((int)rule);
        int loop_start = -1, loop_end = -1;
        char middle[MAX_GENERATIONS + 2];
        for (int g = 0; g <= generations; g++) {
            if (g > 0) {
                row = next_row(row, (int)rule);
            }
            history[g] = row;
            middle[g] = alive(row, MIDDLE) ? '1' : '0';
            print_row(g, row);
            for (int earlier = 0; earlier < g && loop_start < 0; earlier++) {
                if (history[earlier] == row) {
                    loop_start = earlier;
                    loop_end = g;
                }
            }
        }
        middle[generations + 1] = '\0';

        printf("\nLiving cells at the end: %d of %d.\n", count_alive(row), CELLS);
        if (loop_start >= 0) {
            int period = loop_end - loop_start;
            printf("Generation %d is the same as generation %d, so from there it repeats\n",
                   loop_end, loop_start);
            if (period == 1) {
                printf("for ever without changing%s.\n", history[loop_start] == 0 ? " (every cell is dead)" : "");
            } else {
                printf("every %d generations for ever.\n", period);
            }
        } else {
            printf("No generation came back in these %ld steps.\n", generations);
        }
        printf("The middle column, read from the top: %s\n", middle);

        if (ask_whole("\nAnother rule? 1 for yes (Enter means no): ", 0, 1, 0) != 1) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
