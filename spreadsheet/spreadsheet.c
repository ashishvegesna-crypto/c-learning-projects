/*
 * Spreadsheet: a small spreadsheet in the terminal.
 *
 * The sheet has 8 columns (A to H) and 20 rows (1 to 20), like the top
 * left corner of Excel. Type a cell's name and what goes in it:
 *
 *     A1 Rent          a label (any text)
 *     B1 8500          a number
 *     A2 '2026         a label that looks like a number (the ' is not shown)
 *     C1 =B1*12        a formula, worked out from other cells
 *     B9 =SUM(B1:B8)   the total of a range of cells (also AVG, MIN,
 *                      MAX and COUNT)
 *     B1               show what is in B1
 *     clear B1         empty a cell
 *     copy C1 C2:C9    copy a cell, with its formula's cells moved along
 *     save, load       keep the sheet in spreadsheet.txt (or another file)
 *
 * The sheet is printed again after every change, with every formula
 * worked out again.
 *
 * The sheet is a 2D array of structs: sheet->cell[row][col]. The name
 * "B7" becomes col = 'B' - 'A' = 1 and row = 7 - 1 = 6, so the program
 * counts from 0 but the person typing counts from 1.
 *
 * Every cell keeps exactly what was typed (its text), so it can be shown
 * again, and an enum says what kind of thing that text is.
 *
 * A formula is read by a recursive descent parser: expression() reads
 * terms joined by + and -, term() reads factors joined by * and /, and
 * factor() reads a number, a cell, a function such as SUM(...), a minus
 * sign or a whole expression in ( ). Because * is read lower down,
 * =2+3*4 gives 14, as in maths.
 *
 * When a formula uses a cell that holds another formula, that one is
 * worked out first (cell_value calls the parser, which calls cell_value
 * again). Each formula is marked WORKING while it is being worked out,
 * so a circle such as A1 =B1 and B1 =A1 is found instead of going round
 * for ever, and DONE after, so no formula is worked out twice.
 *
 * Copying C1 =A1*B1 one row down gives C2 =A2*B2: every cell in the
 * formula moves by the same number of rows and columns. A $ keeps the
 * part after it fixed, so =A1*$B$1 copied down gives =A2*$B$1.
 *
 * The saved file has one line for each cell that is not empty, written
 * just as it would be typed ("B4 =SUM(B1:B3)"), so loading a file is the
 * same as typing its lines. They are typed into a spare sheet first,
 * which is copied over the real one only if every line was right.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra spreadsheet.c -o spreadsheet
 *     ./spreadsheet             (Windows PowerShell: .\spreadsheet.exe)
 *     ./spreadsheet example_budget.txt      (start with a saved sheet)
 */

#include <stdio.h>
#include <stdlib.h>   /* strtod */
#include <string.h>   /* strchr, strcspn, strlen, strcmp, strspn */
#include <ctype.h>    /* isdigit, isspace, toupper, tolower */
#include <math.h>     /* isfinite, fabs */

#define ROWS 20
#define COLS 8
#define WIDTH 8          /* characters shown for each cell */
#define TEXT_SIZE 61     /* up to 60 characters typed into one cell */
#define LINE_SIZE 200
#define MESSAGE_SIZE 300
#define NAME_SIZE 100    /* for a file name */
#define SAVE_FILE "spreadsheet.txt"

typedef enum { EMPTY, NUMBER, LABEL, FORMULA } Kind;

/* What can go wrong while working out a formula. */
typedef enum { NO_ERROR, ERR_DIV0, ERR_VALUE, ERR_CYCLE, ERR_NUM } Error;

static const char *ERROR_TEXT[] = {"", "#DIV/0", "#VALUE", "#CYCLE", "#NUM"};
static const char *ERROR_MEANING[] = {
    "", "a division by zero", "a label is used as a number",
    "the formula needs its own answer, through a circle of cells",
    "the answer is too big for a double"};

typedef enum { NOT_DONE, WORKING, DONE } State;

typedef struct {
    Kind kind;
    char text[TEXT_SIZE];   /* exactly what was typed */
    double value;           /* the number, or the answer of a formula */
    Error error;            /* for a formula: NO_ERROR, or what went wrong */
    State state;            /* used while the sheet is worked out */
} Cell;

typedef struct {
    Cell cell[ROWS][COLS];
    int changed;                 /* 1 if changed since it was saved or loaded */
    char file_name[NAME_SIZE];   /* where save and load go without a name */
} Sheet;

char *trim(char *s);

/* ---------- cell names ---------- */

/* Read a cell in a formula, such as B7, b7, $B7, B$7 or $B$7, at *p.
 * On success, set *row and *col (counting from 0), say in *fixed_row and
 * *fixed_col which parts have a $ (these two may be NULL), move *p past
 * the cell and return 1. Otherwise leave *p where it was and return 0. */
