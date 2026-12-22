/* Day 11: coin change, the fewest coins and the number of ways
 *
 * day03_cash_notes.c breaks an amount into notes the "greedy" way: take
 * the biggest note that fits, again and again. For Indian notes and
 * coins that always gives the fewest pieces, but not for every set of
 * coins. With coins of 1, 3 and 4, greedy pays 6 as 4 + 1 + 1 (3 coins),
 * but 3 + 3 is only 2 coins.
 *
 * Dynamic programming always finds the best answer. best[a] is the
 * fewest coins that make the amount a. best[0] is 0, and for every
 * other amount we try each coin c as the last coin paid:
 *     best[a] = 1 + the smallest best[a - c]
 * Every best[a - c] is a smaller amount, already worked out, so one
 * loop from 1 up to the amount fills the whole table. last[a] keeps the
 * coin that gave the best answer, so the coins can be listed by walking
 * back: a, a - last[a], and so on down to 0.
 *
 * The number of ways (where 2 + 1 and 1 + 2 are the same way) uses a
 * second table. ways[0] is 1, and the coins are added one at a time:
 * after adding coin c, ways[a] += ways[a - c] for every a from c up.
 * Because each coin is added only once, in order, a way is never
 * counted twice in a different order.
 *
 * The number of ways grows very fast, so an unsigned long long may not
 * be big enough. The program checks before each addition and says
 * "more than" when the count no longer fits.
 *
 * Shows: tables filled from small amounts to big ones, a second array
 *        to rebuild the answer, unsigned long long and checking for
 *        overflow with ULLONG_MAX, and fgets + strtol.
 */

#include <stdio.h>
#include <stdlib.h>   /* strtol */
#include <string.h>   /* strchr, strcspn */
#include <limits.h>   /* ULLONG_MAX */

#define MAX_COINS 10
#define MAX_AMOUNT 10000
#define NONE (-1)            /* best[a] when a cannot be made at all */

/* Read one line. Returns 0 if the input has ended. */
int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
    line[strcspn(line, "\r")] = '\0';
    return 1;
}

/* Read the coin values from a line such as "1 3 4". Returns how many
 * there are, or 0 (with a message) if the line is wrong. The coins are
 * put in order from small to big. */
int parse_coins(const char *line, int coin[])
{
    int count = 0;
    const char *p = line;
    while (1) {
        while (*p == ' ' || *p == ',') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && *end != ' ' && *end != ',')) {
            printf("  \"%s\" has something that is not a whole number.\n", line);
            return 0;
        }
        if (value < 1 || value > MAX_AMOUNT) {
            printf("  A coin must be from 1 to %d (not %ld).\n", MAX_AMOUNT, value);
            return 0;
        }
        if (count == MAX_COINS) {
            printf("  Please type at most %d coins.\n", MAX_COINS);
            return 0;
        }
        /* Insertion sort as we go, and refuse the same coin twice. */
        int i = count;
        while (i > 0 && coin[i - 1] > value) {
            coin[i] = coin[i - 1];
            i--;
        }
        if (i > 0 && coin[i - 1] == value) {
            printf("  The coin %ld is typed twice.\n", value);
            return 0;
        }
        coin[i] = (int)value;
        count++;
        p = end;
    }
    if (count == 0) {
        printf("  Please type at least one coin.\n");
    }
    return count;
}

/* Fill best[0..amount] and last[0..amount]. */
void fewest_coins(const int coin[], int n, int amount, int best[], int last[])
{
    best[0] = 0;
    last[0] = 0;
    for (int a = 1; a <= amount; a++) {
        best[a] = NONE;
        last[a] = 0;
        for (int i = 0; i < n; i++) {
            int c = coin[i];
            if (c <= a && best[a - c] != NONE) {
                if (best[a] == NONE || best[a - c] + 1 < best[a]) {
                    best[a] = best[a - c] + 1;
                    last[a] = c;
                }
            }
        }
    }
}

/* Print the coins of the best answer, biggest first, as "4 x 1, 3 x 2". */
void print_coins(const int coin[], int n, int amount, const int last[])
{
    int used[MAX_COINS] = {0};
    for (int a = amount; a > 0; a -= last[a]) {
        for (int i = 0; i < n; i++) {
            if (coin[i] == last[a]) {
                used[i]++;
            }
        }
    }
    int first = 1;
    for (int i = n - 1; i >= 0; i--) {
        if (used[i] > 0) {
            printf("%s%d x %d", first ? "" : ", ", used[i], coin[i]);
            first = 0;
        }
    }
}

