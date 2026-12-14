/* Day 3: convert between Celsius and Fahrenheit
 *
 * Shows: a menu with switch, small functions that return a value,
 *        and the formulas  F = C * 9 / 5 + 32  and  C = (F - 32) * 5 / 9
 */

#include <stdio.h>

double celsius_to_fahrenheit(double c)
{
    return c * 9.0 / 5.0 + 32.0;
}

double fahrenheit_to_celsius(double f)
{
    return (f - 32.0) * 5.0 / 9.0;
}

int main(void)
{
    char line[100];
    int choice;
    double value;
    char extra;

    printf("1. Celsius to Fahrenheit\n");
    printf("2. Fahrenheit to Celsius\n");
    printf("Choose 1 or 2: ");
    if (fgets(line, sizeof line, stdin) == NULL
        || sscanf(line, "%d %c", &choice, &extra) != 1
        || (choice != 1 && choice != 2)) {
        printf("Please type 1 or 2.\n");
        return 1;
    }

    printf("Temperature: ");
    if (fgets(line, sizeof line, stdin) == NULL
        || sscanf(line, "%lf %c", &value, &extra) != 1) {
        printf("Please type a number, for example 36.6\n");
        return 1;
    }

    /* Nothing can be colder than absolute zero: -273.15 C = -459.67 F. */
    if ((choice == 1 && value < -273.15) || (choice == 2 && value < -459.67)) {
        printf("That is below absolute zero, which is impossible.\n");
        return 1;
    }

    if (choice == 1) {
        printf("%.1f C = %.1f F\n", value, celsius_to_fahrenheit(value));
    } else {
        printf("%.1f F = %.1f C\n", value, fahrenheit_to_celsius(value));
    }
    return 0;
}
