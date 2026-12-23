/*
 * Spreadsheet: a small spreadsheet in the terminal.
 *
 * The sheet has 8 columns (A to H) and 20 rows (1 to 20), like the top
 * left corner of Excel. Type a cell's name and what goes in it:
 *
 *     A1 Rent          a label (any text)
 *     B1 8500          a number
 *     A2 '2026         a label that looks like a number (the ' is not shown)
 *     B1               show what is in B1
 *     clear B1         empty a cell
 *
 * The sheet is printed again after every change.
 *
 * The sheet is a 2D array of structs: sheet->cell[row][col]. The name
 * "B7" becomes col = 'B' - 'A' = 1 and row = 7 - 1 = 6, so the program
 * counts from 0 but the person typing counts from 1.
 *
 * Every cell keeps exactly what was typed (its text), so it can be shown
 * again, and an enum says what kind of thing that text is.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra spreadsheet.c -o spreadsheet
 *     ./spreadsheet             (Windows PowerShell: .\spreadsheet.exe)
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

typedef enum { EMPTY, NUMBER, LABEL } Kind;

typedef struct {
    Kind kind;
    char text[TEXT_SIZE];   /* exactly what was typed */
    double value;           /* the number, for a NUMBER cell */
} Cell;

typedef struct {
    Cell cell[ROWS][COLS];
} Sheet;

/* ---------- cell names ---------- */

/* Read a cell name such as B7 or b7 at *p. On success, set *row and *col
 * (counting from 0), move *p past the name and return 1. Otherwise leave
 * *p where it was and return 0. */
int read_cell_name(const char **p, int *row, int *col)
{
    const char *s = *p;
    char letter = (char)toupper((unsigned char)*s);
    if (letter < 'A' || letter >= 'A' + COLS) {
        return 0;
    }
    s++;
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

/* Put text into a cell. Empty text empties the cell. Returns 1 if it
 * worked, or 0 with the reason in message. */
int set_cell(Sheet *s, int row, int col, const char *text, char *message)
{
    Cell *c = &s->cell[row][col];
    if (strlen(text) >= TEXT_SIZE) {
        snprintf(message, MESSAGE_SIZE, "  That is too long: a cell holds up to %d characters.",
                 TEXT_SIZE - 1);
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
    } else if (number) {
        c->kind = NUMBER;
        c->value = v;
    } else {
        c->kind = LABEL;
        c->value = 0;
    }
    strcpy(c->text, text);
    return 1;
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
    if (c->kind == NUMBER) {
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
    printf("  B1            show what is in a cell\n");
    printf("  clear B1      empty a cell\n");
    printf("  show          print the sheet again\n");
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

int main(void)
{
    static Sheet sheet;   /* static: starts with every cell EMPTY */
    char line[LINE_SIZE];

    printf("Spreadsheet: %d columns (A to %c) and %d rows.\n", COLS, 'A' + COLS - 1, ROWS);
    printf("Type a cell and what goes in it, such as \"A1 Rent\" or \"B1 8500\". Type help for more.\n");
    print_sheet(&sheet);
    while (1) {
        if (!read_line("\n> ", line, sizeof line) || !do_command(&sheet, line)) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
