/* Maze: make a random maze or read one from a text file, draw it and
 * find the shortest way
 *
 * A maze file is plain text, one line per row:
 *   #  a wall
 *      (a space) an open square you can walk on
 *   S  the start
 *   E  the end
 * There must be exactly one S and one E. A row can be up to 79 characters
 * wide and there can be up to 41 rows. A row shorter than the others is
 * filled with walls on the right, so spaces that a text editor removes
 * from the end of a line do not matter.
 *
 * A random maze is made with "recursive backtracking", explained above
 * carve(), and can be saved to a file in the same form. add_loops() can
 * then knock down some extra walls so there is more than one way round.
 *
 * The shortest way from S to E is found with a breadth-first search (BFS),
 * explained above solve_maze(), and drawn with dots. follow_right_hand()
 * walks the maze the way a person might, with one hand on the wall, to
 * compare. You can also walk it yourself first with w, a, s and d.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra maze.c -o maze
 *     ./maze                    make a random maze, or ask for a file
 *     ./maze my_maze.txt        reads my_maze.txt
 *
 * Shows: a 2D array of chars inside a struct, reading a file line by line
 *        with fgets, checking every character before using it, and a queue
 *        built on an array for the breadth-first search, recursion and
 *        rand / srand for making a maze, and fprintf to save it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen, memset */
#include <time.h>     /* time */

#define MAX_ROWS 41
#define MAX_COLS 79
#define WALL '#'
#define OPEN ' '
#define PATH '.'
#define DEFAULT_FILE "example_maze.txt"
#define MIN_SIZE 5
#define PLAYER '@'

/* What happened when moves were typed, from walk(). */
typedef enum { WALKED, REACHED_END, HIT_WALL, BAD_LETTER } WalkResult;

typedef struct {
    char cell[MAX_ROWS][MAX_COLS + 1];   /* + 1 for the '\0' at the end of each row */
    int rows, cols;
    int start_r, start_c;
    int end_r, end_c;
} Maze;

/* Read one line. Stops the program if the input has ended. */
void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(1);
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
}

/* Read a maze from a file. Returns 1 if it is good. If not, returns 0 and
 * puts the reason in error. */
int load_maze(const char *name, Maze *m, char *error, int error_size)
{
    FILE *f = fopen(name, "r");
    if (f == NULL) {
        snprintf(error, error_size, "could not open \"%s\"", name);
        return 0;
    }

    char line[MAX_COLS + 3];               /* room for \r, \n and '\0' */
    int starts = 0, ends = 0;
    int line_number = 0;
    m->rows = 0;
    m->cols = 0;

    while (fgets(line, sizeof line, f) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            snprintf(error, error_size, "line %d is longer than %d characters",
                     line_number, MAX_COLS);
            fclose(f);
            return 0;
        }
        line[strcspn(line, "\r\n")] = '\0';    /* \r too, for files saved on Windows */
        int length = (int)strlen(line);
        if (length > MAX_COLS) {
            snprintf(error, error_size, "line %d is longer than %d characters",
                     line_number, MAX_COLS);
            fclose(f);
            return 0;
        }
        if (length == 0) {
            continue;                          /* empty lines are skipped */
        }
        if (m->rows == MAX_ROWS) {
            snprintf(error, error_size, "the maze has more than %d rows", MAX_ROWS);
            fclose(f);
            return 0;
        }
        for (int c = 0; c < length; c++) {
            char ch = line[c];
            if (ch == 'S') {
                starts++;
                m->start_r = m->rows;
                m->start_c = c;
            } else if (ch == 'E') {
                ends++;
                m->end_r = m->rows;
                m->end_c = c;
            } else if (ch != WALL && ch != OPEN) {
                snprintf(error, error_size,
                         "line %d, column %d has '%c': use only #, space, S and E",
                         line_number, c + 1, ch);
                fclose(f);
                return 0;
            }
        }
        memcpy(m->cell[m->rows], line, length + 1);   /* + 1 copies the '\0' too */
        if (length > m->cols) {
            m->cols = length;
        }
        m->rows++;
    }
    fclose(f);

    if (m->rows == 0) {
        snprintf(error, error_size, "\"%s\" has no maze in it", name);
        return 0;
    }
    if (starts != 1 || ends != 1) {
        snprintf(error, error_size, "a maze needs exactly one S and one E (found %d S and %d E)",
                 starts, ends);
        return 0;
    }

    /* Fill short rows with walls so every row is cols wide. */
    for (int r = 0; r < m->rows; r++) {
        int length = (int)strlen(m->cell[r]);
        for (int c = length; c < m->cols; c++) {
            m->cell[r][c] = WALL;
        }
        m->cell[r][m->cols] = '\0';
    }
    return 1;
}

