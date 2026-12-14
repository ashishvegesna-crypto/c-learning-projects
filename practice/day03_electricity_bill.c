/* Day 3: electricity bill with slab rates
 *
 * IMPORTANT: the rates below are only EXAMPLES made up for practice.
 * Real rates depend on your state and your electricity board.
 *
 * Example slabs (each rate applies only to the units inside its slab):
 *   first 100 units          Rs 3 per unit
 *   next 100 units (101-200) Rs 5 per unit
 *   next 200 units (201-400) Rs 7 per unit
 *   above 400 units          Rs 9 per unit
 * plus an example fixed charge of Rs 50 per month.
 *
 * Shows: working through slabs one by one, and a helper function.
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

/* How many of the units fall inside a slab that holds up to
 * slab_size units, when "left" units are still not charged?   */
double units_in_slab(double left, double slab_size)
{
    return left < slab_size ? left : slab_size;
}

int main(void)
{
    const double FIXED_CHARGE = 50;     /* example value */

    printf("Electricity bill (EXAMPLE rates, not real ones)\n\n");
    double units = ask_number("Units used this month (kWh): ", 0, 100000);

    double left = units;
    double total = FIXED_CHARGE;
    double slab;

    slab = units_in_slab(left, 100);
    printf("\nFirst 100 units  : %6.1f units x Rs 3 = %9.2f\n", slab, slab * 3);
    total += slab * 3;
    left -= slab;

    slab = units_in_slab(left, 100);
    printf("Next 100 units   : %6.1f units x Rs 5 = %9.2f\n", slab, slab * 5);
    total += slab * 5;
    left -= slab;

    slab = units_in_slab(left, 200);
    printf("Next 200 units   : %6.1f units x Rs 7 = %9.2f\n", slab, slab * 7);
    total += slab * 7;
    left -= slab;

    /* Whatever is left is above 400 units. */
    printf("Above 400 units  : %6.1f units x Rs 9 = %9.2f\n", left, left * 9);
    total += left * 9;

    printf("Fixed charge (example)       = %9.2f\n", FIXED_CHARGE);
    printf("Total bill (example rates)   = %9.2f\n", total);
    return 0;
}
