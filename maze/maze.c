/* Maze: read a maze from a text file and draw it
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
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra maze.c -o maze
 *     ./maze                    asks for a file (Enter for example_maze.txt)
 *     ./maze my_maze.txt        reads my_maze.txt
 *
 * Shows: a 2D array of chars inside a struct, reading a file line by line
 *        with fgets, and checking every character before using it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

#define MAX_ROWS 41
#define MAX_COLS 79
#define WALL '#'
#define OPEN ' '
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
    return 0;
}