void draw_maze(const Maze *m)
{
    printf("\n");
    for (int r = 0; r < m->rows; r++) {
        printf("  %s\n", m->cell[r]);
    }
}

int count_open(const Maze *m)
{
    int open = 0;
    for (int r = 0; r < m->rows; r++) {
        for (int c = 0; c < m->cols; c++) {
            if (m->cell[r][c] != WALL) {
                open++;
            }
        }
    }
    return open;
}

/* Ask for a whole number from min to max. Enter gives the default.
 * If odd_only is 1, an even number is asked again. */
int ask_size(const char *question, int min, int max, int fallback, int odd_only)
{
    char line[50];
    int value;
    char extra;
    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return fallback;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max
            && (!odd_only || value % 2 == 1)) {
            return value;
        }
        printf("  Please type %s number from %d to %d, or press Enter.\n",
               odd_only ? "an odd" : "a", min, max);
    }
}

/* Make a path from the square at (r, c), choosing directions at random.
 *
 * This is "recursive backtracking". The squares at odd rows and odd
 * columns are rooms, and the squares between them are walls that can be
 * knocked down. From a room, pick a direction at random; if the room two
 * squares that way has not been visited yet, knock down the wall between
 * and carry on from there (the recursive call). When a room has no
 * unvisited neighbours left, the call returns and we "back track" to the
 * room before it, and try its other directions.
 *
 * Every room is visited once and no wall is knocked down into a room that
 * is already open, so the paths never make a loop: there is exactly one
 * way between any two squares. */
void carve(Maze *m, int r, int c)
{
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    int order[4] = {0, 1, 2, 3};

    /* Shuffle the four directions (Fisher-Yates). */
    for (int i = 3; i > 0; i--) {
        int j = rand() % (i + 1);
        int keep = order[i];
        order[i] = order[j];
        order[j] = keep;
    }

    m->cell[r][c] = OPEN;
    for (int i = 0; i < 4; i++) {
        int k = order[i];
        int nr = r + 2 * dr[k];
        int nc = c + 2 * dc[k];
        if (nr > 0 && nr < m->rows - 1 && nc > 0 && nc < m->cols - 1
            && m->cell[nr][nc] == WALL) {
            m->cell[r + dr[k]][c + dc[k]] = OPEN;   /* knock down the wall between */
            carve(m, nr, nc);
        }
    }
}

/* A new random maze. rows and cols must be odd, so the maze has a wall all
 * the way round. S is at the top left and E at the bottom right. */
void make_maze(Maze *m, int rows, int cols)
{
    m->rows = rows;
    m->cols = cols;
    for (int r = 0; r < rows; r++) {
        memset(m->cell[r], WALL, cols);
        m->cell[r][cols] = '\0';
    }
    carve(m, 1, 1);
    m->start_r = 1;
    m->start_c = 1;
    m->end_r = rows - 2;
    m->end_c = cols - 2;
    m->cell[m->start_r][m->start_c] = 'S';
    m->cell[m->end_r][m->end_c] = 'E';
}

/* Knock down some of the walls left between two rooms, so the maze gets
 * loops and there can be more than one way from S to E. Each such wall
 * is knocked down with a chance of percent in 100. Returns how many were
 * knocked down. With percent 0, rand() is never called, so a seed still
 * makes the same maze as without loops. */
