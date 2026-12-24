/* Day 13: sparse matrices, keeping only the numbers that are not 0
 *
 * A sparse matrix is mostly zeros, like a table of which student
 * borrowed which of 500 library books. Instead of storing every square,
 * only the numbers that are not 0 are kept, as "triples":
 *
 *     row  column  value
 *      0     2       7
 *      1     0      -3        (always in order of row, then column)
 *      3     3       5
 *
 * The triples are an array of structs from malloc, exactly as long as
 * needed. A 1000 x 1000 matrix of int with 1% filled takes 4000000
 * bytes the plain way and 120000 bytes as triples.
 *
 * Working on the triples without turning them back into a full table:
 *
 *   Transpose (rows become columns), done two ways to compare:
 *     simple: for each column, look through all the triples for that
 *             column (columns x triples steps)
 *     fast:   count the triples in each column first, so it is known
 *             where each column starts in the answer, then put every
 *             triple straight into its place (columns + triples steps)
 *
 *   Add: walk both lists at once, like the merge in merge sort, taking
 *        whichever triple comes first, adding the two when they are at
 *        the same place (and dropping the sum if it is 0).
 *
 *   Multiply: A x B, where the value at (i, j) is row i of A times
 *        column j of B. Transposing B first turns its columns into
 *        rows, so it is again a walk along two sorted lists.
 *
 * Every answer is checked against the plain way with full 2D arrays.
 *
 * Shows: an array of structs from malloc and realloc, a struct holding
 *        a pointer, counting steps to compare two ways, merging sorted
 *        lists, and freeing everything that was given.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, realloc, free, rand, srand, exit */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <time.h>     /* time */

#define MAX_SIDE 200      /* for the full tables used to check */
#define SHOW_SIDE 12      /* the largest that is printed as a table */

typedef struct {
    int row, col, value;
} Triple;

typedef struct {
    int rows, cols;
    int count;            /* triples in use */
    int capacity;         /* triples there is room for */
    Triple *t;
} Sparse;

static int dense_a[MAX_SIDE][MAX_SIDE], dense_b[MAX_SIDE][MAX_SIDE];
static int dense_c[MAX_SIDE][MAX_SIDE], dense_d[MAX_SIDE][MAX_SIDE];

/* ---------- making and freeing ---------- */

int make_sparse(Sparse *m, int rows, int cols, int capacity)
{
    m->rows = rows;
    m->cols = cols;
    m->count = 0;
    m->capacity = capacity > 0 ? capacity : 1;
    m->t = malloc(sizeof(Triple) * (size_t)m->capacity);
    return m->t != NULL;
}

void free_sparse(Sparse *m)
{
    free(m->t);
    m->t = NULL;
    m->count = m->capacity = 0;
}

/* Add a triple at the end (they must come in order). Returns 0 if
 * there is no memory. */
int append(Sparse *m, int row, int col, int value)
{
    if (m->count == m->capacity) {
        Triple *bigger = realloc(m->t, sizeof(Triple) * (size_t)m->capacity * 2);
        if (bigger == NULL) {
            return 0;
        }
        m->t = bigger;
        m->capacity *= 2;
    }
    m->t[m->count].row = row;
    m->t[m->count].col = col;
    m->t[m->count].value = value;
    m->count++;
    return 1;
}

int from_dense(Sparse *m, int dense[][MAX_SIDE], int rows, int cols)
{
    if (!make_sparse(m, rows, cols, 8)) {
        return 0;
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (dense[r][c] != 0 && !append(m, r, c, dense[r][c])) {
                return 0;
            }
        }
    }
    return 1;
}

void to_dense(const Sparse *m, int dense[][MAX_SIDE])
{
    for (int r = 0; r < m->rows; r++) {
        for (int c = 0; c < m->cols; c++) {
            dense[r][c] = 0;
        }
    }
    for (int k = 0; k < m->count; k++) {
        dense[m->t[k].row][m->t[k].col] = m->t[k].value;
    }
}

/* About percent of the squares get a number from -9 to 9 (not 0). */
void random_dense(int dense[][MAX_SIDE], int rows, int cols, int percent)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            dense[r][c] = 0;
            if (rand() % 100 < percent) {
                int v = rand() % 9 + 1;
                dense[r][c] = rand() % 2 ? v : -v;
            }
        }
    }
}

int same_dense(int a[][MAX_SIDE], int b[][MAX_SIDE], int rows, int cols)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (a[r][c] != b[r][c]) {
                return 0;
            }
        }
    }
    return 1;
}

