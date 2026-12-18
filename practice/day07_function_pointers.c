/* Day 7: function pointers and qsort
 *
 * A function has an address, just like a variable, so it can be kept in
 * a pointer and passed to another function. qsort from <stdlib.h> sorts
 * any array, and you tell it how to order two items by giving it a
 * pointer to your own "compare" function.
 *
 * Here the same list of numbers is sorted in five different orders,
 * chosen from a table of names and function pointers.
 *
 * Shows: declaring a function pointer, an array of structs holding
 *        function pointers, qsort, and const void * cast back to int *.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, qsort, abs */
#include <string.h>   /* strchr, strcspn */

#define MAX_NUMBERS 15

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

/* Every compare function gets pointers to two items and returns
 * a negative number if a comes first, positive if b comes first,
 * or 0 if the order does not matter. */

int smallest_first(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);      /* safer than x - y, which can overflow */
}

int largest_first(const void *a, const void *b)
{
    return smallest_first(b, a);   /* same rule with a and b swapped */
}

/* Closest to zero first: -2 comes before 5, and 5 before -9. */
int closest_to_zero(const void *a, const void *b)
{
    int x = abs(*(const int *)a);
    int y = abs(*(const int *)b);
    return (x > y) - (x < y);
}

/* Even numbers first, then odd ones, each group from smallest to largest. */
int even_first(const void *a, const void *b)
{
    int x_odd = *(const int *)a % 2 != 0;
    int y_odd = *(const int *)b % 2 != 0;
    if (x_odd != y_odd) {
        return x_odd - y_odd;
    }
    return smallest_first(a, b);
}

/* By the last digit (0 to 9), then by size. */
int by_last_digit(const void *a, const void *b)
{
    int x_digit = abs(*(const int *)a % 10);
    int y_digit = abs(*(const int *)b % 10);
    if (x_digit != y_digit) {
        return x_digit - y_digit;
    }
    return smallest_first(a, b);
}

typedef struct {
    const char *name;
    int (*compare)(const void *, const void *);    /* a pointer to a function */
} SortOrder;

const SortOrder orders[] = {
    {"smallest first", smallest_first},
    {"largest first", largest_first},
    {"closest to zero first", closest_to_zero},
    {"even numbers first", even_first},
    {"by last digit", by_last_digit},
};
const int order_count = sizeof orders / sizeof orders[0];

void show(const char *title, const int numbers[], int count)
{
    printf("  %-24s", title);
    for (int i = 0; i < count; i++) {
        printf(" %d", numbers[i]);
    }
    printf("\n");
}

int main(void)
{
    int original[MAX_NUMBERS];
    int sorted[MAX_NUMBERS];

    int count = ask_whole("How many numbers (2 to 15)? ", 2, MAX_NUMBERS);
    for (int i = 0; i < count; i++) {
        char question[40];
        snprintf(question, sizeof question, "Number %d (-999 to 999): ", i + 1);
        original[i] = ask_whole(question, -999, 999);
    }

    /* A function pointer on its own: it is called just like the function. */
    int (*first_rule)(const void *, const void *) = smallest_first;
    printf("\nCalling through a pointer: comparing %d and %d gives %d\n",
           original[0], original[1], first_rule(&original[0], &original[1]));

    while (1) {
        printf("\n");
        for (int i = 0; i < order_count; i++) {
            printf("%d. Sort %s\n", i + 1, orders[i].name);
        }
        printf("%d. All orders at once\n", order_count + 1);
        printf("%d. Quit\n", order_count + 2);
        int choice = ask_whole("Choose: ", 1, order_count + 2);

        if (choice == order_count + 2) {
            printf("Goodbye!\n");
            return 0;
        }

        show("Your list:", original, count);
        for (int i = 0; i < order_count; i++) {
            if (choice == i + 1 || choice == order_count + 1) {
                memcpy(sorted, original, count * sizeof original[0]);
                qsort(sorted, count, sizeof sorted[0], orders[i].compare);
                show(orders[i].name, sorted, count);
            }
        }
    }
}