int read_reference(const char **p, int *row, int *col, int *fixed_row, int *fixed_col)
{
    const char *s = *p;
    int dollar_col = 0, dollar_row = 0;
    if (*s == '$') {
        dollar_col = 1;
        s++;
    }
    char letter = (char)toupper((unsigned char)*s);
    if (letter < 'A' || letter >= 'A' + COLS) {
        return 0;
    }
    s++;
    if (*s == '$') {
        dollar_row = 1;
        s++;
    }
    if (!isdigit((unsigned char)*s)) {
        return 0;
    }
    int number = 0;
    while (isdigit((unsigned char)*s)) {
        number = number * 10 + (*s - '0');
        if (number > ROWS) {
            return 0;
        }
        s++;
    }
    if (number < 1) {
        return 0;
    }
    *col = letter - 'A';
    *row = number - 1;
    if (fixed_row != NULL) {
        *fixed_row = dollar_row;
    }
    if (fixed_col != NULL) {
        *fixed_col = dollar_col;
    }
    *p = s;
    return 1;
}

/* Read a cell name with no $ in it, such as B7, at *p. */
int read_cell_name(const char **p, int *row, int *col)
{
    const char *s = *p;
    int fixed_row, fixed_col;
    if (!read_reference(&s, row, col, &fixed_row, &fixed_col) || fixed_row || fixed_col) {
        return 0;
    }
    *p = s;
    return 1;
}

/* Is the whole word a cell name? */
int parse_cell_name(const char *word, int *row, int *col)
{
    const char *p = word;
    return read_cell_name(&p, row, col) && *p == '\0';
}

/* Write the name of a cell, such as "B7", into out (at least 4 chars). */
void cell_name(int row, int col, char *out)
{
    sprintf(out, "%c%d", 'A' + col, row + 1);
}

/* ---------- formulas ---------- */

typedef struct {
    Sheet *sheet;          /* NULL: only check how the formula is written */
    const char *start;     /* the formula, from its = */
    const char *p;         /* the next character to read */
    const char *wrong;     /* where it is written wrongly, or NULL */
    const char *problem;   /* what is wrong there */
    Error error;           /* the first error met while working it out */
} Parser;

typedef enum { F_SUM, F_AVG, F_MIN, F_MAX, F_COUNT, FUNCTIONS } Function;

static const char *FUNCTION_NAME[FUNCTIONS] = {"SUM", "AVG", "MIN", "MAX", "COUNT"};

/* What a function collects from all the numbers it is given. */
typedef struct {
    double sum, min, max;
    int count;
} Totals;

double cell_value(Sheet *s, int row, int col, Error *error);
double expression(Parser *ps);

void skip_spaces(Parser *ps)
{
    while (*ps->p == ' ' || *ps->p == '\t') {
        ps->p++;
    }
}

/* Remember the first place where the formula is written wrongly. */
void written_wrongly(Parser *ps, const char *problem)
{
    if (ps->wrong == NULL) {
        ps->wrong = ps->p;
        ps->problem = problem;
    }
}

/* Remember the first error in working out the answer. */
void answer_error(Parser *ps, Error e)
{
    if (ps->error == NO_ERROR) {
        ps->error = e;
    }
}

void add_number(Totals *t, double v)
{
    if (t->count == 0 || v < t->min) {
        t->min = v;
    }
    if (t->count == 0 || v > t->max) {
        t->max = v;
    }
    t->sum += v;
    t->count++;
}

/* Add every number in the block of cells from one corner to the other.
 * Empty cells and labels are skipped, as in Excel. */
void add_range(Parser *ps, Totals *t, int r1, int c1, int r2, int c2)
{
    if (ps->sheet == NULL) {
        return;   /* only checking how it is written */
    }
    int top = r1 < r2 ? r1 : r2, bottom = r1 < r2 ? r2 : r1;
    int left = c1 < c2 ? c1 : c2, right = c1 < c2 ? c2 : c1;
    for (int r = top; r <= bottom; r++) {
        for (int c = left; c <= right; c++) {
            Kind kind = ps->sheet->cell[r][c].kind;
            if (kind == NUMBER || kind == FORMULA) {
                Error e = NO_ERROR;
                double v = cell_value(ps->sheet, r, c, &e);
                if (e != NO_ERROR) {
                    answer_error(ps, e);
                }
                add_number(t, v);
            }
        }
    }
}

/* One thing given to a function: a range such as A1:B5, or any
 * expression (which may be a single cell). */