/* The greedy way: biggest coin first. Returns the number of coins, or
 * NONE if it gets stuck with something left over. */
int greedy(const int coin[], int n, int amount, int used[])
{
    int count = 0;
    for (int i = n - 1; i >= 0; i--) {
        used[i] = amount / coin[i];
        amount -= used[i] * coin[i];
        count += used[i];
    }
    return amount == 0 ? count : NONE;
}

/* Count the ways to make every amount up to the given one. too_big[a]
 * is set to 1 when the count has gone past ULLONG_MAX. */
void count_ways(const int coin[], int n, int amount,
                unsigned long long ways[], char too_big[])
{
    for (int a = 0; a <= amount; a++) {
        ways[a] = (a == 0) ? 1 : 0;
        too_big[a] = 0;
    }
    for (int i = 0; i < n; i++) {
        int c = coin[i];
        for (int a = c; a <= amount; a++) {
            if (too_big[a - c] || ways[a] > ULLONG_MAX - ways[a - c]) {
                too_big[a] = 1;
            } else {
                ways[a] += ways[a - c];
            }
        }
    }
}

/* For a small amount, show the whole table so the idea can be followed. */
void show_table(int amount, const int best[], const int last[])
{
    printf("\n  Amount  Fewest  Last coin  Comes from\n");
    for (int a = 0; a <= amount; a++) {
        if (best[a] == NONE) {
            printf("  %6d       -          -  (cannot be made)\n", a);
        } else if (a == 0) {
            printf("  %6d  %6d          -  (nothing to pay)\n", a, best[a]);
        } else {
            printf("  %6d  %6d  %9d  best[%d] + 1\n", a, best[a], last[a], a - last[a]);
        }
    }
}

static int best[MAX_AMOUNT + 1];
static int last[MAX_AMOUNT + 1];
static unsigned long long ways[MAX_AMOUNT + 1];
static char too_big[MAX_AMOUNT + 1];

int main(void)
{
    int coin[MAX_COINS];
    int n = 0;
    char line[200];

    printf("Coin change with dynamic programming\n");
    printf("Type the coins, such as 1 3 4 (Enter for Indian money:\n");
    printf("1 2 5 10 20 50 100 200 500).\n");
    while (n == 0) {
        if (!read_line("Coins: ", line, sizeof line)) {
            return 0;
        }
        if (line[0] == '\0') {
            strcpy(line, "1 2 5 10 20 50 100 200 500");
        }
        n = parse_coins(line, coin);
    }
    printf("Using %d coin%s:", n, n == 1 ? "" : "s");
    for (int i = 0; i < n; i++) {
        printf(" %d", coin[i]);
    }
    printf("\n");

    while (1) {
        printf("\nAmount to pay, 1 to %d (Enter to stop): ", MAX_AMOUNT);
        if (!read_line("", line, sizeof line) || line[0] == '\0') {
            break;
        }
        char *end;
        long value = strtol(line, &end, 10);
        if (end == line || *end != '\0' || value < 1 || value > MAX_AMOUNT) {
            printf("  Please type a whole number from 1 to %d.\n", MAX_AMOUNT);
            continue;
        }
        int amount = (int)value;

        fewest_coins(coin, n, amount, best, last);
        if (amount <= 20) {
            show_table(amount, best, last);
        }

        if (best[amount] == NONE) {
            printf("  %d cannot be made with these coins.\n", amount);
        } else {
            printf("  Fewest coins: %d (", best[amount]);
            print_coins(coin, n, amount, last);
            printf(")\n");
        }

        int used[MAX_COINS];
        int g = greedy(coin, n, amount, used);
        if (g == NONE) {
            printf("  Greedy (biggest coin first) gets stuck with some left over.\n");
        } else {
            printf("  Greedy (biggest coin first): %d coin%s", g, g == 1 ? "" : "s");
            if (best[amount] != NONE && g > best[amount]) {
                printf(", %d more than needed\n", g - best[amount]);
            } else {
                printf(", the same as the best\n");
            }
        }

        count_ways(coin, n, amount, ways, too_big);
        if (too_big[amount]) {
            printf("  Ways to make %d: more than %llu (too many for unsigned long long)\n",
                   amount, ULLONG_MAX);
        } else {
            printf("  Ways to make %d: %llu\n", amount, ways[amount]);
        }
    }
    printf("Bye!\n");
    return 0;
}
