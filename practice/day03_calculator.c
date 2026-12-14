/* Day 3: a simple calculator (add, subtract, multiply, divide)
 *
 * Shows: if / else if, switch, reading input with fgets + sscanf,
 *        and checking for division by zero.
 */

#include <stdio.h>

int main(void)
{
    char line[100];
    double a, b, result;
    char op;
    char extra;

    printf("Calculator. Type something like: 12 + 5\n");
    printf("Operators: +  -  *  /\n> ");

    /* Read the whole line first, then pick the parts out of it.
     * sscanf returns how many things it managed to read.
     * We want exactly 3: a number, an operator and a number.
     * The 4th (extra) must NOT be read, so "1 + 2 3" is rejected. */
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("No input.\n");
        return 1;
    }
    if (sscanf(line, "%lf %c %lf %c", &a, &op, &b, &extra) != 3) {
        printf("Please type: number operator number, for example 7 * 6\n");
        return 1;
    }

    switch (op) {
    case '+':
        result = a + b;
        break;
    case '-':
        result = a - b;
        break;
    case '*':
        result = a * b;
        break;
    case '/':
        if (b == 0) {
            printf("Error: you cannot divide by zero.\n");
            return 1;
        }
        result = a / b;
        break;
    default:
        printf("Unknown operator '%c'. Use + - * or /.\n", op);
        return 1;
    }

    printf("%g %c %g = %g\n", a, op, b, result);
    return 0;
}