void argument(Parser *ps, Totals *t)
{
    skip_spaces(ps);
    const char *begin = ps->p;
    int r1, c1, r2, c2;
    if (read_reference(&ps->p, &r1, &c1, NULL, NULL)) {
        skip_spaces(ps);
        if (*ps->p == ':') {
            ps->p++;
            skip_spaces(ps);
            if (!read_reference(&ps->p, &r2, &c2, NULL, NULL)) {
                written_wrongly(ps, "expected the cell at the other end of the range");
                return;
            }
            add_range(ps, t, r1, c1, r2, c2);
            return;
        }
    }
    ps->p = begin;   /* not a range: read it again as an expression */
    add_number(t, expression(ps));
}

/* The ( ... ) after a function's name, with things split by commas. */
double function_call(Parser *ps, Function f)
{
    Totals t = {0, 0, 0, 0};
    skip_spaces(ps);
    if (*ps->p != '(') {
        written_wrongly(ps, "expected ( after the name");
        return 0;
    }
    ps->p++;
    while (1) {
        argument(ps, &t);
        if (ps->wrong != NULL) {
            return 0;
        }
        skip_spaces(ps);
        if (*ps->p == ')') {
            ps->p++;
            break;
        }
        if (*ps->p != ',') {
            written_wrongly(ps, "expected , or )");
            return 0;
        }
        ps->p++;
    }
    switch (f) {
    case F_SUM:
        return t.sum;
    case F_AVG:
        if (t.count == 0) {
            answer_error(ps, ERR_DIV0);   /* the average of no numbers */
            return 0;
        }
        return t.sum / t.count;
    case F_MIN:
        return t.count > 0 ? t.min : 0;
    case F_MAX:
        return t.count > 0 ? t.max : 0;
    default:
        return t.count;
    }
}

/* A number such as 12 or 0.5, a cell, a function, -factor, +factor or
 * (expression). */
double factor(Parser *ps)
{
    skip_spaces(ps);
    char ch = *ps->p;
    int row, col;

    /* Two letters or more in a row: the name of a function. */
    if (isalpha((unsigned char)ch) && isalpha((unsigned char)ps->p[1])) {
        const char *begin = ps->p;
        char name[10];
        int n = 0;
        while (isalpha((unsigned char)*ps->p)) {
            if (n < (int)sizeof name - 1) {
                name[n++] = (char)toupper((unsigned char)*ps->p);
            }
            ps->p++;
        }
        name[n] = '\0';
        if (strcmp(name, "AVERAGE") == 0) {
            strcpy(name, "AVG");
        }
        for (int f = 0; f < FUNCTIONS; f++) {
            if (strcmp(name, FUNCTION_NAME[f]) == 0) {
                return function_call(ps, (Function)f);
            }
        }
        ps->p = begin;
        written_wrongly(ps, "no such function: use SUM, AVG, MIN, MAX or COUNT");
        return 0;
    }

    if (ch == '-' || ch == '+') {
        ps->p++;
        double v = factor(ps);
        return ch == '-' ? -v : v;
    }
    if (ch == '(') {
        ps->p++;
        double v = expression(ps);
        skip_spaces(ps);
        if (*ps->p != ')') {
            written_wrongly(ps, "expected )");
            return 0;
        }
        ps->p++;
        return v;
    }
    if (isdigit((unsigned char)ch) || ch == '.') {
        /* Find where the number ends, then let strtod read it. */
        const char *begin = ps->p;
        int digits = 0;
        while (isdigit((unsigned char)*ps->p)) {
            ps->p++;
            digits++;
        }
        if (*ps->p == '.') {
            ps->p++;
            while (isdigit((unsigned char)*ps->p)) {
                ps->p++;
                digits++;
            }
        }
        if (digits == 0) {
            ps->p = begin;
            written_wrongly(ps, "expected a digit with the point");
            return 0;
        }
        char number[TEXT_SIZE];
        size_t n = (size_t)(ps->p - begin);
        memcpy(number, begin, n);
        number[n] = '\0';
        return strtod(number, NULL);
    }
    if (read_reference(&ps->p, &row, &col, NULL, NULL)) {
        skip_spaces(ps);
        if (*ps->p == ':') {
            written_wrongly(ps, "a range such as A1:A5 only goes in SUM, AVG, MIN, MAX or COUNT");
            return 0;
        }
        if (ps->sheet == NULL) {
            return 0;   /* only checking: the value does not matter */
        }
        Error e = NO_ERROR;
        double v = cell_value(ps->sheet, row, col, &e);
        if (e != NO_ERROR) {
            answer_error(ps, e);
        }
        return v;
    }
    if (isalpha((unsigned char)ch)) {
        written_wrongly(ps, "expected a cell from A1 to H20");
    } else if (ch == '\0') {
        written_wrongly(ps, "the formula ends too soon");
    } else {
        written_wrongly(ps, "expected a number, a cell or (");
    }
    return 0;
}

