/* Day 8: a matrix of any size with malloc, filled in a spiral
 *
 * The matrix programs from day 4 and 6 used arrays like int m[5][5], so
 * the size had to be fixed when the program was written. Here you choose
 * the number of rows and columns when it runs, and the memory comes from
 * malloc:
 *
 *     rows ---> [ pointer to row 0 ] ---> [ 1  2  3  4 ]
 *               [ pointer to row 1 ] ---> [10 11 12  5 ]
 *               [ pointer to row 2 ] ---> [ 9  8  7  6 ]
 *
 * First an array of row pointers, then one array of numbers for each row.
 * m[r][c] still works: m[r] is the pointer to row r, and [c] picks the
 * number in it. Every malloc needs its own free, rows first, then the
 * array of pointers.
 *
 * The numbers go round in a spiral: along the top, down the right side,
 * back along the bottom, up the left side, then the same again one ring
 * further in. The matrix can then be turned a quarter turn clockwise,
 * which makes a new matrix with rows and columns swapped.
 *
 * Shows: malloc of a 2D array (int **), freeing it in the right order,
 *        checking every malloc for NULL, and four borders that move in.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn */

#define MAX_SIZE 20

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

void free_matrix(int **m, int rows)
{
    if (m == NULL) {
        return;
    }
    for (int r = 0; r < rows; r++) {
        free(m[r]);                /* each row first ... */
    }
    free(m);                       /* ... then the array that pointed to them */
}

/* Make a rows x cols matrix. Returns NULL if there is not enough memory. */
int **new_matrix(int rows, int cols)
{
    int **m = malloc(rows * sizeof *m);
    if (m == NULL) {
        return NULL;
    }
    for (int r = 0; r < rows; r++) {
        m[r] = malloc(cols * sizeof *m[r]);
        if (m[r] == NULL) {
            free_matrix(m, r);     /* free only the rows made so far */
            return NULL;
        }
    }
    return m;
}

void fill_spiral(int **m, int rows, int cols)
{
    int top = 0, bottom = rows - 1;
    int left = 0, right = cols - 1;
    int next = 1;

    while (top <= bottom && left <= right) {
        for (int c = left; c <= right; c++) {          /* along the top */
            m[top][c] = next++;
        }
        top++;
        for (int r = top; r <= bottom; r++) {          /* down the right side */
            m[r][right] = next++;
        }
        right--;
        if (top <= bottom) {                           /* back along the bottom */
            for (int c = right; c >= left; c--) {
                m[bottom][c] = next++;
            }
            bottom--;
        }
        if (left <= right) {                           /* up the left side */
            for (int r = bottom; r >= top; r--) {
                m[r][left] = next++;
            }
            left++;
        }
    }
}

/* A quarter turn clockwise: the old left column becomes the new top row.
 * Returns a new cols x rows matrix, or NULL if there is no memory. */
int **turn_clockwise(int **m, int rows, int cols)
{
    int **turned = new_matrix(cols, rows);
    if (turned == NULL) {
        return NULL;
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            turned[c][rows - 1 - r] = m[r][c];
        }
    }
    return turned;
}

void print_matrix(int **m, int rows, int cols)
{
    int width = 1;                 /* digits in the biggest number */
    for (int big = rows * cols; big >= 10; big /= 10) {
        width++;
    }
    for (int r = 0; r < rows; r++) {
        printf(" ");
        for (int c = 0; c < cols; c++) {
            printf(" %*d", width, m[r][c]);
        }
        printf("\n");
    }
}

int main(void)
{
    char question[80];

    printf("A spiral of numbers in a matrix made with malloc.\n");
    while (1) {
        snprintf(question, sizeof question, "\nRows (1 to %d, Enter for 4, 0 to quit): ", MAX_SIZE);
        int rows = ask_whole(question, 0, MAX_SIZE, 4);
        if (rows == 0) {
            break;
        }
        snprintf(question, sizeof question, "Columns (1 to %d, Enter for 5): ", MAX_SIZE);
        int cols = ask_whole(question, 1, MAX_SIZE, 5);

        int **m = new_matrix(rows, cols);
        if (m == NULL) {
            printf("  Not enough memory.\n");
            continue;
        }
        fill_spiral(m, rows, cols);
        printf("\n%d x %d spiral:\n", rows, cols);
        print_matrix(m, rows, cols);

        int **turned = turn_clockwise(m, rows, cols);
        if (turned == NULL) {
            printf("  Not enough memory to turn it.\n");
        } else {
            printf("\nTurned a quarter turn clockwise (%d x %d):\n", cols, rows);
            print_matrix(turned, cols, rows);
            free_matrix(turned, cols);
        }
        free_matrix(m, rows);
    }
    printf("Bye!\n");
    return 0;
}
