/* Day 8: infix to postfix, then work it out with a stack
 *
 * We write sums "infix", with the operator between the numbers:
 * 3 + 4 * 2. A computer finds "postfix" easier, where the operator comes
 * after its two numbers: 3 4 2 * +. Postfix needs no brackets and no
 * rules about * before +, because the order is already in the text.
 *
 * Step 1 (the "shunting yard" idea): read the infix tokens one by one.
 *   - A number goes straight to the output.
 *   - An operator first pops every operator on the stack that must be
 *     done before it (higher priority, or the same priority, since
 *     8 - 3 - 2 means (8 - 3) - 2), then is pushed.
 *   - ( is pushed, and ) pops everything back to its (.
 * Step 2: read the postfix tokens. Push each number; at an operator, pop
 * two numbers, work them out and push the answer.
 *
 * Only whole numbers, + - * / %, and brackets. / and % drop the part
 * after the point like C does (7 / 2 is 3). There is no minus sign in
 * front of a number: write 0 - 5 instead of -5.
 *
 * Shows: two stacks (one of chars, one of numbers), an enum for the kind
 *        of token, an array of structs, and checking input before using it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */
#include <ctype.h>    /* isdigit, isspace */

#define MAX_TOKENS 100
#define LIMIT 1000000000000000LL   /* 10^15: bigger answers are refused */

typedef enum { NUMBER, OPERATOR, LEFT, RIGHT } Kind;

typedef struct {
    Kind kind;
    long long value;   /* used when kind is NUMBER */
    char op;           /* + - * / % ( or ) */
} Token;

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

int priority(char op)
{
    if (op == '*' || op == '/' || op == '%') {
        return 2;
    }
    return 1;                      /* + and - */
}

/* Split the text into tokens. Returns how many, or -1 after printing
 * what is wrong. A number or ( must come where a number is expected,
 * and an operator or ) where an operator is expected. */
int tokenize(const char *text, Token tokens[])
{
    int count = 0;
    int want_number = 1;           /* at the start we need a number or ( */
    int depth = 0;                 /* how many ( are still open */

    for (int i = 0; text[i] != '\0'; ) {
        char ch = text[i];
        if (isspace((unsigned char)ch)) {
            i++;
            continue;
        }
        if (count == MAX_TOKENS) {
            printf("  Too long: at most %d numbers and signs.\n", MAX_TOKENS);
            return -1;
        }

        Token t;
        if (isdigit((unsigned char)ch)) {
            if (!want_number) {
                printf("  Position %d: a sign is missing before this number.\n", i + 1);
                return -1;
            }
            long long value = 0;
            while (isdigit((unsigned char)text[i])) {
                value = value * 10 + (text[i] - '0');
                if (value > LIMIT) {
                    printf("  Position %d: this number is too big.\n", i + 1);
                    return -1;
                }
                i++;
            }
            t.kind = NUMBER;
            t.value = value;
            t.op = ' ';
            want_number = 0;
        } else if (ch == '(') {
            if (!want_number) {
                printf("  Position %d: a sign is missing before '('.\n", i + 1);
                return -1;
            }
            t.kind = LEFT;
            t.op = ch;
            depth++;
            i++;
        } else if (ch == ')') {
            if (want_number) {
                printf("  Position %d: a number is missing before ')'.\n", i + 1);
                return -1;
            }
            if (depth == 0) {
                printf("  Position %d: this ')' has no '(' before it.\n", i + 1);
                return -1;
            }
            t.kind = RIGHT;
            t.op = ch;
            depth--;
            i++;
        } else if (strchr("+-*/%", ch) != NULL) {
            if (want_number) {
                printf("  Position %d: a number is missing before '%c'.\n", i + 1, ch);
                return -1;
            }
            t.kind = OPERATOR;
            t.op = ch;
            want_number = 1;
            i++;
        } else {
            printf("  Position %d: '%c' is not a number, sign or bracket.\n", i + 1, ch);
            return -1;
        }
        tokens[count++] = t;
    }

    if (count == 0) {
        printf("  There is nothing to work out.\n");
        return -1;
    }
    if (want_number) {
        printf("  The sum ends with a sign: a number is missing at the end.\n");
        return -1;
    }
    if (depth > 0) {
        printf("  %d '(' never closed.\n", depth);
        return -1;
    }
    return count;
}

/* Print a list of tokens, padded with spaces to at least width characters,
 * so the columns of the table line up. */