/* Factors joined by * and /. */
double term(Parser *ps)
{
    double v = factor(ps);
    while (1) {
        skip_spaces(ps);
        char op = *ps->p;
        if (op != '*' && op != '/') {
            return v;
        }
        ps->p++;
        double right = factor(ps);
        if (op == '*') {
            v *= right;
        } else if (right == 0) {
            answer_error(ps, ERR_DIV0);
            v = 0;
        } else {
            v /= right;
        }
    }
}

/* Terms joined by + and -. */
double expression(Parser *ps)
{
    double v = term(ps);
    while (1) {
        skip_spaces(ps);
        char op = *ps->p;
        if (op != '+' && op != '-') {
            return v;
        }
        ps->p++;
        double right = term(ps);
        v = op == '+' ? v + right : v - right;
    }
}

/* Read a whole formula (the text after its =). */
double whole_formula(Parser *ps)
{
    double v = expression(ps);
    skip_spaces(ps);
    if (*ps->p != '\0') {
        written_wrongly(ps, "expected + - * / or the end");
    }
    return v;
}

/* Check how a formula is written, without working it out. Returns 1 if
 * it is fine, or 0 with a message that points at the mistake. */
int check_formula(const char *text, char *message)
{
    Parser ps = {NULL, text, text + 1, NULL, NULL, NO_ERROR};
    whole_formula(&ps);
    if (ps.wrong == NULL) {
        return 1;
    }
    snprintf(message, MESSAGE_SIZE, "  %s\n  %*s^ %s", text, (int)(ps.wrong - text), "",
             ps.problem);
    return 0;
}

/* The value of a cell, for a formula that uses it. An empty cell counts
 * as 0. A formula is worked out the first time it is needed. */
double cell_value(Sheet *s, int row, int col, Error *error)
{
    Cell *c = &s->cell[row][col];
    if (c->kind == EMPTY) {
        return 0;
    }
    if (c->kind == LABEL) {
        *error = ERR_VALUE;
        return 0;
    }
    if (c->kind == NUMBER) {
        return c->value;
    }
    if (c->state == WORKING) {
        *error = ERR_CYCLE;   /* we came back to a formula not yet done */
        return 0;
    }
    if (c->state == NOT_DONE) {
        c->state = WORKING;
        Parser ps = {s, c->text, c->text + 1, NULL, NULL, NO_ERROR};
        double v = whole_formula(&ps);
        if (ps.error == NO_ERROR && !isfinite(v)) {
            ps.error = ERR_NUM;
        }
        c->error = ps.error;
        c->value = ps.error == NO_ERROR ? v : 0;
        c->state = DONE;
    }
    if (c->error != NO_ERROR) {
        *error = c->error;
    }
    return c->value;
}

/* Work out every formula on the sheet again. */
void recalculate(Sheet *s)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            s->cell[r][c].state = NOT_DONE;
        }
    }
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (s->cell[r][c].kind == FORMULA) {
                Error e = NO_ERROR;
                cell_value(s, r, c, &e);
            }
        }
    }
}

/* ---------- putting things into cells ---------- */

/* Is the text a whole number or a decimal, such as 42, -3.5 or 1e6?
 * Only these characters are allowed, so strtod cannot read words such
 * as "inf" or hexadecimal such as 0x1A. Returns 1 for a number, 0 for
 * text that is not a number, and -1 for a number too big for a double
 * (such as 1e999). */
int is_number(const char *text, double *value)
{
    if (text[0] == '\0' || text[strspn(text, "0123456789.+-eE")] != '\0') {
        return 0;
    }
    char *end;
    double v = strtod(text, &end);
    if (end == text || *end != '\0') {
        return 0;
    }
    if (!isfinite(v)) {
        return -1;
    }
    *value = v;
    return 1;
}

/* Put text into a cell and work out the sheet again. Empty text empties
 * the cell, and text starting with = is a formula. Returns 1 if it
 * worked, or 0 with the reason in message (and the cell as it was). */
int set_cell(Sheet *s, int row, int col, const char *text, char *message)
{
    Cell *c = &s->cell[row][col];
    if (strlen(text) >= TEXT_SIZE) {
        snprintf(message, MESSAGE_SIZE, "  That is too long: a cell holds up to %d characters.",
                 TEXT_SIZE - 1);
        return 0;
    }
    if (text[0] == '=' && !check_formula(text, message)) {
        return 0;
    }
    double v;
    int number = is_number(text, &v);
    if (number < 0) {
        snprintf(message, MESSAGE_SIZE, "  That number is too big for a cell.");
        return 0;
    }
    if (text[0] == '\0') {
        c->kind = EMPTY;
        c->value = 0;
    } else if (text[0] == '=') {
        c->kind = FORMULA;
    } else if (number) {
        c->kind = NUMBER;
        c->value = v;
    } else {
        c->kind = LABEL;
        c->value = 0;
    }
    c->error = NO_ERROR;
    strcpy(c->text, text);
    s->changed = 1;
    recalculate(s);
    return 1;
}

