/* Day 4: loan EMI (monthly instalment) and what it really costs
 *
 * Ask for a loan amount, a yearly interest rate and the number of years.
 * Work out the fixed monthly instalment (EMI), then show a year-by-year
 * table: how much of what you paid was interest, how much cut the loan,
 * and how much you still owe.
 *
 * Formula, with r = rate per month (yearly rate / 12 / 100) and n months:
 *     EMI = P * r * (1+r)^n / ((1+r)^n - 1)
 *
 * Shows: a loop that works month by month, and why we use a loop for
 *        the power (1+r)^n instead of pow(), which needs extra linking.
 * The rates are examples only. Real banks may add fees.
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

int main(void)
{
    double loan  = ask_number("Loan amount in rupees: ", 1000, 100000000);
    double rate  = ask_number("Interest rate per year (%): ", 0.01, 50);
    int years    = ask_whole("Loan period in years (1-30): ", 1, 30);

    int months = years * 12;
    double r = rate / 12 / 100;               /* interest rate per month */

    /* (1+r)^months, built by multiplying months times. */
    double power = 1;
    for (int m = 0; m < months; m++) {
        power *= 1 + r;
    }
    double emi = loan * r * power / (power - 1);

    printf("\nMonthly EMI: Rs %.2f for %d months\n", emi, months);
    printf("\nYear   Interest paid   Loan repaid   Still owed\n");

    double balance = loan;
    double total_interest = 0;
    for (int y = 1; y <= years; y++) {
        double interest_year = 0;
        double repaid_year = 0;
        for (int m = 0; m < 12; m++) {
            double interest = balance * r;     /* interest on what is owed */
            double repaid = emi - interest;    /* the rest cuts the loan   */
            balance -= repaid;
            interest_year += interest;
            repaid_year += repaid;
        }
        if (balance < 0.005) balance = 0;      /* avoid printing -0.00 */
        total_interest += interest_year;
        printf("%4d %15.2f %13.2f %12.2f\n", y, interest_year, repaid_year, balance);
    }

    printf("\nTotal paid:     Rs %.2f\n", emi * months);
    printf("Total interest: Rs %.2f  (%.1f%% of the loan)\n",
           total_interest, total_interest / loan * 100);
    return 0;
}
