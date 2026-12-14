/* Day 3: multiplication table for a chosen number
 *
 * Shows: a for loop, printf with %2d to line up the columns, and
 *        a default value when the user just presses Enter.
 */

#include <stdio.h>

int main(void)
{
    char line[100];
    int number;
    int last = 10;          /* the table goes up to 10 unless told otherwise */
    char extra;

    printf("Which number? (-1000 to 1000): ");
    if (fgets(line, sizeof line, stdin) == NULL
        || sscanf(line, "%d %c", &number, &extra) != 1
        || number < -1000 || number > 1000) {
        printf("Please type a whole number from -1000 to 1000.\n");
        return 1;
    }

    printf("Up to which multiplier? (1-100, Enter = 10): ");
    if (fgets(line, sizeof line, stdin) != NULL && line[0] != '\n') {
        if (sscanf(line, "%d %c", &last, &extra) != 1 || last < 1 || last > 100) {
            printf("Please type a whole number from 1 to 100.\n");
            return 1;
        }
    }

    printf("\n");
    for (int i = 1; i <= last; i++) {
        printf("%d x %2d = %d\n", number, i, number * i);
    }
    return 0;
}
