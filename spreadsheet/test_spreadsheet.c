/*
 * Tests for the spreadsheet.
 *
 * Like the other tests in this repository, this file #includes
 * spreadsheet.c, so it tests the very same functions the program uses.
 * spreadsheet.c has its own main(), so we rename it to
 * spreadsheet_main() before including it. The tests write their own
 * file, test_spreadsheet.txt, and remove it at the end.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_spreadsheet.c -o test_spreadsheet
 *     ./test_spreadsheet       (Windows PowerShell: .\test_spreadsheet.exe)
 * It exits with 0 if everything passed.
 */

#define main spreadsheet_main
#include "spreadsheet.c"
#undef main

#define TEST_FILE "test_spreadsheet.txt"

int checks = 0;
int failures = 0;

static Sheet sheet;   /* the sheet most tests work on */

/* Count one check, and say so if it fails. */
void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failures++;
        printf("  FAIL: %s\n", what);
    }
}

/* Two doubles are the same if they differ by less than a millionth. */
int same(double a, double b)
{
    return fabs(a - b) < 1e-6;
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

void empty_sheet(Sheet *s)
{
    memset(s, 0, sizeof *s);
    remember_file_name(s, SAVE_FILE);
}

/* Put text into a cell given by its name, such as put("B2", "=A1*2").
 * Returns what set_cell returns. */
int put(const char *name, const char *text)
{
    int row, col;
    char message[MESSAGE_SIZE];
    if (!parse_cell_name(name, &row, &col)) {
        printf("  (test problem: %s is not a cell)\n", name);
        exit(1);
    }
    return set_cell(&sheet, row, col, text, message);
}

Cell *at(const char *name)
{
    int row, col;
    parse_cell_name(name, &row, &col);
    return &sheet.cell[row][col];
}

/* Is the cell a formula (or number) with this answer and no error? */
int gives(const char *name, double value)
{
    Cell *c = at(name);
    return (c->kind == FORMULA || c->kind == NUMBER) && c->error == NO_ERROR
           && same(c->value, value);
}

int gives_error(const char *name, Error e)
{
    return at(name)->kind == FORMULA && at(name)->error == e;
}

/* Put a formula into A1 and return its answer (or -12345 if refused). */
double answer(const char *formula)
{
    empty_sheet(&sheet);
    put("B1", "10");
    put("B2", "4");
    put("B3", "Label");
    if (!put("A1", formula)) {
        return -12345;
    }
    return at("A1")->value;
}

void test_cell_names(void)
{
    int row, col, fixed_row, fixed_col;
    check(parse_cell_name("A1", &row, &col) && row == 0 && col == 0, "A1 is row 0, column 0");
    check(parse_cell_name("h20", &row, &col) && row == 19 && col == 7, "h20 is the last cell");
    check(parse_cell_name("C12", &row, &col) && row == 11 && col == 2, "C12");
    const char *bad[] = {"I1", "A0", "A21", "A", "1A", "AA1", "A1x", "$A1", "A$1", "", "A100"};
    for (int i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        char what[60];
        snprintf(what, sizeof what, "\"%s\" is not a cell name", bad[i]);
        check(!parse_cell_name(bad[i], &row, &col), what);
    }
    const char *p = "$B$7+1";
    check(read_reference(&p, &row, &col, &fixed_row, &fixed_col) && row == 6 && col == 1
          && fixed_row && fixed_col && *p == '+', "$B$7 in a formula, both parts fixed");
    p = "b$3";
    check(read_reference(&p, &row, &col, &fixed_row, &fixed_col) && !fixed_col && fixed_row,
          "b$3 has only the row fixed");
    p = "$Z1";
    check(!read_reference(&p, &row, &col, &fixed_row, &fixed_col) && *p == '$',
          "$Z1 is refused and nothing is read");
    char name[8];
    cell_name(19, 7, name);
    check(strcmp(name, "H20") == 0, "the name of row 19, column 7 is H20");
}

void test_numbers_and_labels(void)
{
    double v;
    check(is_number("42", &v) == 1 && v == 42, "42 is a number");
    check(is_number("-3.5", &v) == 1 && v == -3.5, "-3.5 is a number");
    check(is_number("1e6", &v) == 1 && v == 1e6, "1e6 is a number");
    check(is_number("inf", &v) == 0, "inf is not a number");
    check(is_number("0x1A", &v) == 0, "0x1A is not a number");
    check(is_number("1-2", &v) == 0, "1-2 is not a number");
    check(is_number("1e999", &v) == -1, "1e999 is a number too big for a double");

    empty_sheet(&sheet);
    check(put("A1", "Rent") && at("A1")->kind == LABEL, "Rent is a label");
    check(put("A2", "'2026") && at("A2")->kind == LABEL, "'2026 is a label");
    check(put("B1", "8500") && at("B1")->kind == NUMBER && at("B1")->value == 8500, "8500 is a number");
    check(!put("B1", "1e999") && at("B1")->value == 8500, "1e999 is refused and B1 is kept");
    char long_text[TEXT_SIZE + 5];
    memset(long_text, 'x', sizeof long_text - 1);
    long_text[sizeof long_text - 1] = '\0';
    check(!put("C1", long_text) && at("C1")->kind == EMPTY, "61 characters are too many");
    long_text[TEXT_SIZE - 1] = '\0';
    check(put("C1", long_text) && at("C1")->kind == LABEL, "60 characters fit");
    check(put("B1", "") && at("B1")->kind == EMPTY, "empty text empties a cell");

    char out[WIDTH + 1];
    struct { double v; const char *shown; } shown[] = {
        {8500, "8500"}, {2.5, "2.5"}, {1.0 / 3, "0.33"}, {-0.001, "0"}, {99999999, "99999999"},
        {123456789, "1.23e+08"}, {-123456789012.0, "-1.2e+11"}, {-140, "-140"}};
    for (int i = 0; i < (int)(sizeof shown / sizeof shown[0]); i++) {
        format_number(shown[i].v, out);
        char what[80];
        snprintf(what, sizeof what, "%g is shown as %s (got %s)", shown[i].v, shown[i].shown, out);
        check(strcmp(out, shown[i].shown) == 0 && strlen(out) <= WIDTH, what);
    }
}

void test_formulas(void)
{
    check(same(answer("=2+3*4"), 14), "=2+3*4 is 14");
    check(same(answer("=(2+3)*4"), 20), "=(2+3)*4 is 20");
    check(same(answer("=10-4-3"), 3), "=10-4-3 is 3 (from the left)");
    check(same(answer("=-(1+2)--3"), 0), "=-(1+2)--3 is 0");
    check(same(answer("=B1/B2"), 2.5), "=B1/B2 is 2.5");
    check(same(answer("= b1 * 2 + .5"), 20.5), "spaces, small letters and .5");
    check(same(answer("=B9+1"), 1), "an empty cell counts as 0");

    empty_sheet(&sheet);
    put("B1", "8500");
    put("C1", "=B1*12");
    put("C2", "=C1+1");
    check(gives("C2", 102001), "a formula that uses a formula");
    put("B1", "100");
    check(gives("C1", 1200) && gives("C2", 1201), "changing B1 changes C1 and C2");

    /* The order of the cells does not matter: H20 is worked out for A1. */
    empty_sheet(&sheet);
    put("A1", "=H20*2");
    put("H20", "=H19+1");
    put("H19", "4");
    check(gives("A1", 10), "a formula that uses cells further down");
}

void test_errors(void)
{
    empty_sheet(&sheet);
    put("B1", "5");
    put("B2", "Text");
    put("B3", "1e300");
    put("C1", "=B1/0");
    put("C2", "=B2+1");
    put("C3", "=B3*B3");
    put("C4", "=C1+1");
    check(gives_error("C1", ERR_DIV0), "=B1/0 is #DIV/0");
    check(gives_error("C2", ERR_VALUE), "a label in a formula is #VALUE");
    check(gives_error("C3", ERR_NUM), "1e300 * 1e300 is #NUM");
    check(gives_error("C4", ERR_DIV0), "a formula using an error cell has the same error");
    put("C1", "=B1/2");
    check(gives("C4", 3.5), "the error goes when the cell is fixed");

    empty_sheet(&sheet);
    put("A1", "=A1");
    check(gives_error("A1", ERR_CYCLE), "=A1 in A1 is #CYCLE");
    put("A1", "=B1+1");
    put("B1", "=C1+1");
    put("C1", "=A1+1");
    put("D1", "=C1");
    check(gives_error("A1", ERR_CYCLE) && gives_error("B1", ERR_CYCLE)
          && gives_error("C1", ERR_CYCLE), "a circle of 3 cells is #CYCLE");
    check(gives_error("D1", ERR_CYCLE), "a cell using the circle is #CYCLE too");
    put("C1", "7");
    check(gives("A1", 9) && gives("B1", 8) && gives("D1", 7), "breaking the circle mends it");
}

void test_written_wrongly(void)
{
    const char *bad[] = {"=", "=A1+", "=A1+*2", "=(1+2", "=1+2)", "=A21", "=I1", "=5 5",
                         "=.", "=x", "=2..5", "=B1:B3", "=TOTAL(B1)", "=SUM B1", "=SUM(B1:)",
                         "=SUM()", "=SUM(B1;B2)", "=SUM(B1,)", "=A1 B1", "=$A"};
    for (int i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        empty_sheet(&sheet);
        put("A1", "3");
        char what[60];
        snprintf(what, sizeof what, "%s is refused", bad[i]);
        check(!put("A1", bad[i]) && gives("A1", 3), what);
    }
    char message[MESSAGE_SIZE];
    check(!check_formula("=A1+*2", message) && strstr(message, "\n      ^ expected a number") != NULL,
          "the ^ points at the *");
    check(!check_formula("=(1+2", message) && strstr(message, "^ expected )") != NULL,
          "a missing ) is named");
    check(check_formula("=SUM(A1:B2, 3)*-(C1/$D$2)", message), "a long good formula is fine");
}

void test_functions(void)
{
    empty_sheet(&sheet);
    put("A1", "Rent");
    put("B1", "8500");
    put("B2", "3250.5");
    put("B3", "1200");
    put("C1", "=SUM(B1:B3)");
    put("C2", "=avg(B1:B3)");
    put("C3", "=MIN(B3:B1)");
    put("C4", "=MAX(B1:B3, 9000)");
    put("C5", "=COUNT(A1:B3)");
    put("C6", "=AVERAGE(B1, B3, 100)");
    put("C7", "=SUM(SUM(B1:B2)*2, -B3)");
    put("C8", "=SUM(B3:A1)*2");
    check(gives("C1", 12950.5), "SUM of a column");
    check(same(at("C2")->value, 12950.5 / 3), "AVG in small letters");
    check(gives("C3", 1200), "MIN of a range written bottom to top");
    check(gives("C4", 9000), "MAX of a range and a number");
    check(gives("C5", 3), "COUNT skips the label");
    check(gives("C6", 3266.6666667), "AVERAGE of three things");
    check(gives("C7", 22301), "SUM inside SUM");
    check(gives("C8", 25901), "a block from corner to corner, inside a bigger formula");

    put("D1", "=AVG(E1:E5)");
    put("D2", "=MIN(E1:E5)");
    put("D3", "=COUNT(E1:E5)");
    put("D4", "=SUM(D4:D5)");
    check(gives_error("D1", ERR_DIV0), "AVG of no numbers is #DIV/0");
    check(gives("D2", 0) && gives("D3", 0), "MIN and COUNT of no numbers are 0");
    check(gives_error("D4", ERR_CYCLE), "a SUM over itself is #CYCLE");
}

void test_copy(void)
{
    char out[TEXT_SIZE], message[MESSAGE_SIZE];
    check(move_formula("=B2*C2", 1, 0, out, message) && strcmp(out, "=B3*C3") == 0,
          "=B2*C2 one row down is =B3*C3");
    check(move_formula("=D2*$H$1", 3, 1, out, message) && strcmp(out, "=E5*$H$1") == 0,
          "$H$1 stays where it is");
    check(move_formula("=$A1+A$1", 2, 2, out, message) && strcmp(out, "=$A3+C$1") == 0,
          "$A1 keeps its column and A$1 its row");
    check(move_formula("=MAX(a1:b2)+AVG(C1)", 0, 1, out, message)
          && strcmp(out, "=MAX(B1:C2)+AVG(D1)") == 0, "function names are not cells");
    check(!move_formula("=B2*C2", -2, 0, out, message), "a cell above row 1 is refused");
    check(!move_formula("=G1+H1", 0, 1, out, message), "a cell right of H is refused");
    check(move_formula("=H1", 0, -7, out, message) && strcmp(out, "=A1") == 0, "H1 to A1");
    const char *full = "=B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2+B2";
    check(!move_formula(full, 8, 0, out, message), "a copy that gets too long is refused");

    empty_sheet(&sheet);
    put("H1", "0.18");
    put("B2", "10");
    put("C2", "3");
    put("B3", "250");
    put("C3", "2");
    put("D2", "=B2*C2");
    put("E2", "=D2*$H$1");
    put("A2", "Pen");
    int row, col;
    parse_cell_name("D2", &row, &col);
    check(copy_cell(&sheet, row, col, 2, 3, 3, 3, message) == 2, "copy D2 into D3:D4");
    check(gives("D3", 500) && strcmp(at("D4")->text, "=B4*C4") == 0, "the copies use their own rows");
    parse_cell_name("E2", &row, &col);
    check(copy_cell(&sheet, row, col, 2, 4, 2, 4, message) == 1 && gives("E3", 90),
          "the copy of E2 still uses H1");
    parse_cell_name("A2", &row, &col);
    check(copy_cell(&sheet, row, col, 0, 6, 1, 7, message) == 4 && strcmp(at("H2")->text, "Pen") == 0
          && at("G1")->kind == LABEL, "a label copied into a block of 4");
    parse_cell_name("D2", &row, &col);
    check(copy_cell(&sheet, row, col, 0, 0, 0, 3, message) < 0 && at("A1")->kind == EMPTY
          && strcmp(at("H1")->text, "Pen") == 0 && at("D1")->kind == EMPTY,
          "a copy off the sheet changes nothing at all");
}

/* Is every cell of two sheets the same? */
int same_sheets(const Sheet *a, const Sheet *b)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            const Cell *x = &a->cell[r][c], *y = &b->cell[r][c];
            if (x->kind != y->kind || strcmp(x->text, y->text) != 0 || x->error != y->error
                || !same(x->value, y->value)) {
                return 0;
            }
        }
    }
    return 1;
}