/* ---------- copying ---------- */

/* Write the formula text again with every cell moved down by `down` rows
 * and right by `across` columns, except the parts after a $. Returns 1
 * if it worked, or 0 with the reason in message if a cell would move off
 * the sheet or the formula would get too long. */
int move_formula(const char *text, int down, int across, char *out, char *message)
{
    size_t n = 0;
    const char *p = text;
    while (*p != '\0') {
        char piece[TEXT_SIZE];
        const char *begin = p;
        int row, col, fixed_row, fixed_col;
        /* A cell starts a word: the "A" inside "MAX" is not a cell. */
        int word_start = p == text || !isalnum((unsigned char)p[-1]);
        if (word_start && read_reference(&p, &row, &col, &fixed_row, &fixed_col)
            && !isalnum((unsigned char)*p)) {
            int new_row = fixed_row ? row : row + down;
            int new_col = fixed_col ? col : col + across;
            if (new_row < 0 || new_row >= ROWS || new_col < 0 || new_col >= COLS) {
                snprintf(message, MESSAGE_SIZE, "  The cell %.*s in %s would move off the sheet.",
                         (int)(p - begin), begin, text);
                return 0;
            }
            snprintf(piece, sizeof piece, "%s%c%s%d", fixed_col ? "$" : "", 'A' + new_col,
                     fixed_row ? "$" : "", new_row + 1);
        } else {
            /* Not a cell: copy a whole word (such as SUM), or one character. */
            p = begin;
            size_t length = 1;
            if (isalnum((unsigned char)*p)) {
                length = strspn(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");
            }
            memcpy(piece, p, length);
            piece[length] = '\0';
            p += length;
        }
        if (n + strlen(piece) >= TEXT_SIZE) {
            snprintf(message, MESSAGE_SIZE, "  The copy of %s would be longer than %d characters.",
                     text, TEXT_SIZE - 1);
            return 0;
        }
        strcpy(out + n, piece);
        n += strlen(piece);
    }
    out[n] = '\0';
    return 1;
}

/* What a copy of the cell at (row, col) put at (to_row, to_col) holds.
 * Returns 1 if it worked, or 0 with the reason in message. */
int copied_text(const Sheet *s, int row, int col, int to_row, int to_col, char *out,
                char *message)
{
    const Cell *c = &s->cell[row][col];
    if (c->kind != FORMULA) {
        strcpy(out, c->text);   /* numbers and labels stay as they are */
        return 1;
    }
    return move_formula(c->text, to_row - row, to_col - col, out, message);
}

/* Copy one cell into every cell of a block. Nothing changes unless every
 * copy works. Returns how many cells were changed, or -1. */
int copy_cell(Sheet *s, int row, int col, int r1, int c1, int r2, int c2, char *message)
{
    char text[TEXT_SIZE];
    int top = r1 < r2 ? r1 : r2, bottom = r1 < r2 ? r2 : r1;
    int left = c1 < c2 ? c1 : c2, right = c1 < c2 ? c2 : c1;
    for (int pass = 1; pass <= 2; pass++) {   /* first check them all, then copy */
        for (int r = top; r <= bottom; r++) {
            for (int c = left; c <= right; c++) {
                if (!copied_text(s, row, col, r, c, text, message)) {
                    return -1;
                }
                if (pass == 2 && !set_cell(s, r, c, text, message)) {
                    return -1;
                }
            }
        }
    }
    return (bottom - top + 1) * (right - left + 1);
}

/* ---------- saving and loading ---------- */

/* Save every cell that is not empty, one on each line. Returns how many
 * cells were saved, or -1 with the reason in message. */
int save_sheet(Sheet *s, const char *file_name, char *message)
{
    FILE *f = fopen(file_name, "w");
    if (f == NULL) {
        snprintf(message, MESSAGE_SIZE, "  Could not write %s.", file_name);
        return -1;
    }
    int saved = 0;
    fprintf(f, "# Spreadsheet: one cell on each line, as it would be typed\n");
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (s->cell[r][c].kind != EMPTY) {
                char name[8];
                cell_name(r, c, name);
                fprintf(f, "%s %s\n", name, s->cell[r][c].text);
                saved++;
            }
        }
    }
    int failed = ferror(f);
    if (fclose(f) != 0 || failed) {
        snprintf(message, MESSAGE_SIZE, "  Something went wrong while writing %s.", file_name);
        return -1;
    }
    s->changed = 0;
    return saved;
}