/* ---------- printing ---------- */

void print_triples(const char *name, const Sparse *m)
{
    printf("\n  %s: %d x %d, %d number%s that %s not 0\n", name, m->rows, m->cols,
           m->count, m->count == 1 ? "" : "s", m->count == 1 ? "is" : "are");
    if (m->count > 30) {
        printf("  (the first 30 triples)\n");
    }
    printf("    row  col  value\n");
    for (int k = 0; k < m->count && k < 30; k++) {
        printf("   %4d %4d  %5d\n", m->t[k].row, m->t[k].col, m->t[k].value);
    }
}

void print_table(const Sparse *m)
{
    if (m->rows > SHOW_SIDE || m->cols > SHOW_SIDE) {
        return;
    }
    static int dense[MAX_SIDE][MAX_SIDE];
    to_dense(m, dense);
    printf("  As a full table:\n");
    for (int r = 0; r < m->rows; r++) {
        printf("   ");
        for (int c = 0; c < m->cols; c++) {
            if (dense[r][c] == 0) {
                printf("    .");
            } else {
                printf("%5d", dense[r][c]);
            }
        }
        printf("\n");
    }
}

void print_memory(const Sparse *m)
{
    unsigned long plain = (unsigned long)m->rows * (unsigned long)m->cols * sizeof(int);
    unsigned long triples = (unsigned long)m->count * sizeof(Triple);
    printf("  Memory: %lu bytes as a full table, %lu bytes as triples (%lu bytes each).\n",
           plain, triples, (unsigned long)sizeof(Triple));
    if (triples >= plain) {
        printf("  With this many numbers the triples are no smaller: a table of\n");
        printf("  triples only saves room when less than a third of the squares are used.\n");
    }
}

/* ---------- transpose ---------- */

int simple_transpose(const Sparse *a, Sparse *t, long *steps)
{
    if (!make_sparse(t, a->cols, a->rows, a->count)) {
        return 0;
    }
    *steps = 0;
    for (int c = 0; c < a->cols; c++) {        /* each column of a ... */
        for (int k = 0; k < a->count; k++) {   /* ... look at every triple */
            (*steps)++;
            if (a->t[k].col == c) {
                append(t, c, a->t[k].row, a->t[k].value);
            }
        }
    }
    return 1;
}

int fast_transpose(const Sparse *a, Sparse *t, long *steps)
{
    if (!make_sparse(t, a->cols, a->rows, a->count)) {
        return 0;
    }
    int *in_col = calloc((size_t)a->cols + 1, sizeof(int));
    int *start = calloc((size_t)a->cols + 1, sizeof(int));
    if (in_col == NULL || start == NULL) {
        free(in_col);
        free(start);
        free_sparse(t);
        return 0;
    }
    *steps = 0;
    for (int k = 0; k < a->count; k++) {       /* how many in each column */
        in_col[a->t[k].col]++;
        (*steps)++;
    }
    for (int c = 1; c < a->cols; c++) {        /* where each column starts */
        start[c] = start[c - 1] + in_col[c - 1];
        (*steps)++;
    }
    for (int k = 0; k < a->count; k++) {       /* put each one in its place */
        int place = start[a->t[k].col]++;
        t->t[place].row = a->t[k].col;
        t->t[place].col = a->t[k].row;
        t->t[place].value = a->t[k].value;
        (*steps)++;
    }
    t->count = a->count;
    free(in_col);
    free(start);
    return 1;
}

/* ---------- add and multiply ---------- */

/* Which comes first in row-then-column order? */
int before(const Triple *x, const Triple *y)
{
    if (x->row != y->row) {
        return x->row < y->row ? -1 : 1;
    }
    if (x->col != y->col) {
        return x->col < y->col ? -1 : 1;
    }
    return 0;
}

int add(const Sparse *a, const Sparse *b, Sparse *sum)
{
    if (!make_sparse(sum, a->rows, a->cols, a->count + b->count)) {
        return 0;
    }
    int i = 0, j = 0;
    while (i < a->count || j < b->count) {
        int order;
        if (i == a->count) {
            order = 1;
        } else if (j == b->count) {
            order = -1;
        } else {
            order = before(&a->t[i], &b->t[j]);
        }
        if (order < 0) {
            append(sum, a->t[i].row, a->t[i].col, a->t[i].value);
            i++;
        } else if (order > 0) {
            append(sum, b->t[j].row, b->t[j].col, b->t[j].value);
            j++;
        } else {
            int v = a->t[i].value + b->t[j].value;
            if (v != 0) {            /* 3 + -3 leaves nothing to keep */
                append(sum, a->t[i].row, a->t[i].col, v);
            }
            i++;
            j++;
        }
    }
    return 1;
}