void print_tokens(const Token list[], int count, int width)
{
    int used = 0;
    for (int i = 0; i < count; i++) {
        if (list[i].kind == NUMBER) {
            used += printf("%lld ", list[i].value);
        } else {
            used += printf("%c ", list[i].op);
        }
    }
    printf("%*s", width > used ? width - used : 0, "");
}

/* Step 1: infix tokens to postfix tokens, showing the stack each time.
 * The input was already checked, so this cannot fail. */
int to_postfix(const Token in[], int count, Token out[])
{
    Token stack[MAX_TOKENS];
    int top = 0;
    int written = 0;

    printf("\n  Step 1: infix to postfix\n");
    for (int i = 0; i < count; i++) {
        Token t = in[i];
        if (t.kind == NUMBER) {
            out[written++] = t;
        } else if (t.kind == LEFT) {
            stack[top++] = t;
        } else if (t.kind == RIGHT) {
            while (stack[top - 1].kind != LEFT) {
                out[written++] = stack[--top];
            }
            top--;                 /* throw away the ( */
        } else {
            while (top > 0 && stack[top - 1].kind == OPERATOR
                   && priority(stack[top - 1].op) >= priority(t.op)) {
                out[written++] = stack[--top];
            }
            stack[top++] = t;
        }

        printf("    read ");
        print_tokens(&t, 1, 6);
        printf("output: ");
        print_tokens(out, written, 30);
        printf("stack: ");
        print_tokens(stack, top, 0);
        printf("\n");
    }
    while (top > 0) {
        out[written++] = stack[--top];
    }
    return written;
}

/* Work out a op b. Returns 0 if it cannot be done. */
int apply(char op, long long a, long long b, long long *answer)
{
    switch (op) {
    case '+':
        *answer = a + b;
        break;
    case '-':
        *answer = a - b;
        break;
    case '*':
        /* Check before multiplying, so the number never overflows. */
        if (a != 0 && llabs(b) > LIMIT / llabs(a)) {
            printf("  %lld * %lld is too big.\n", a, b);
            return 0;
        }
        *answer = a * b;
        break;
    default:                       /* / and % */
        if (b == 0) {
            printf("  %lld %c 0: you cannot divide by zero.\n", a, op);
            return 0;
        }
        *answer = (op == '/') ? a / b : a % b;
        break;
    }
    if (llabs(*answer) > LIMIT) {
        printf("  The answer of %lld %c %lld is too big.\n", a, op, b);
        return 0;
    }
    return 1;
}

/* Step 2: work out the postfix tokens with a stack of numbers. */
int evaluate(const Token post[], int count, long long *result)
{
    long long stack[MAX_TOKENS];
    int top = 0;

    printf("\n  Step 2: work out the postfix\n");
    for (int i = 0; i < count; i++) {
        if (post[i].kind == NUMBER) {
            stack[top++] = post[i].value;
            printf("    push %-22lld", post[i].value);
        } else {
            long long b = stack[--top];      /* the top one is the second number */
            long long a = stack[--top];
            long long answer;
            if (!apply(post[i].op, a, b, &answer)) {
                return 0;
            }
            stack[top++] = answer;
            char text[80];
            snprintf(text, sizeof text, "%lld %c %lld = %lld", a, post[i].op, b, answer);
            printf("    %-27s", text);
        }
        printf("stack:");
        for (int j = 0; j < top; j++) {
            printf(" %lld", stack[j]);
        }
        printf("\n");
    }
    *result = stack[0];
    return 1;
}

int main(void)
{
    char line[300];
    Token infix[MAX_TOKENS];
    Token postfix[MAX_TOKENS];

    printf("Type a sum such as (3 + 4) * 2 - 10 / 5 to see it in postfix\n");
    printf("and worked out with a stack. Press Enter on an empty line to stop.\n");

    while (1) {
        read_line("\nSum: ", line, sizeof line);
        if (line[0] == '\0') {
            break;
        }
        int count = tokenize(line, infix);
        if (count < 0) {
            continue;
        }
        int written = to_postfix(infix, count, postfix);

        printf("\n  Postfix: ");
        print_tokens(postfix, written, 0);
        printf("\n");

        long long result;
        if (evaluate(postfix, written, &result)) {
            printf("\n  Answer: %lld\n", result);
        }
    }
    printf("Bye!\n");
    return 0;
}