/* Load a saved sheet. Lines starting with # and empty lines are skipped.
 * Returns 1 if it worked, -1 if the file cannot be opened, or 0 if a
 * line is wrong (with the reason in message). The sheet changes only
 * when it worked. */
int load_sheet(Sheet *s, const char *file_name, char *message)
{
    static Sheet spare;   /* static: a Sheet is too big to copy around freely */
    memset(&spare, 0, sizeof spare);
    FILE *f = fopen(file_name, "r");
    if (f == NULL) {
        snprintf(message, MESSAGE_SIZE, "  Could not open %s.", file_name);
        return -1;
    }
    char line[LINE_SIZE];
    int number = 0;
    while (fgets(line, sizeof line, f) != NULL) {
        number++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            snprintf(message, MESSAGE_SIZE, "  Line %d of %s is too long.", number, file_name);
            fclose(f);
            return 0;
        }
        line[strcspn(line, "\r\n")] = '\0';
        char *text = trim(line);
        if (text[0] == '\0' || text[0] == '#') {
            continue;
        }
        char word[LINE_SIZE], why[MESSAGE_SIZE];
        size_t n = strcspn(text, " \t");
        memcpy(word, text, n);
        word[n] = '\0';
        int row, col;
        if (!parse_cell_name(word, &row, &col)) {
            snprintf(message, MESSAGE_SIZE, "  Line %d of %s does not start with a cell: %.60s",
                     number, file_name, text);
            fclose(f);
            return 0;
        }
        if (!set_cell(&spare, row, col, trim(text + n), why)) {
            snprintf(message, MESSAGE_SIZE, "  Line %d of %.60s is wrong:\n%.200s", number, file_name,
                     why);
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    memcpy(s->cell, spare.cell, sizeof s->cell);
    s->changed = 0;
    return 1;
}

/* Keep a file name for the next save and load without a name. */
void remember_file_name(Sheet *s, const char *file_name)
{
    if (file_name != s->file_name) {   /* copying a string onto itself is not allowed */
        snprintf(s->file_name, sizeof s->file_name, "%s", file_name);
    }
}

/* ---------- showing the sheet ---------- */

/* Remove zeros at the end of a decimal: "2.50" -> "2.5", "8.00" -> "8". */
void strip_zeros(char *s)
{
    if (strchr(s, '.') == NULL || strchr(s, 'e') != NULL) {
        return;
    }
    size_t n = strlen(s);
    while (n > 0 && s[n - 1] == '0') {
        s[--n] = '\0';
    }
    if (n > 0 && s[n - 1] == '.') {
        s[--n] = '\0';
    }
}

/* Write a number so it fits in WIDTH characters: with up to 2 decimals
 * if there is room, then fewer, then as 1.2e+09, and ######## if even
 * that does not fit. */
void format_number(double v, char *out)
{
    char buffer[400];
    if (fabs(v) < 0.005) {
        v = 0;   /* so a tiny number is not shown as "-0" */
    }
    for (int decimals = 2; decimals >= 0; decimals--) {
        snprintf(buffer, sizeof buffer, "%.*f", decimals, v);
        strip_zeros(buffer);
        if (strlen(buffer) <= WIDTH) {
            strcpy(out, buffer);
            return;
        }
    }
    for (int decimals = 2; decimals >= 0; decimals--) {
        snprintf(buffer, sizeof buffer, "%.*e", decimals, v);
        if (strlen(buffer) <= WIDTH) {
            strcpy(out, buffer);
            return;
        }
    }
    memset(out, '#', WIDTH);
    out[WIDTH] = '\0';
}

/* Print one cell in its column: numbers on the right, labels on the
 * left and cut to the width of the column. */
void print_cell(const Cell *c)
{
    char shown[WIDTH + 1];
    if (c->kind == FORMULA && c->error != NO_ERROR) {
        printf(" %*s", WIDTH, ERROR_TEXT[c->error]);
    } else if (c->kind == NUMBER || c->kind == FORMULA) {
        format_number(c->value, shown);
        printf(" %*s", WIDTH, shown);
    } else if (c->kind == LABEL) {
        const char *text = c->text[0] == '\'' ? c->text + 1 : c->text;
        printf(" %-*.*s", WIDTH, WIDTH, text);
    } else {
        printf(" %*s", WIDTH, "");
    }
}

/* The last row with something in it (counting from 1), or 0. */
int last_used_row(const Sheet *s)
{
    for (int r = ROWS - 1; r >= 0; r--) {
        for (int c = 0; c < COLS; c++) {
            if (s->cell[r][c].kind != EMPTY) {
                return r + 1;
            }
        }
    }
    return 0;
}

/* Print the sheet down to the last row in use (at least 5 rows). */
void print_sheet(const Sheet *s)
{
    int rows = last_used_row(s);
    if (rows < 5) {
        rows = 5;
    }
    printf("\n   ");
    for (int c = 0; c < COLS; c++) {
        printf(" %*c", WIDTH, 'A' + c);
    }
    printf("\n");
    for (int r = 0; r < rows; r++) {
        printf("%3d", r + 1);
        for (int c = 0; c < COLS; c++) {
            print_cell(&s->cell[r][c]);
        }
        printf("\n");
    }
    if (rows < ROWS) {
        printf("    (rows %d to %d are empty)\n", rows + 1, ROWS);
    }
}

/* Say what is in one cell. */
void show_cell(const Sheet *s, int row, int col)
{
    char name[8];
    const Cell *c = &s->cell[row][col];
    cell_name(row, col, name);
    if (c->kind == EMPTY) {
        printf("  %s is empty.\n", name);
    } else if (c->kind == NUMBER) {
        printf("  %s holds the number %.10g.\n", name, c->value);
    } else if (c->kind == FORMULA && c->error != NO_ERROR) {
        printf("  %s holds the formula %s, which gives %s (%s).\n", name, c->text,
               ERROR_TEXT[c->error], ERROR_MEANING[c->error]);
    } else if (c->kind == FORMULA) {
        printf("  %s holds the formula %s, which gives %.10g.\n", name, c->text, c->value);
    } else {
        printf("  %s holds the label \"%s\".\n", name,
               c->text[0] == '\'' ? c->text + 1 : c->text);
    }
}

/* ---------- commands ---------- */

void print_help(void)
{
    printf("\nCommands:\n");
    printf("  B1 8500       put a number in a cell\n");
    printf("  A1 Rent       put a label (text) in a cell\n");
    printf("  A2 '2026      a label that looks like a number\n");
    printf("  C1 =B1*12     a formula with numbers, cells, + - * / and ( )\n");
    printf("  B9 =SUM(B1:B8)  the total of a range; also AVG, MIN, MAX and COUNT,\n");
    printf("                such as =MAX(B1:B8, 100) or =AVG(B1, B3, C1:C4)\n");
    printf("  B1            show what is in a cell\n");
    printf("  clear B1      empty a cell\n");
    printf("  copy C1 C2:C9 copy C1 into C2 to C9, with the cells in its formula\n");
    printf("                moved along (a $ keeps a column or row fixed: $B$1)\n");
    printf("  show          print the sheet again\n");
    printf("  save          save the sheet in %s (or: save budget.txt)\n", SAVE_FILE);
    printf("  load          load it again (or: load budget.txt)\n");
    printf("  help or ?     this list\n");
    printf("  quit or q     stop\n");
    printf("Columns go from A to H and rows from 1 to %d. Capitals do not matter.\n", ROWS);
}

int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

/* Remove spaces at both ends of a string, in place. */
char *trim(char *s)
{
    while (isspace((unsigned char)*s)) {
        s++;
    }
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[--n] = '\0';
    }
    return s;
}

