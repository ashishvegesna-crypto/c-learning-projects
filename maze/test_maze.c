/*
 * Tests for the maze.
 *
 * Like test_life.c and test_library.c, this file #includes maze.c, so it
 * tests the very same functions the program uses. maze.c has its own
 * main(), so we rename it to maze_main() before including it. The tests
 * write their own file, test_maze.txt, and remove it at the end.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_maze.c -o test_maze
 *     ./test_maze          (Windows PowerShell: .\test_maze.exe)
 * It prints one line per group of checks and exits with 0 if everything passed.
 */

#define main maze_main
#include "maze.c"
#undef main

#define TEST_FILE "test_maze.txt"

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

/* Write text to a file, exactly as given (binary mode keeps \r as it is). */
void write_file(const char *name, const char *text)
{
    FILE *f = fopen(name, "wb");
    if (f == NULL) {
        printf("  Could not write %s\n", name);
        exit(1);
    }
    fputs(text, f);
    fclose(f);
}

/* 1 if loading the text fails and the error message contains the word. */
int load_fails(const char *text, const char *word)
{
    Maze m;
    char error[120];
    write_file(TEST_FILE, text);
    if (load_maze(TEST_FILE, &m, error, sizeof error)) {
        return 0;
    }
    return strstr(error, word) != NULL;
}

int count_char(const Maze *m, char ch)
{
    int n = 0;
    for (int r = 0; r < m->rows; r++) {
        for (int c = 0; c < m->cols; c++) {
            n += (m->cell[r][c] == ch);
        }
    }
    return n;
}

void test_loading(void)
{
    Maze m;
    char error[120];

    check(load_maze("example_maze.txt", &m, error, sizeof error), "example_maze.txt should load");
    check(m.rows == 17 && m.cols == 21, "example_maze.txt should be 17 x 21");
    check(m.start_r == 1 && m.start_c == 1, "S should be at row 1, column 1 (counting from 0)");
    check(m.end_r == 15 && m.end_c == 19, "E should be at row 15, column 19 (counting from 0)");
    check(count_open(&m) == 162, "example_maze.txt should have 162 open squares");

    /* Windows line ends, an empty line, and a short row. */
    write_file(TEST_FILE, "#####\r\n#S E#\r\n\r\n###\r\n");
    check(load_maze(TEST_FILE, &m, error, sizeof error), "a file with \\r\\n line ends should load");
    check(m.rows == 3 && m.cols == 5, "the empty line should be skipped");
    check(strcmp(m.cell[2], "#####") == 0, "a short row should be filled with walls");

    check(load_fails("#S #\n", "one S and one E"), "a maze with no E should be refused");
    check(load_fails("#SSE#\n", "one S and one E"), "a maze with two S should be refused");
    check(load_fails("#S.E#\n", "column 3"), "a dot should be refused, naming its column");
    check(load_fails("", "no maze"), "an empty file should be refused");

    char wide[100];
    memset(wide, '#', 80);
    wide[0] = 'S';
    wide[1] = 'E';
    wide[80] = '\0';
    check(load_fails(wide, "longer than"), "a row of 80 characters should be refused");

    char tall[200] = "SE\n";
    for (int i = 0; i < 41; i++) {
        strcat(tall, "#\n");
    }
    check(load_fails(tall, "more than 41 rows"), "42 rows should be refused");

    check(!load_maze("no_such_maze.txt", &m, error, sizeof error), "a missing file should be refused");
    printf("loading: done\n");
}

