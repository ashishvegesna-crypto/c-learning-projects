/* Maze: read a maze from a text file, draw it and find the shortest way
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
 * The shortest way from S to E is found with a breadth-first search (BFS),
 * explained above solve_maze(), and drawn with dots.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra maze.c -o maze
 *     ./maze                    asks for a file (Enter for example_maze.txt)
 *     ./maze my_maze.txt        reads my_maze.txt
 *
 * Shows: a 2D array of chars inside a struct, reading a file line by line
 *        with fgets, checking every character before using it, and a queue
 *        built on an array for the breadth-first search.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

#define MAX_ROWS 41
#define MAX_COLS 79
#define WALL '#'
#define OPEN ' '
#define PATH '.'
#define DEFAULT_FILE "example_maze.txt"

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

int main(int argc, char *argv[])
{
    Maze maze;
    char error[120];
    char name[260];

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

    draw_maze(&maze);
    printf("\n%d rows x %d columns, %d open squares.\n", maze.rows, maze.cols, count_open(&maze));
    printf("Start S at row %d, column %d. End E at row %d, column %d.\n",
           maze.start_r + 1, maze.start_c + 1, maze.end_r + 1, maze.end_c + 1);

    int explored;
    int steps = solve_maze(&maze, &explored);
    if (steps < 0) {
        printf("\nThere is no way from S to E: only %d square%s can be reached from S.\n",
               explored, explored == 1 ? "" : "s");
        return 0;
    }
    draw_maze(&maze);
    printf("\nThe shortest way is %d step%s (the dots). The search looked at %d of the %d open squares.\n",
           steps, steps == 1 ? "" : "s", explored, count_open(&maze));
    return 0;
}
