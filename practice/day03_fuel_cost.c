/* Day 3: cost of a trip from distance, mileage and fuel price
 *
 *   fuel needed = distance / mileage        (mileage is km per litre)
 *   cost        = fuel needed * price per litre
 *
 * Shows: simple formulas with decimals, and a round trip option.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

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
        /* We want exactly 1 thing read, so "50abc" is not accepted. */
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

int main(void)
{
    double distance = ask_number("Distance of the trip in km: ", 0.1, 100000);
    double mileage = ask_number("Mileage of the vehicle in km per litre: ", 1, 100);
    double price = ask_number("Fuel price in Rs per litre: ", 1, 1000);
    double round_trip = ask_number("Round trip? (0 = one way, 1 = there and back): ", 0, 1);

    if (round_trip != 0 && round_trip != 1) {
        printf("Please answer 0 or 1.\n");
        return 1;
    }
    if (round_trip == 1) {
        distance = distance * 2;
    }

    double litres = distance / mileage;
    double cost = litres * price;

    printf("\nTotal distance: %.1f km\n", distance);
    printf("Fuel needed:    %.2f litres\n", litres);
    printf("Fuel cost:      Rs %.2f\n", cost);
    printf("Cost per km:    Rs %.2f\n", cost / distance);
    return 0;
}