/* a is rows x n and b is n x cols. */
int multiply(const Sparse *a, const Sparse *b, Sparse *product)
{
    Sparse bt;
    long steps;
    if (!fast_transpose(b, &bt, &steps)) {
        return 0;
    }
    if (!make_sparse(product, a->rows, b->cols, 8)) {
        free_sparse(&bt);
        return 0;
    }
    /* rows of a, and rows of bt (= columns of b), are runs of triples */
    for (int i = 0; i < a->count; ) {
        int row = a->t[i].row;
        int row_end = i;
        while (row_end < a->count && a->t[row_end].row == row) {
            row_end++;
        }
        for (int j = 0; j < bt.count; ) {
            int col = bt.t[j].row;
            int col_end = j;
            while (col_end < bt.count && bt.t[col_end].row == col) {
                col_end++;
            }
            /* row of a times column of b: walk both, multiply matching places */
            long total = 0;
            int x = i, y = j;
            while (x < row_end && y < col_end) {
                if (a->t[x].col < bt.t[y].col) {
                    x++;
                } else if (a->t[x].col > bt.t[y].col) {
                    y++;
                } else {
                    total += (long)a->t[x].value * bt.t[y].value;
                    x++;
                    y++;
                }
            }
            if (total != 0 && !append(product, row, col, (int)total)) {
                free_sparse(&bt);
                return 0;
            }
            j = col_end;
        }
        i = row_end;
    }
    free_sparse(&bt);
    return 1;
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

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

/* Reads exactly n whole numbers from -999 to 999 from one line. */
int read_row(const char *line, int row[], int n)
{
    const char *p = line;
    for (int i = 0; i < n; i++) {
        int used;
        if (sscanf(p, "%d%n", &row[i], &used) != 1 || row[i] < -999 || row[i] > 999) {
            return 0;
        }
        p += used;
    }
    char extra;
    return sscanf(p, " %c", &extra) != 1;
}

/* ---------- the choices ---------- */

int random_choice(Sparse *a)
{
    int rows = ask_whole("\nRows (1 to 200, Enter for 8): ", 1, MAX_SIDE, 8);
    int cols = ask_whole("Columns (1 to 200, Enter for 10): ", 1, MAX_SIDE, 10);
    int percent = ask_whole("Percent of squares not 0 (0 to 100, Enter for 15): ", 0, 100, 15);
    random_dense(dense_a, rows, cols, percent);
    free_sparse(a);
    if (!from_dense(a, dense_a, rows, cols)) {
        printf("Out of memory.\n");
        return 0;
    }
    print_triples("A", a);
    print_table(a);
    print_memory(a);
    return 1;
}

int typed_choice(Sparse *a)
{
    int rows = ask_whole("\nRows (1 to 8, Enter for 3): ", 1, 8, 3);
    int cols = ask_whole("Columns (1 to 8, Enter for 4): ", 1, 8, 4);
    printf("Type %d row%s of %d whole number%s (from -999 to 999, mostly 0):\n",
           rows, rows == 1 ? "" : "s", cols, cols == 1 ? "" : "s");
    for (int r = 0; r < rows; r++) {
        char line[300], question[30];
        snprintf(question, sizeof question, "  Row %d: ", r + 1);
        while (1) {
            read_line(question, line, sizeof line);
            if (read_row(line, dense_a[r], cols)) {
                break;
            }
            printf("  Please type exactly %d whole numbers from -999 to 999.\n", cols);
        }
    }
    free_sparse(a);
    if (!from_dense(a, dense_a, rows, cols)) {
        printf("Out of memory.\n");
        return 0;
    }
    print_triples("A", a);
    print_table(a);
    print_memory(a);
    return 1;
}

void transpose_choice(const Sparse *a)
{
    Sparse s, f;
    long simple_steps, fast_steps;
    if (!simple_transpose(a, &s, &simple_steps)) {
        printf("Out of memory.\n");
        return;
    }
    if (!fast_transpose(a, &f, &fast_steps)) {
        printf("Out of memory.\n");
        free_sparse(&s);
        return;
    }
    print_triples("A turned (transposed)", &f);
    print_table(&f);
    printf("  Steps: simple way %ld (%d columns x %d triples), fast way %ld.\n",
           simple_steps, a->cols, a->count, fast_steps);

    to_dense(a, dense_c);
    int ok = s.count == f.count;
    for (int k = 0; ok && k < f.count; k++) {
        ok = before(&s.t[k], &f.t[k]) == 0 && s.t[k].value == f.t[k].value;
    }
    to_dense(&f, dense_d);
    for (int r = 0; ok && r < a->rows; r++) {
        for (int c = 0; c < a->cols; c++) {
            if (dense_c[r][c] != dense_d[c][r]) {
                ok = 0;
            }
        }
    }
    printf("  Check: both ways give the same triples, and they match the full table: %s\n",
           ok ? "yes." : "NO.");
    free_sparse(&s);
    free_sparse(&f);
}

void add_multiply_choice(const Sparse *a)
{
    int percent = ask_whole("\nPercent of squares not 0 in the random B (0 to 100, Enter for 15): ",
                            0, 100, 15);
    Sparse b, sum, bt, product;
    long steps;

    /* B the same size as A for adding */
    random_dense(dense_b, a->rows, a->cols, percent);
    if (!from_dense(&b, dense_b, a->rows, a->cols)) {
        printf("Out of memory.\n");
        return;
    }
    print_triples("B", &b);
    print_table(&b);
    if (add(a, &b, &sum)) {
        print_triples("A + B", &sum);
        print_table(&sum);
        to_dense(a, dense_c);
        for (int r = 0; r < a->rows; r++) {
            for (int c = 0; c < a->cols; c++) {
                dense_c[r][c] += dense_b[r][c];
            }
        }
        to_dense(&sum, dense_d);
        printf("  Check against adding the full tables: %s\n",
               same_dense(dense_c, dense_d, a->rows, a->cols) ? "the same." : "DIFFERENT.");
        free_sparse(&sum);
    }

    /* A x B needs B to have as many rows as A has columns: use B turned */
    if (!fast_transpose(&b, &bt, &steps)) {
        printf("Out of memory.\n");
        free_sparse(&b);
        return;
    }
    if (multiply(a, &bt, &product)) {
        print_triples("A x (B turned)", &product);
        print_table(&product);
        to_dense(a, dense_c);
        to_dense(&bt, dense_b);
        for (int r = 0; r < a->rows; r++) {
            for (int c = 0; c < bt.cols; c++) {
                long total = 0;
                for (int k = 0; k < a->cols; k++) {
                    total += (long)dense_c[r][k] * dense_b[k][c];
                }
                dense_d[r][c] = (int)total;
            }
        }
        static int got[MAX_SIDE][MAX_SIDE];
        to_dense(&product, got);
        printf("  Check against multiplying the full tables: %s\n",
               same_dense(dense_d, got, a->rows, bt.cols) ? "the same." : "DIFFERENT.");
        free_sparse(&product);
    } else {
        printf("Out of memory.\n");
    }
    free_sparse(&bt);
    free_sparse(&b);
}

int main(void)
{
    char line[100];
    unsigned seed = (unsigned)time(NULL) % 100000;
    read_line("Sparse matrices\nSeed number (Enter for a new one every time): ", line, sizeof line);
    long typed;
    char extra;
    if (line[0] != '\0') {
        if (sscanf(line, "%ld %c", &typed, &extra) == 1 && typed >= 0) {
            seed = (unsigned)typed;
        } else {
            printf("  That is not a seed number, so a new one is used.\n");
        }
    }
    srand(seed);
    printf("Using seed %u.\n", seed);

    Sparse a;
    random_dense(dense_a, 8, 10, 15);
    if (!from_dense(&a, dense_a, 8, 10)) {
        printf("Out of memory.\n");
        return 1;
    }
    printf("Starting with a random 8 x 10 matrix A.\n");
    print_triples("A", &a);
    print_table(&a);

    while (1) {
        printf("\n1. New random A\n");
        printf("2. Type A\n");
        printf("3. Transpose A two ways\n");
        printf("4. Add a random B to A, and multiply A by B turned\n");
        printf("5. Quit\n");
        read_line("Choice (Enter for 3): ", line, sizeof line);
        if (strcmp(line, "1") == 0) {
            random_choice(&a);
        } else if (strcmp(line, "2") == 0) {
            typed_choice(&a);
        } else if (line[0] == '\0' || strcmp(line, "3") == 0) {
            transpose_choice(&a);
        } else if (strcmp(line, "4") == 0) {
            add_multiply_choice(&a);
        } else if (strcmp(line, "5") == 0 || strcmp(line, "q") == 0) {
            free_sparse(&a);
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3, 4 or 5.\n");
        }
    }
}
