/* Day 5: savings goal
 *
 * How many months until you reach a goal if you save the same amount
 * every month? Shows a month-by-month table, and an optional yearly
 * interest rate. A practice simulation only: the rates are examples.
 * (It replaces the planned bank account, which already exists as
 * day04_bank_account.c.)
 *
 * Shows: money kept in whole paise (no float), a while loop that stops
 *        when the goal is reached, and integer rounding.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_MONTHS 600                 /* 50 years */
#define MAX_RUPEES 10000000LL          /* Rs 1,00,00,000 */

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

/* Ask for an amount like 12.50 and return it in paise. min is in paise. */
long long ask_money(const char *question, long long min)
{
    char line[100];
    long long rupees;
    int paise;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        int n = sscanf(line, "%lld.%2d %c", &rupees, &paise, &extra);
        long long value = -1;
        if (n == 1 && rupees >= 0 && rupees <= MAX_RUPEES) {
            value = rupees * 100;
        } else if (n == 2 && rupees >= 0 && rupees <= MAX_RUPEES && paise >= 0
                   && strchr(line, '.') != NULL && strlen(strchr(line, '.')) == 3) {
            value = rupees * 100 + paise;
        }
        if (value >= min) {
            return value;
        }
        printf("  Please type an amount like 500 or 500.50 (at least Rs %lld.%02lld).\n",
               min / 100, min % 100);
    }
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

void print_rupees(long long paise)
{
    printf("%lld.%02lld", paise / 100, paise % 100);
}

int main(void)
{
    printf("Savings goal (a practice simulation, not financial advice)\n\n");

    long long goal = ask_money("Goal in rupees: ", 100);
    long long start = ask_money("Already saved in rupees (0 if none): ", 0);
    long long monthly = ask_money("Saved every month in rupees: ", 100);
    int rate = ask_whole("Yearly interest in percent (0 to 20, example only): ", 0, 20);

    if (start >= goal) {
        printf("\nYou have already reached the goal!\n");
        return 0;
    }

    printf("\n%6s %14s %14s\n", "Month", "Interest", "Balance");
    long long balance = start;
    int month = 0;
    while (balance < goal && month < MAX_MONTHS) {
        month++;
        /* Monthly interest = balance * rate / 100 / 12, rounded down to a paisa. */
        long long interest = balance * rate / 1200;
        balance += interest + monthly;
        if (month <= 12 || month % 12 == 0 || balance >= goal) {
            printf("%6d ", month);
            printf("%14lld.%02lld %12lld.%02lld\n", interest / 100, interest % 100,
                   balance / 100, balance % 100);
        }
    }

    if (balance >= goal) {
        printf("\nYou reach Rs ");
        print_rupees(goal);
        printf(" in %d months (%d years and %d months).\n", month, month / 12, month % 12);
    } else {
        printf("\nThe goal is not reached within %d months (50 years).\n", MAX_MONTHS);
    }
    return 0;
}
