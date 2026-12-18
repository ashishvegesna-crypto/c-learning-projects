/* Day 7: check brackets with a stack
 *
 * Every ( [ { must be closed by the matching ) ] } in the right order:
 * "{ a[(1)] }" is fine, but "( ]" and "(()" are not. A stack solves this:
 * push each opening bracket, and at a closing bracket pop the top one and
 * check that the two match. Whatever is left on the stack at the end was
 * never closed.
 *
 * Give it a file name to check a C program, or no name to type lines:
 *
 *     ./day07_brackets day07_bst.c      (Windows: .\day07_brackets.exe day07_bst.c)
 *     ./day07_brackets
 *
 * Brackets inside "strings", 'c' characters and comments are skipped,
 * so printf("(") does not count as an opening bracket.
 *
 * Shows: a stack of structs, an enum for what kind of text we are in,
 *        reading a file or the keyboard with the same code (stdin is a FILE *).
 */

#include <stdio.h>

#define MAX_DEPTH 100

typedef struct {
    char bracket;
    int line;
    int column;
} Open;

typedef enum {
    CODE,             /* normal text, where brackets count */
    STRING,           /* inside "..." */
    CHARACTER,        /* inside '...' */
    LINE_COMMENT,     /* after // until the end of the line */
    BLOCK_COMMENT     /* between slash-star and star-slash */
} Place;

char matching_open(char close)
{
    if (close == ')') {
        return '(';
    }
    if (close == ']') {
        return '[';
    }
    return '{';
}

/* Check everything read from input. Returns the number of problems.
 * When typing, an empty line ends the input. */
int check(FILE *input, int typing)
{
    Open stack[MAX_DEPTH];
    int top = 0;                  /* how many brackets are on the stack */
    int problems = 0;
    int line = 1, column = 0;
    int brackets = 0;
    Place place = CODE;
    int previous = 0;             /* the character before this one */
    int at_line_start = 1;
    int ch;

    while ((ch = fgetc(input)) != EOF) {
        if (typing && at_line_start && ch == '\n') {
            break;                /* an empty line: the user is done */
        }
        at_line_start = 0;
        column++;

        switch (place) {
        case CODE:
            if (ch == '"') {
                place = STRING;
            } else if (ch == '\'') {
                place = CHARACTER;
            } else if (previous == '/' && ch == '/') {
                place = LINE_COMMENT;
            } else if (previous == '/' && ch == '*') {
                place = BLOCK_COMMENT;
                ch = 0;           /* so the * is not also the end of the comment */
            } else if (ch == '(' || ch == '[' || ch == '{') {
                brackets++;
                if (top == MAX_DEPTH) {
                    printf("  Line %d: more than %d brackets open at once, stopping.\n",
                           line, MAX_DEPTH);
                    return problems + 1;
                }
                stack[top].bracket = (char)ch;
                stack[top].line = line;
                stack[top].column = column;
                top++;
            } else if (ch == ')' || ch == ']' || ch == '}') {
                brackets++;
                if (top == 0) {
                    printf("  Line %d, column %d: '%c' has nothing to close.\n", line, column, ch);
                    problems++;
                } else {
                    Open last = stack[--top];          /* pop */
                    if (last.bracket != matching_open((char)ch)) {
                        printf("  Line %d, column %d: '%c' does not match '%c' from line %d, column %d.\n",
                               line, column, ch, last.bracket, last.line, last.column);
                        problems++;
                    }
                }
            }
            break;
        case STRING:
        case CHARACTER:
            if (previous == '\\') {
                ch = 0;           /* \" or \\ : this character is escaped, skip it */
            } else if ((place == STRING && ch == '"') || (place == CHARACTER && ch == '\'')) {
                place = CODE;
            } else if (ch == '\n') {
                printf("  Line %d: a quote is not closed on this line.\n", line);
                problems++;
                place = CODE;
            }
            break;
        case LINE_COMMENT:
            if (ch == '\n') {
                place = CODE;
            }
            break;
        case BLOCK_COMMENT:
            if (previous == '*' && ch == '/') {
                place = CODE;
                ch = 0;
            }
            break;
        }

        if (ch == '\n') {
            line++;
            column = 0;
            at_line_start = 1;
        }
        previous = ch;
    }

    if (place == BLOCK_COMMENT) {
        printf("  A comment is never closed.\n");
        problems++;
    }
    /* Anything still on the stack was opened but never closed. */
    while (top > 0) {
        Open left = stack[--top];
        printf("  Line %d, column %d: '%c' is never closed.\n", left.line, left.column, left.bracket);
        problems++;
    }

    int lines = line - 1;
    if (column > 0) {
        lines++;                  /* the last line had no '\n' at its end */
    }
    printf("  %d line%s, %d bracket%s, %d problem%s.\n",
           lines, lines == 1 ? "" : "s",
           brackets, brackets == 1 ? "" : "s",
           problems, problems == 1 ? "" : "s");
    return problems;
}

int main(int argc, char *argv[])
{
    int problems;

    if (argc > 2) {
        printf("Give one file name, or none to type lines.\n");
        return 1;
    }
    if (argc == 2) {
        FILE *file = fopen(argv[1], "r");
        if (file == NULL) {
            printf("Could not open %s.\n", argv[1]);
            return 1;
        }
        printf("Checking %s\n", argv[1]);
        problems = check(file, 0);
        fclose(file);
    } else {
        printf("Type some lines with brackets, then an empty line to check them:\n");
        problems = check(stdin, 1);
    }

    if (problems == 0) {
        printf("All brackets match.\n");
    }
    return problems == 0 ? 0 : 1;
}