/* Read "B3" or a block such as "B3:H3" (the whole word). */
int parse_block(const char *word, int *r1, int *c1, int *r2, int *c2)
{
    const char *p = word;
    if (!read_cell_name(&p, r1, c1)) {
        return 0;
    }
    if (*p == '\0') {
        *r2 = *r1;
        *c2 = *c1;
        return 1;
    }
    if (*p != ':') {
        return 0;
    }
    p++;
    return read_cell_name(&p, r2, c2) && *p == '\0';
}

void do_copy(Sheet *s, const char *rest)
{
    char from[LINE_SIZE], to[LINE_SIZE], extra[2];
    int row, col, r1, c1, r2, c2;
    char message[MESSAGE_SIZE];
    if (sscanf(rest, "%199s %199s %1s", from, to, extra) != 2) {
        printf("  Copy needs a cell and where it goes, such as: copy C1 C2:C9\n");
    } else if (!parse_cell_name(from, &row, &col)) {
        printf("  \"%s\" is not a cell. Copy one cell, such as: copy C1 C2:C9\n", from);
    } else if (!parse_block(to, &r1, &c1, &r2, &c2)) {
        printf("  \"%s\" is not a cell or a block of cells such as C2:C9.\n", to);
    } else {
        int changed = copy_cell(s, row, col, r1, c1, r2, c2, message);
        if (changed < 0) {
            printf("%s Nothing was copied.\n", message);
        } else {
            print_sheet(s);
            printf("  Copied %s to %d cell%s.\n", from, changed, changed == 1 ? "" : "s");
        }
    }
}