int add_loops(Maze *m, int percent)
{
    int knocked = 0;
    if (percent <= 0) {
        return 0;
    }
    for (int r = 1; r < m->rows - 1; r++) {
        for (int c = 1; c < m->cols - 1; c++) {
            if (m->cell[r][c] != WALL) {
                continue;
            }
            /* A wall between rooms: on a room row between two rooms on the
             * left and right, or on a room column between two above and below.
             * The squares where wall rows and wall columns cross are kept. */
            int across = r % 2 == 1 && c % 2 == 0;
            int up_down = r % 2 == 0 && c % 2 == 1;
            if ((across || up_down) && rand() % 100 < percent) {
                m->cell[r][c] = OPEN;
                knocked++;
            }
        }
    }
    return knocked;
}

/* Save the maze in the same form load_maze() reads. Returns 1 if it worked. */
int save_maze(const Maze *m, const char *name)
{
    FILE *f = fopen(name, "w");
    if (f == NULL) {
        return 0;
    }
    for (int r = 0; r < m->rows; r++) {
        fprintf(f, "%s\n", m->cell[r]);
    }
    return fclose(f) == 0;
}

/* Find the shortest way from S to E and mark it with dots.
 *
 * Breadth-first search works like water poured in at S. First it reaches
 * every square 1 step away, then every square 2 steps away, and so on, so
 * the first time it reaches E, it has come the shortest way. A queue (first
 * in, first out) keeps this order: squares are taken out in the same order
 * they were found, nearest first.
 *
 * For every square we remember the square we came from. At the end we
 * walk back from E along those to S, putting a dot on each square.
 *
 * Returns the number of steps, or -1 if E cannot be reached. explored is
 * set to how many squares the search looked at. */
int solve_maze(Maze *m, int *explored)
{
    static int seen[MAX_ROWS][MAX_COLS];      /* static: too big to keep on the stack each call */
    static int from[MAX_ROWS][MAX_COLS];      /* the square we came from, as r * MAX_COLS + c */
    static int dist[MAX_ROWS][MAX_COLS];      /* steps from S */
    static int queue[MAX_ROWS * MAX_COLS];    /* each square goes in at most once */
    const int dr[4] = {-1, 1, 0, 0};           /* up, down, left, right */
    const int dc[4] = {0, 0, -1, 1};

    memset(seen, 0, sizeof seen);
    int head = 0, tail = 0;
    queue[tail++] = m->start_r * MAX_COLS + m->start_c;
    seen[m->start_r][m->start_c] = 1;
    dist[m->start_r][m->start_c] = 0;
    *explored = 0;

    int found = 0;
    while (head < tail) {
        int here = queue[head++];             /* take the oldest square out */
        int r = here / MAX_COLS;
        int c = here % MAX_COLS;
        (*explored)++;
        if (r == m->end_r && c == m->end_c) {
            found = 1;
            break;
        }
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k];
            int nc = c + dc[k];
            if (nr < 0 || nr >= m->rows || nc < 0 || nc >= m->cols) {
                continue;                     /* off the edge of the maze */
            }
            if (m->cell[nr][nc] == WALL || seen[nr][nc]) {
                continue;
            }
            seen[nr][nc] = 1;
            from[nr][nc] = here;
            dist[nr][nc] = dist[r][c] + 1;
            queue[tail++] = nr * MAX_COLS + nc;
        }
    }
    if (!found) {
        return -1;
    }

    /* Walk back from E to S, marking the squares in between. */
    int steps = dist[m->end_r][m->end_c];
    int here = from[m->end_r][m->end_c];
    for (int i = 1; i < steps; i++) {
        m->cell[here / MAX_COLS][here % MAX_COLS] = PATH;
        here = from[here / MAX_COLS][here % MAX_COLS];
    }
    return steps;
}

/* Walk from S keeping your right hand on the wall, and count the steps.
 *
 * Face up to start. At every square try to turn right first, then go
 * straight on, then turn left, and turn back only at a dead end. In a
 * maze with no loops this always gets out, because all its walls are
 * joined into one piece and the walk goes along all of it.
 *
 * With loops, some walls can be an "island" that is not joined to the
 * rest. If E is only beside such an island, the walk goes round and round
 * without reaching it. The walk has no choices, so if it is ever on the
 * same square facing the same way as before, it is in a circle and we
 * stop. (Open rooms wider than one square can also make it spin in a
 * circle.)
 *
 * Returns the number of steps, or -1 if it never reaches E. */
