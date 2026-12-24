/* Day 13: the birthday paradox, worked out and then tried
 *
 * In a class of 23 people, the chance that two of them share a birthday
 * is already more than 50%. In a class of 60 it is over 99%. Most people
 * guess much lower, which is why it is called a paradox.
 *
 * Worked out: it is easier to find the chance that all n birthdays are
 * DIFFERENT. The first person can have any day (365 / 365), the second
 * any other day (364 / 365), the third any of the 363 left, and so on:
 *
 *     P(all different) = 365/365 x 364/365 x ... x (365 - n + 1)/365
 *     P(some shared)   = 1 - P(all different)
 *
 * Tried: the program also makes many random classes with rand(), gives
 * everyone a random day, and counts how often two share one. Each class
 * is checked with an array of 365 flags: a day whose flag is already set
 * is a shared birthday. With enough classes the two answers come close.
 *
 * The chance that someone shares YOUR birthday is very different, and
 * much smaller: 1 - (364/365)^(n - 1). It is the number of PAIRS that
 * grows fast: n people make n (n - 1) / 2 pairs, 253 pairs for 23 people.
 *
 * (Every day is taken as equally likely and 29 February is left out, so
 * the numbers are a model, not real data.)
 *
 * Shows: a product in a loop with double, simulation with rand and
 *        srand and a seed, an array of flags reset for each try,
 *        printing a table with a bar of # for each row, and comparing
 *        a formula with an experiment.
 */

#include <stdio.h>
#include <stdlib.h>   /* rand, srand, exit */
#include <string.h>   /* memset, strchr, strcspn, strcmp */
#include <time.h>     /* time */

#define DAYS 365
#define MAX_PEOPLE 200

/* The exact chance (0 to 1) that two of n people share a birthday. */
double chance_shared(int n)
{
    double all_different = 1.0;
    for (int i = 0; i < n; i++) {
        all_different *= (double)(DAYS - i) / DAYS;
    }
    return 1.0 - all_different;
}

/* The chance that one of the other n - 1 has your birthday. */
double chance_yours(int n)
{
    double nobody = 1.0;
    for (int i = 1; i < n; i++) {
        nobody *= (double)(DAYS - 1) / DAYS;
    }
    return 1.0 - nobody;
}

/* A random day from 0 to 364, without the small unfairness of
 * rand() % 365 (RAND_MAX + 1 is not a multiple of 365). */
int random_day(void)
{
    return (int)(rand() / ((double)RAND_MAX + 1.0) * DAYS);
}

/* One random class of n people. Returns 1 if two share a birthday. */
int try_class(int n)
{
    char taken[DAYS];
    memset(taken, 0, sizeof taken);
    for (int i = 0; i < n; i++) {
        int day = random_day();
        if (taken[day]) {
            return 1;
        }
        taken[day] = 1;
    }
    return 0;
}

double simulate(int n, int tries)
{
    int shared = 0;
    for (int t = 0; t < tries; t++) {
        shared += try_class(n);
    }
    return (double)shared / tries;
}

void bar(double p)
{
    int len = (int)(p * 40 + 0.5);
    for (int i = 0; i < len; i++) {
        putchar('#');
    }
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;
    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* ---------- the choices ---------- */

void table(int tries)
{
    printf("\n  people  worked out  tried (%d classes each)\n", tries);
    for (int n = 5; n <= 60; n += 5) {
        double exact = chance_shared(n);
        double tried = simulate(n, tries);
        printf("  %6d  %9.1f%%  %6.1f%%  ", n, exact * 100, tried * 100);
        bar(exact);
        printf("\n");
        if (n == 20) {          /* the row where it passes 50% */
            exact = chance_shared(23);
            tried = simulate(23, tries);
            printf("  %6d  %9.1f%%  %6.1f%%  ", 23, exact * 100, tried * 100);
            bar(exact);
            printf("  <- more than half\n");
        }
    }
}

void one_class(int tries)
{
    int n = ask_whole("\nPeople in the class (2 to 200, Enter for 60): ", 2, MAX_PEOPLE, 60);
    double exact = chance_shared(n);
    double tried = simulate(n, tries);
    printf("\n  Two of %d people share a birthday:\n", n);
    printf("    worked out: %.4f%%\n", exact * 100);
    printf("    tried:      %.4f%% (in %d random classes, off by %.2f points)\n",
           tried * 100, tries, (tried - exact) * 100);
    printf("  Someone shares YOUR birthday: %.2f%%\n", chance_yours(n) * 100);
    printf("  Pairs of people to compare: %d\n", n * (n - 1) / 2);

    /* one example class, to see it happen */
    char taken[DAYS];
    memset(taken, 0, sizeof taken);
    static const char *month[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    static const int month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int first = -1;
    for (int i = 0; i < n; i++) {
        int day = random_day();
        if (taken[day] && first < 0) {
            first = i;
            int m = 0, d = day;
            while (d >= month_days[m]) {
                d -= month_days[m];
                m++;
            }
            printf("  In one random class, person %d is the first to share a birthday\n", i + 1);
            printf("  (%d %s) with someone before them.\n", d + 1, month[m]);
        }
        taken[day] = 1;
    }
    if (first < 0) {
        printf("  In one random class, all %d birthdays were different.\n", n);
    }
}

void how_many(void)
{
    int percent = ask_whole("\nChance wanted, in percent (1 to 99, Enter for 50): ", 1, 99, 50);
    int n = 1;
    while (chance_shared(n) * 100 < percent) {
        n++;
    }
    int m = 1;
    while (chance_yours(m) * 100 < percent) {
        m++;
    }
    printf("\n  For a %d%% chance that two people share a birthday: %d people (%.1f%%).\n",
           percent, n, chance_shared(n) * 100);
    printf("  For a %d%% chance that someone shares YOURS: %d people (%.1f%%).\n",
           percent, m, chance_yours(m) * 100);
}

int main(void)
{
    char line[100];
    printf("The birthday paradox\n");
    read_line("Seed number (Enter for a new one every time): ", line, sizeof line);
    unsigned seed;
    long typed;
    char extra;
    if (line[0] != '\0' && sscanf(line, "%ld %c", &typed, &extra) == 1 && typed >= 0) {
        seed = (unsigned)typed;
    } else {
        if (line[0] != '\0') {
            printf("  That is not a seed number, so a new one is used.\n");
        }
        seed = (unsigned)time(NULL) % 100000;
    }
    srand(seed);
    printf("Using seed %u.\n", seed);
    int tries = ask_whole("Random classes for each answer (100 to 100000, Enter for 10000): ",
                          100, 100000, 10000);

    while (1) {
        printf("\n1. Table for 5 to 60 people\n");
        printf("2. One class size\n");
        printf("3. How many people for a chance I choose\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            table(tries);
        } else if (strcmp(line, "2") == 0) {
            one_class(tries);
        } else if (strcmp(line, "3") == 0) {
            how_many();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