void do_save(Sheet *s, const char *rest)
{
    char message[MESSAGE_SIZE];
    const char *name = rest[0] != '\0' ? rest : s->file_name;
    if (strlen(name) >= NAME_SIZE) {
        printf("  That file name is too long.\n");
        return;
    }
    int saved = save_sheet(s, name, message);
    if (saved < 0) {
        printf("%s\n", message);
    } else {
        remember_file_name(s, name);
        printf("  Saved %d cell%s in %s.\n", saved, saved == 1 ? "" : "s", name);
    }
}

void do_load(Sheet *s, const char *rest)
{
    char message[MESSAGE_SIZE];
    const char *name = rest[0] != '\0' ? rest : s->file_name;
    if (strlen(name) >= NAME_SIZE) {
        printf("  That file name is too long.\n");
        return;
    }
    if (load_sheet(s, name, message) == 1) {
        remember_file_name(s, name);
        print_sheet(s);
        printf("  Loaded %s.\n", name);
    } else {
        printf("%s\n  The sheet is as it was.\n", message);
    }
}

/* Do one typed line. Returns 0 when it is time to stop. */
int do_command(Sheet *s, char *line)
{
    char *text = trim(line);
    if (text[0] == '\0') {
        return 1;
    }

    /* Split into the first word and the rest. */
    char word[LINE_SIZE];
    size_t n = strcspn(text, " \t");
    memcpy(word, text, n);
    word[n] = '\0';
    char *rest = trim(text + n);
    for (char *w = word; *w; w++) {
        *w = (char)tolower((unsigned char)*w);
    }

    int row, col;
    char message[MESSAGE_SIZE];

    if (strcmp(word, "quit") == 0 || strcmp(word, "q") == 0 || strcmp(word, "exit") == 0) {
        return 0;
    } else if (strcmp(word, "help") == 0 || strcmp(word, "?") == 0) {
        print_help();
    } else if (strcmp(word, "show") == 0) {
        print_sheet(s);
    } else if (strcmp(word, "copy") == 0) {
        do_copy(s, rest);
    } else if (strcmp(word, "save") == 0) {
        do_save(s, rest);
    } else if (strcmp(word, "load") == 0) {
        do_load(s, rest);
    } else if (strcmp(word, "clear") == 0) {
        if (rest[0] == '\0') {
            printf("  Which cell? For example: clear B3\n");
        } else if (!parse_cell_name(rest, &row, &col)) {
            printf("  \"%s\" is not a cell. Cells go from A1 to %c%d.\n", rest, 'A' + COLS - 1, ROWS);
        } else {
            set_cell(s, row, col, "", message);
            print_sheet(s);
        }
    } else if (parse_cell_name(word, &row, &col)) {
        if (rest[0] == '\0') {
            show_cell(s, row, col);
        } else if (set_cell(s, row, col, rest, message)) {
            print_sheet(s);
        } else {
            printf("%s\n", message);
        }
    } else if (isalpha((unsigned char)word[0]) && isdigit((unsigned char)word[1])) {
        printf("  There is no cell %c%s. Columns go from A to %c and rows from 1 to %d.\n",
               toupper((unsigned char)word[0]), word + 1, 'A' + COLS - 1, ROWS);
    } else {
        printf("  I don't know \"%s\". Type help for the commands.\n", word);
    }
    return 1;
}

int main(int argc, char *argv[])
{
    static Sheet sheet;   /* static: starts with every cell EMPTY */
    char line[LINE_SIZE], message[MESSAGE_SIZE];
    remember_file_name(&sheet, SAVE_FILE);

    printf("Spreadsheet: %d columns (A to %c) and %d rows.\n", COLS, 'A' + COLS - 1, ROWS);
    printf("Type a cell and what goes in it, such as \"A1 Rent\" or \"B1 8500\". Type help for more.\n");
    if (argc > 2) {
        printf("  Only one file can be loaded: %s is used.\n", argv[1]);
    }
    if (argc > 1 && strlen(argv[1]) >= NAME_SIZE) {
        printf("  That file name is too long, so the sheet starts empty.\n");
    } else if (argc > 1) {
        int loaded = load_sheet(&sheet, argv[1], message);
        remember_file_name(&sheet, argv[1]);
        if (loaded == 1) {
            printf("  Loaded %s.\n", argv[1]);
        } else if (loaded < 0) {
            printf("  There is no %s yet, so the sheet starts empty. Save makes it.\n", argv[1]);
        } else {
            printf("%s\n  The sheet starts empty.\n", message);
        }
    }
    print_sheet(&sheet);
    while (1) {
        if (!read_line("\n> ", line, sizeof line) || !do_command(&sheet, line)) {
            break;
        }
    }
    if (sheet.changed) {
        printf("Save the changes in %s first? 1 for yes (Enter means no): ", sheet.file_name);
        if (read_line("", line, sizeof line) && strcmp(trim(line), "1") == 0) {
            do_save(&sheet, "");
        }
    }
    printf("Bye!\n");
    return 0;
}
