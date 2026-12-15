/* Day 4: unit converter for length and weight
 *
 * A menu asks what to convert: length (km, m, cm, mile, foot, inch) or
 * weight (kg, g, pound, ounce). Every unit is stored with its size in one
 * base unit (metres or kilograms), so any unit converts to any other:
 *     result = value * size_of_from_unit / size_of_to_unit
 *
 * Shows: a struct, arrays of structs, a menu loop and one function that
 *        serves both kinds of units.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

typedef struct {
    const char *name;
    double size;      /* how many metres (or kilograms) in one unit */
} Unit;

const Unit LENGTHS[] = {
    { "kilometre", 1000.0 },
    { "metre",     1.0 },
    { "centimetre", 0.01 },
    { "mile",      1609.344 },
    { "foot",      0.3048 },
    { "inch",      0.0254 },
};

const Unit WEIGHTS[] = {
    { "kilogram", 1.0 },
    { "gram",     0.001 },
    { "pound",    0.45359237 },
    { "ounce",    0.028349523125 },
};

#define COUNT(a) ((int)(sizeof(a) / sizeof(a[0])))

/* Ask for a decimal number between min and max. Asks again if the
 * input is not a number, has extra text, or is out of range.      */
double ask_number(const char *question, double min, double max)
{
    char line[100];
    double value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

/* Ask for a whole number between min and max (same idea as above). */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Show the units as a numbered list and ask for one of them. */
int ask_unit(const char *question, const Unit units[], int count)
{
    for (int i = 0; i < count; i++) {
        printf("  %d. %s\n", i + 1, units[i].name);
    }
    return ask_whole(question, 1, count) - 1;
}

/* Ask for two units and a value, then print the answer. */
void convert(const char *kind, const Unit units[], int count)
{
    printf("\nConvert %s from:\n", kind);
    int from = ask_unit("Number of the unit to convert from: ", units, count);
    printf("To:\n");
    int to = ask_unit("Number of the unit to convert to: ", units, count);

    char question[60];
    snprintf(question, sizeof question, "Value in %s: ", units[from].name);
    double value = ask_number(question, -1e9, 1e9);

    double result = value * units[from].size / units[to].size;
    printf("\n%g %s = %.6g %s\n", value, units[from].name, result, units[to].name);
}

int main(void)
{
    int choice;
    do {
        printf("\n=== Unit converter ===\n");
        printf("  1. Length\n  2. Weight\n  0. Quit\n");
        choice = ask_whole("Your choice: ", 0, 2);

        if (choice == 1) {
            convert("length", LENGTHS, COUNT(LENGTHS));
        } else if (choice == 2) {
            convert("weight", WEIGHTS, COUNT(WEIGHTS));
        }
    } while (choice != 0);

    printf("Goodbye!\n");
    return 0;
}
