/* Day 6: changing variables through pointers
 *
 * C gives a function a COPY of each argument, so a normal function
 * cannot change the caller's variables. If we pass the address (&a),
 * the function can follow the pointer (*p) and change the original.
 *
 * Shows: & and *, a swap that fails and one that works, and returning
 *        two answers from one function with pointers.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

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

/* Ask for a whole number between min and max, again until it is valid. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* This only swaps its own copies, so the caller sees no change. */
void swap_copies(int a, int b)
{
    int temp = a;
    a = b;
    b = temp;
    printf("  Inside swap_copies:  a = %d, b = %d\n", a, b);
}

/* This swaps the caller's variables by following the pointers. */
void swap_real(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Two answers at once: the quotient and the remainder. */
void divide(int top, int bottom, int *quotient, int *remainder)
{
    *quotient = top / bottom;
    *remainder = top % bottom;
}

int main(void)
{
    int a = ask_whole("First number a (1 to 10000): ", 1, 10000);
    int b = ask_whole("Second number b (1 to 10000): ", 1, 10000);

    printf("\nAt the start:          a = %d, b = %d\n", a, b);
    printf("a is stored at %p and b at %p\n\n", (void *)&a, (void *)&b);

    swap_copies(a, b);
    printf("After swap_copies:     a = %d, b = %d (no change)\n", a, b);

    swap_real(&a, &b);
    printf("After swap_real:       a = %d, b = %d (swapped)\n\n", a, b);

    int quotient, remainder;
    divide(a, b, &quotient, &remainder);
    printf("%d / %d = %d remainder %d\n", a, b, quotient, remainder);
    return 0;
}
