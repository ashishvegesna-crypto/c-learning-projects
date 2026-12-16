/*
 * Tests for the Game of Life rules.
 *
 * Instead of copying the game logic, this file #includes life.c, so it
 * tests the very same step(), place_pattern() and count_alive() that the
 * game uses. The only trick: life.c has its own main(), so we rename it
 * to game_main() before including it, and write our own main() below.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_life.c -o test_life
 *     ./test_life          (Windows PowerShell: .\test_life.exe)
 * It prints one line per check and exits with 0 if everything passed.
 */

#define main game_main
#include "life.c"
#undef main

int checks = 0;
int failures = 0;

/* Count one check, and say so if it fails. */
void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failures++;
        printf("  FAIL: %s\n", what);
    }
}

/* Copy the current world into a saved array, to compare later. */
void save_world_copy(int copy[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            copy[r][c] = grid[r][c];
        }
    }
}

/* 1 if the world is the same as the saved copy, else 0. */
int same_as(int copy[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (grid[r][c] != copy[r][c]) {
                return 0;
            }
        }
    }
    return 1;
}

/* A block is 4 cells in a square. It never changes. */
void test_block(void)
{
    int before[ROWS][COLS];
    clear_grid();
    place_pattern(BLOCK, PATTERN_ROWS(BLOCK), 10, 10);
    save_world_copy(before);

    int changed = step();
    check(changed == 0, "block: step() should say nothing changed");
    check(same_as(before), "block: the world should stay the same");
    check(count_alive() == 4, "block: 4 cells should stay alive");
    printf("block: done\n");
}

/* A blinker is 3 cells in a line. It flips every generation. */
void test_blinker(void)
{
    int start[ROWS][COLS];
    clear_grid();
    place_pattern(BLINKER, PATTERN_ROWS(BLINKER), 10, 10);
    save_world_copy(start);

    int changed = step();
    check(changed == 1, "blinker: step() should say something changed");
    check(!same_as(start), "blinker: generation 1 should look different");
    check(count_alive() == 3, "blinker: 3 cells should be alive");
    step();
    check(same_as(start), "blinker: generation 2 should match the start");
    printf("blinker: done\n");
}

/* A glider moves 1 cell down and 1 cell right every 4 generations. */
void test_glider(void)
{
    int expected[ROWS][COLS];

    /* Build the picture we expect: the same glider, one step down-right. */
    clear_grid();
    place_pattern(GLIDER, PATTERN_ROWS(GLIDER), 11, 11);
    save_world_copy(expected);

    clear_grid();
    place_pattern(GLIDER, PATTERN_ROWS(GLIDER), 10, 10);
    for (int i = 0; i < 4; i++) {
        step();
    }
    check(same_as(expected), "glider: after 4 generations it should be 1 down and 1 right");
    check(count_alive() == 5, "glider: it should always have 5 cells");
    printf("glider: done\n");
}

/* With joined edges, a blinker across the left and right edges still
 * works: it turns into a vertical line in column 0.                  */
void test_wrap(void)
{
    wrap_edges = 1;
    clear_grid();
    grid[10][COLS - 1] = 1;
    grid[10][0] = 1;
    grid[10][1] = 1;
    step();
    check(grid[9][0] && grid[10][0] && grid[11][0], "wrap: should become a vertical line in column 0");
    check(count_alive() == 3, "wrap: 3 cells should be alive");
    wrap_edges = 0;                 /* put the setting back */
    printf("joined edges: done\n");
}

/* A lonely cell has no neighbours, so it dies (rule 3). */
void test_lonely_cell(void)
{
    clear_grid();
    grid[5][5] = 1;
    step();
    check(count_alive() == 0, "a single cell should die");
    printf("lonely cell: done\n");
}

int main(void)
{
    test_block();
    test_blinker();
    test_glider();
    test_wrap();
    test_lonely_cell();

    printf("\n%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