void test_save_and_load(void)
{
    static Sheet copy;
    char message[MESSAGE_SIZE];

    empty_sheet(&sheet);
    put("A1", "Item and price");
    put("A2", "'2026");
    put("B1", "8500");
    put("C1", "=SUM(B1:B3)/$B$1");
    put("H20", "=1/0");
    check(sheet.changed, "a change is marked");
    check(save_sheet(&sheet, TEST_FILE, message) == 5 && !sheet.changed, "5 cells are saved");
    empty_sheet(&copy);
    check(load_sheet(&copy, TEST_FILE, message) == 1 && same_sheets(&sheet, &copy) && !copy.changed,
          "the same sheet comes back");

    write_file(TEST_FILE, "# a comment\r\n\r\n  A1 5  \r\nB1 =A1*2\r\nC1 =SUM(A1:B1)");
    empty_sheet(&copy);
    check(load_sheet(&copy, TEST_FILE, message) == 1, "Windows line ends, spaces and no last line end");
    check(copy.cell[0][2].kind == FORMULA && same(copy.cell[0][2].value, 15), "and C1 is 15");

    const char *bad[] = {
        "A1 5\nhello there\n", "A1 5\nB1 =A1+\n", "Z9 4\n", "A1 1e999\n", "A21 4\n", "A1\n2\n",
        "A1 xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n"};
    for (int i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        write_file(TEST_FILE, bad[i]);
        empty_sheet(&copy);
        copy.cell[0][0].kind = NUMBER;   /* something to keep */
        copy.cell[0][0].value = 99;
        strcpy(copy.cell[0][0].text, "99");
        char what[60];
        snprintf(what, sizeof what, "bad file %d is refused and the sheet is kept", i + 1);
        check(load_sheet(&copy, TEST_FILE, message) == 0 && copy.cell[0][0].value == 99, what);
    }
    char too_long[LINE_SIZE + 50];
    memset(too_long, 'y', sizeof too_long - 2);
    memcpy(too_long, "A1 ", 3);
    too_long[sizeof too_long - 2] = '\n';
    too_long[sizeof too_long - 1] = '\0';
    write_file(TEST_FILE, too_long);
    check(load_sheet(&copy, TEST_FILE, message) == 0 && strstr(message, "too long") != NULL,
          "a line longer than 200 characters is refused");

    remove(TEST_FILE);
    check(load_sheet(&copy, TEST_FILE, message) == -1, "a missing file cannot be opened");

    empty_sheet(&copy);
    check(load_sheet(&copy, "example_budget.txt", message) == 1, "example_budget.txt loads");
    check(same(copy.cell[8][2].value, 11159) && same(copy.cell[8][4].value, 100)
          && same(copy.cell[3][3].value, -140), "and its totals are right");
}

int main(void)
{
    test_cell_names();
    test_numbers_and_labels();
    test_formulas();
    test_errors();
    test_written_wrongly();
    test_functions();
    test_copy();
    test_save_and_load();
    remove(TEST_FILE);

    printf("%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