int follow_right_hand(const Maze *m)
{
    static int been[MAX_ROWS][MAX_COLS][4];   /* 1 if already here facing that way */
    const int dr[4] = {-1, 0, 1, 0};           /* up, right, down, left: clockwise */
    const int dc[4] = {0, 1, 0, -1};
    const int turns[4] = {1, 0, 3, 2};         /* right, straight on, left, back */

    memset(been, 0, sizeof been);
    int r = m->start_r, c = m->start_c;
    int facing = 0;
    int steps = 0;

    while (r != m->end_r || c != m->end_c) {
        if (been[r][c][facing]) {
            return -1;                        /* been here before, facing the same way */
        }
        been[r][c][facing] = 1;

        int moved = 0;
        for (int t = 0; t < 4 && !moved; t++) {
            int way = (facing + turns[t]) % 4;    /* + 1 turns right, + 3 turns left */
            int nr = r + dr[way];
            int nc = c + dc[way];
            if (nr >= 0 && nr < m->rows && nc >= 0 && nc < m->cols && m->cell[nr][nc] != WALL) {
                r = nr;
                c = nc;
                facing = way;
                steps++;
                moved = 1;
            }
        }
        if (!moved) {
            return -1;                        /* walls on all four sides */
        }
    }
    return steps;
}

/* Move the player from (*r, *c) by each letter in moves: w up, a left,
 * s down, d right (capitals too). Spaces are skipped. Each square moved
 * adds 1 to *steps. Stops early at E, at a wall (the player stays in
 * front of it) or at a letter that is not a move. */
WalkResult walk(const Maze *m, int *r, int *c, const char *moves, int *steps)
{
    for (int i = 0; moves[i] != '\0'; i++) {
        int dr = 0, dc = 0;
        switch (moves[i]) {
        case 'w': case 'W': dr = -1; break;
        case 's': case 'S': dr = 1; break;
        case 'a': case 'A': dc = -1; break;
        case 'd': case 'D': dc = 1; break;
        case ' ': continue;
        default: return BAD_LETTER;
        }
        int nr = *r + dr, nc = *c + dc;
        if (nr < 0 || nr >= m->rows || nc < 0 || nc >= m->cols || m->cell[nr][nc] == WALL) {
            return HIT_WALL;
        }
        *r = nr;
        *c = nc;
        (*steps)++;
        if (nr == m->end_r && nc == m->end_c) {
            return REACHED_END;
        }
    }
    return WALKED;
}

/* Let the player walk from S to E. Returns their number of steps, or -1
 * if they gave up. */
int play_maze(const Maze *m)
{
    Maze view;
    char line[100];
    int r = m->start_r, c = m->start_c;
    int steps = 0;

    printf("\nYou are the %c. Move with w (up), a (left), s (down) and d (right).\n"
           "Type several at once (ddds) and press Enter. Type q to give up.\n", PLAYER);
    while (1) {
        view = *m;
        view.cell[r][c] = PLAYER;
        draw_maze(&view);
        printf("Steps so far: %d\n", steps);
        read_line("Moves: ", line, sizeof line);
        if (line[0] == 'q' || line[0] == 'Q') {
            return -1;
        }
        WalkResult result = walk(m, &r, &c, line, &steps);
        if (result == REACHED_END) {
            printf("\nYou got out in %d step%s!\n", steps, steps == 1 ? "" : "s");
            return steps;
        }
        if (result == HIT_WALL) {
            printf("  Bump! A wall is in the way, so you stopped in front of it.\n");
        } else if (result == BAD_LETTER) {
            printf("  Use only w, a, s and d (or q to give up). You stopped at the first other letter.\n");
        }
    }
}

