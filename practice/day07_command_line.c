/* Day 7: numbers from the command line
 *
 * Instead of asking questions, this program takes its numbers when you
 * start it, for example:
 *
 *     ./day07_command_line 12 7 -3 40      (Windows: .\day07_command_line.exe 12 7 -3 40)
 *
 * It prints every argument it was given, then the count, sum, smallest,
 * largest and average of the numbers. Anything that is not a whole
 * number is reported and skipped.
 *
 * Shows: main(int argc, char *argv[]), argv[0] being the program name,
 *        and strtol with an end pointer to check a whole word is a number.
 */

#include <errno.h>    /* errno, ERANGE */
#include <limits.h>   /* INT_MIN, INT_MAX */
#include <stdio.h>
#include <stdlib.h>   /* strtol */

/* Turn text into an int. Returns 1 if the whole text is a valid number
 * that fits in an int, 0 otherwise. */
int to_int(const char *text, int *value)
{
    char *end;

    errno = 0;
    long number = strtol(text, &end, 10);
    if (end == text || *end != '\0') {
        return 0;                  /* empty, or something after the digits */
    }
    if (errno == ERANGE || number < INT_MIN || number > INT_MAX) {
        return 0;                  /* too big or too small */
    }
    *value = (int)number;
    return 1;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Give some whole numbers after the program name, for example:\n");
        printf("  %s 12 7 -3 40\n", argv[0]);
        return 1;
    }

    printf("argc is %d: the program name and %d more word%s.\n",
           argc, argc - 1, argc - 1 == 1 ? "" : "s");
    printf("argv[0] = \"%s\" (the program itself)\n", argv[0]);

    int count = 0;
    long long sum = 0;             /* long long: many big ints can add up past INT_MAX */
    int smallest = 0;
    int largest = 0;

    for (int i = 1; i < argc; i++) {
        int value;
        if (!to_int(argv[i], &value)) {
            printf("argv[%d] = \"%s\" is not a whole number: skipped\n", i, argv[i]);
            continue;
        }
        printf("argv[%d] = \"%s\"\n", i, argv[i]);

        if (count == 0 || value < smallest) {
            smallest = value;
        }
        if (count == 0 || value > largest) {
            largest = value;
        }
        sum += value;
        count++;
    }

    if (count == 0) {
        printf("\nNo whole numbers were given.\n");
        return 1;
    }

    printf("\nNumbers:  %d\n", count);
    printf("Sum:      %lld\n", sum);
    printf("Smallest: %d\n", smallest);
    printf("Largest:  %d\n", largest);
    printf("Average:  %.2f\n", (double)sum / count);
    return 0;
}
