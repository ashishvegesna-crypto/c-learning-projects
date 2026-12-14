/* Day 3: final price after a discount and tax
 *
 * Order of the steps (as in most shops):
 *   1. discount is taken off the marked price
 *   2. tax (like GST) is added on the discounted price
 *
 * Shows: percentages in calculations and printf with %.2f.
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
    double price = ask_number("Marked price in Rs: ", 0.01, 999999);
    double discount_percent = ask_number("Discount in percent (0 to 100): ", 0, 100);
    double tax_percent = ask_number("Tax in percent (for example 18): ", 0, 100);

    double discount = price * discount_percent / 100;
    double after_discount = price - discount;
    double tax = after_discount * tax_percent / 100;
    double final_price = after_discount + tax;

    printf("\n%-22s %10.2f\n", "Marked price:", price);
    printf("%-22s %10.2f  (taken off)\n", "Discount:", discount);
    printf("%-22s %10.2f\n", "Price after discount:", after_discount);
    printf("%-22s %10.2f  (added)\n", "Tax:", tax);
    printf("%-22s %10.2f\n", "Final price:", final_price);
    printf("You save Rs %.2f compared with the marked price plus tax.\n",
           price * (1 + tax_percent / 100) - final_price);
    return 0;
}