int main(int argc, char *argv[])
{
    Maze maze;
    Maze plain;                          /* the maze without the dots, for saving */
    char error[120];
    char name[260];
    int made = 0;                        /* 1 if the maze was made at random */

    if (argc > 2) {
        printf("Usage: %s [maze file]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        if (!load_maze(argv[1], &maze, error, sizeof error)) {
            printf("Cannot use that maze: %s.\n", error);
            return 1;
        }
    } else {
        printf("Maze\n1. Make a random maze\n2. Read a maze from a file\n");
        int choice = ask_size("Choose 1 or 2 (Enter means 1): ", 1, 2, 1, 0);
        if (choice == 1) {
            int rows = ask_size("Rows, odd, 5 to 41 (Enter for 21): ", MIN_SIZE, MAX_ROWS, 21, 1);
            int cols = ask_size("Columns, odd, 5 to 79 (Enter for 41): ", MIN_SIZE, MAX_COLS, 41, 1);
            char line[50];
            unsigned int seed;
            char extra;
            while (1) {
                read_line("Seed number (Enter for a new maze): ", line, sizeof line);
                if (line[0] == '\0') {
                    seed = (unsigned int)time(NULL);
                    break;
                }
                if (sscanf(line, "%u %c", &seed, &extra) == 1 && line[0] != '-') {
                    break;
                }
                printf("  Please type a whole number from 0 up, or press Enter.\n");
            }
            int percent = ask_size("Extra openings for loops, in percent (0 to 30, Enter for 0): ",
                                   0, 30, 0, 0);
            printf("Seed: %u (type it again to get the same maze)\n", seed);
            srand(seed);
            make_maze(&maze, rows, cols);
            int knocked = add_loops(&maze, percent);
            if (percent > 0) {
                printf("%d extra wall%s knocked down, so there are loops.\n",
                       knocked, knocked == 1 ? "" : "s");
            }
            made = 1;
        } else {
            while (1) {
                read_line("Maze file (Enter for " DEFAULT_FILE "): ", name, sizeof name);
                if (name[0] == '\0') {
                    snprintf(name, sizeof name, "%s", DEFAULT_FILE);
                }
                if (load_maze(name, &maze, error, sizeof error)) {
                    break;
                }
                printf("  Cannot use that maze: %s.\n", error);
            }
        }
    }
    plain = maze;                        /* a struct copy copies the whole array */

    draw_maze(&maze);
    printf("\n%d rows x %d columns, %d open squares.\n", maze.rows, maze.cols, count_open(&maze));
    printf("Start S at row %d, column %d. End E at row %d, column %d.\n",
           maze.start_r + 1, maze.start_c + 1, maze.end_r + 1, maze.end_c + 1);

    int played = -1;
    if (ask_size("\nWalk through it yourself first? (1 = yes, Enter = no): ", 0, 1, 0, 0) == 1) {
        played = play_maze(&plain);
        if (played < 0) {
            printf("You gave up. Here is the way out.\n");
        }
    }

    int explored;
    int steps = solve_maze(&maze, &explored);
    if (steps < 0) {
        printf("\nThere is no way from S to E: only %d square%s can be reached from S.\n",
               explored, explored == 1 ? "" : "s");
    } else {
        draw_maze(&maze);
        printf("\nThe shortest way is %d step%s (the dots). The search looked at %d of the %d open squares.\n",
               steps, steps == 1 ? "" : "s", explored, count_open(&maze));

        if (played == steps) {
            printf("You found the shortest way!\n");
        } else if (played > steps) {
            printf("You took %d steps, %d more than the shortest way.\n", played, played - steps);
        }

        int hand = follow_right_hand(&plain);
        if (hand == steps) {
            printf("Keeping your right hand on the wall also takes %d step%s.\n",
                   hand, hand == 1 ? "" : "s");
        } else if (hand > 0) {
            printf("Keeping your right hand on the wall takes %d steps, %d more than the shortest way.\n",
                   hand, hand - steps);
        } else {
            printf("Keeping your right hand on the wall never reaches E: the walk goes round in a\n"
                   "circle, because E is not beside a wall that is joined to the walls the walk follows.\n");
        }
    }

    if (made) {
        while (1) {
            read_line("\nSave the maze to a file? Type a name such as mine.txt (Enter to skip): ",
                      name, sizeof name);
            if (name[0] == '\0') {
                break;
            }
            if (save_maze(&plain, name)) {
                printf("Saved to %s. Run ./maze %s to see it again.\n", name, name);
                break;
            }
            printf("  Could not write \"%s\". Try another name.\n", name);
        }
    }
    return 0;
}