void test_solving(void)
{
    Maze m;
    char error[120];
    int explored;

    load_maze("example_maze.txt", &m, error, sizeof error);
    int steps = solve_maze(&m, &explored);
    check(steps == 56, "the shortest way through example_maze.txt should be 56 steps");
    check(count_char(&m, PATH) == steps - 1, "there should be a dot on every square between S and E");
    check(m.cell[m.start_r][m.start_c] == 'S' && m.cell[m.end_r][m.end_c] == 'E',
          "S and E should not be covered by dots");

    /* Two ways round a block: 2 steps down, or 10 steps the long way
     * round. A search that goes deep first (a stack instead of a queue)
     * can find the long way first; breadth-first must find the short one. */
    write_file(TEST_FILE, "#######\n"
                          "#S    #\n"
                          "# ### #\n"
                          "#E    #\n"
                          "#######\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(solve_maze(&m, &explored) == 2, "the short way (2 steps) should beat the way round (10)");
    check(m.cell[1][3] == OPEN && m.cell[3][3] == OPEN, "the long way round should have no dots");

    write_file(TEST_FILE, "#####\n#S#E#\n#####\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(solve_maze(&m, &explored) == -1, "a wall between S and E should mean no way");
    check(explored == 1, "only S itself should be reachable");

    write_file(TEST_FILE, "SE\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(solve_maze(&m, &explored) == 1, "S next to E should be 1 step");

    /* Open squares at the very edge: the search must not walk off the maze. */
    write_file(TEST_FILE, "S  \n## \nE  \n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(solve_maze(&m, &explored) == 6, "a way along the edge should be 6 steps");
    printf("solving: done\n");
}

void test_right_hand(void)
{
    Maze m;
    char error[120];

    load_maze("example_maze.txt", &m, error, sizeof error);
    check(follow_right_hand(&m) == 104, "the right hand walk through example_maze.txt should be 104 steps");

    write_file(TEST_FILE, "#######\n"
                          "#S    #\n"
                          "# ### #\n"
                          "#E    #\n"
                          "#######\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(follow_right_hand(&m) == 10, "the right hand should take the long way round (10 steps)");

    /* E is in a pocket of the right-hand island, but the walk keeps going
     * round the left-hand island. Breadth-first search still finds E. */
    write_file(TEST_FILE, "#############\n"
                          "#S          #\n"
                          "# ### ##### #\n"
                          "# ### ##E## #\n"
                          "# ### ## ## #\n"
                          "#           #\n"
                          "#############\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(follow_right_hand(&m) == -1, "the right hand should go round in a circle and miss E");
    int explored;
    check(solve_maze(&m, &explored) == 13, "breadth-first search should find E in 13 steps");

    write_file(TEST_FILE, "#####\n#S#E#\n#####\n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    check(follow_right_hand(&m) == -1, "S shut in by walls should give -1");

    /* With no loops the right hand always gets out, and never in fewer
     * steps than the shortest way. */
    int all_out = 1;
    for (unsigned int seed = 1; seed <= 20; seed++) {
        srand(seed);
        make_maze(&m, 21, 41);
        int hand = follow_right_hand(&m);
        int shortest = solve_maze(&m, &explored);
        all_out = all_out && hand >= shortest && shortest > 0;
    }
    check(all_out, "the right hand should get out of every maze with no loops");
    printf("right hand on the wall: done\n");
}

void test_walking(void)
{
    Maze m;
    char error[120];
    int r, c, steps;

    write_file(TEST_FILE, "#######\n"
                          "#S    #\n"
                          "# ### #\n"
                          "#E    #\n"
                          "#######\n");
    load_maze(TEST_FILE, &m, error, sizeof error);

    r = m.start_r, c = m.start_c, steps = 0;
    check(walk(&m, &r, &c, "dd", &steps) == WALKED && r == 1 && c == 3 && steps == 2,
          "dd should move 2 squares right");
    check(walk(&m, &r, &c, "s", &steps) == HIT_WALL && r == 1 && c == 3 && steps == 2,
          "walking into a wall should stop in front of it and add no step");
    check(walk(&m, &r, &c, "A a", &steps) == WALKED && c == 1 && steps == 4,
          "capitals and spaces should work");
    check(walk(&m, &r, &c, "sx", &steps) == BAD_LETTER && r == 2 && steps == 5,
          "a letter that is not a move should stop there, after the moves before it");
    check(walk(&m, &r, &c, "sdd", &steps) == REACHED_END && r == 3 && c == 1 && steps == 6,
          "reaching E should stop the walk, even with moves left over");

    r = m.start_r, c = m.start_c, steps = 0;
    check(walk(&m, &r, &c, "dddddsss", &steps) == HIT_WALL && r == 1 && c == 5 && steps == 4,
          "a wall should stop the moves after it too");

    write_file(TEST_FILE, "S  \n## \nE  \n");
    load_maze(TEST_FILE, &m, error, sizeof error);
    r = m.start_r, c = m.start_c, steps = 0;
    check(walk(&m, &r, &c, "w", &steps) == HIT_WALL && r == 0 && c == 0,
          "the edge of the maze should work like a wall");
    check(walk(&m, &r, &c, "ddssaa", &steps) == REACHED_END && steps == 6,
          "the way along the edge should reach E in 6 steps");
    printf("walking: done\n");
}

void test_making(void)
{
    int sizes[][2] = {{5, 5}, {21, 41}, {41, 79}, {7, 31}, {39, 9}};
    for (int t = 0; t < 5; t++) {
        for (unsigned int seed = 1; seed <= 20; seed++) {
            Maze m;
            int rows = sizes[t][0], cols = sizes[t][1];
            srand(seed);
            make_maze(&m, rows, cols);

            int rooms = ((rows - 1) / 2) * ((cols - 1) / 2);
            int all_rooms_open = 1;
            for (int r = 1; r < rows; r += 2) {
                for (int c = 1; c < cols; c += 2) {
                    if (m.cell[r][c] == WALL) {
                        all_rooms_open = 0;
                    }
                }
            }
            int border_closed = 1;
            for (int c = 0; c < cols; c++) {
                if (m.cell[0][c] != WALL || m.cell[rows - 1][c] != WALL) {
                    border_closed = 0;
                }
            }
            for (int r = 0; r < rows; r++) {
                if (m.cell[r][0] != WALL || m.cell[r][cols - 1] != WALL) {
                    border_closed = 0;
                }
            }
            int explored;
            int steps = solve_maze(&m, &explored);

            if (!all_rooms_open || !border_closed || count_open(&m) != 2 * rooms - 1 || steps < 0
                || (int)strlen(m.cell[0]) != cols) {
                printf("  (size %d x %d, seed %u)\n", rows, cols, seed);
            }
            check(all_rooms_open, "every room of a new maze should be open");
            check(border_closed, "a new maze should have a wall all the way round");
            /* A maze with no loops is a "tree": n rooms are joined by exactly
             * n - 1 knocked-down walls, so 2n - 1 squares are open. */
            check(count_open(&m) == 2 * rooms - 1, "a new maze should have no loops");
            check(steps > 0, "E should be reachable in a new maze");
            check((int)strlen(m.cell[0]) == cols, "each row should be cols long");
        }
    }

    Maze a, b;
    srand(42);
    make_maze(&a, 21, 41);
    srand(42);
    make_maze(&b, 21, 41);
    int same = 1;
    for (int r = 0; r < 21; r++) {
        same = same && strcmp(a.cell[r], b.cell[r]) == 0;
    }
    check(same, "the same seed should make the same maze");
    printf("making mazes: done\n");
}

void test_loops(void)
{
    int fewer_steps = 0;
    for (unsigned int seed = 1; seed <= 20; seed++) {
        Maze plain, loops;
        int explored;
        srand(seed);
        make_maze(&plain, 21, 41);
        srand(seed);
        make_maze(&loops, 21, 41);
        int knocked = add_loops(&loops, 20);

        check(knocked > 0, "20 percent extra openings should knock down some walls");
        check(count_open(&loops) == count_open(&plain) + knocked,
              "each knocked-down wall should open exactly one square");
        int crossings_kept = 1;
        for (int r = 0; r < 21; r += 2) {
            for (int c = 0; c < 41; c += 2) {
                if (loops.cell[r][c] != WALL) {
                    crossings_kept = 0;
                }
            }
        }
        check(crossings_kept, "squares where wall rows and columns cross should stay walls");
        int border_closed = 1;
        for (int c = 0; c < 41; c++) {
            border_closed = border_closed && loops.cell[0][c] == WALL && loops.cell[20][c] == WALL;
        }
        check(border_closed, "loops should not open the outside wall");

        int plain_steps = solve_maze(&plain, &explored);
        int loop_steps = solve_maze(&loops, &explored);
        check(loop_steps > 0 && loop_steps <= plain_steps,
              "more openings can only make the shortest way shorter or the same");
        fewer_steps += loop_steps < plain_steps;
    }
    check(fewer_steps > 0, "loops should make the shortest way shorter in some mazes");

    /* 0 percent changes nothing and uses no random numbers, so the next
     * maze from the same seed is the same as without asking for loops. */
    Maze a, b;
    srand(3);
    make_maze(&a, 15, 15);
    check(add_loops(&a, 0) == 0, "0 percent should knock down no walls");
    make_maze(&a, 15, 15);
    srand(3);
    make_maze(&b, 15, 15);
    make_maze(&b, 15, 15);
    int same = 1;
    for (int r = 0; r < 15; r++) {
        same = same && strcmp(a.cell[r], b.cell[r]) == 0;
    }
    check(same, "0 percent should not use up any random numbers");
    printf("loops: done\n");
}

void test_saving(void)
{
    Maze m, back;
    char error[120];
    srand(7);
    make_maze(&m, 15, 25);
    check(save_maze(&m, TEST_FILE), "saving should work");
    check(load_maze(TEST_FILE, &back, error, sizeof error), "a saved maze should load again");
    int same = back.rows == m.rows && back.cols == m.cols
               && back.start_r == m.start_r && back.end_c == m.end_c;
    for (int r = 0; same && r < m.rows; r++) {
        same = strcmp(back.cell[r], m.cell[r]) == 0;
    }
    check(same, "the loaded maze should be the same as the saved one");
    check(!save_maze(&m, "no_such_folder/maze.txt"), "saving into a missing folder should fail");
    printf("saving: done\n");
}

int main(void)
{
    test_loading();
    test_solving();
    test_right_hand();
    test_walking();
    test_making();
    test_loops();
    test_saving();
    remove(TEST_FILE);

    printf("\n%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
