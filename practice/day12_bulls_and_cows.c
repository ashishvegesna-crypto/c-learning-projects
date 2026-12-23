/* Day 12: Bulls and Cows, both ways round
 *
 * The secret is 4 different digits, such as 0472 (it may start with 0).
 * After each guess you are told:
 *     BULLS: digits that are right and in the right place
 *     COWS:  digits that are in the secret but in another place
 * For the secret 0472, the guess 2470 has 2 bulls (4 and 7) and 2 cows
 * (0 and 2). Four bulls wins.
 *
 * Game 1: you guess the computer's secret in up to 10 tries.
 *
 * Game 2: the computer guesses yours. It starts with a list of every
 * possible secret: 10 x 9 x 8 x 7 = 5040 of them. After each answer
 * you give, it keeps only the secrets that would have given that same
 * answer to its guess, and guesses one of those next. The list shrinks
 * fast (often 5040 -> 1440 -> 200 -> 30 -> 4 -> 1). If the list ever
 * becomes empty, one of your answers was wrong, and it says so.
 *
 * Game 3: the computer plays game 2 against itself for all 5040 secrets
 * and counts how many guesses it needed.
 *
 * Each code is kept as one number from 0 to 9999, and its digits as a
 * bit mask: bit d is set when digit d is used. Two codes share
 * (bits in mask_a & mask_b) digits, and cows = shared digits - bulls.
 *
 * Shows: arrays of flags, bit masks, counting bits, a list that shrinks
 *        by keeping only some entries, rand / srand with a seed, and
 *        checking typed answers.
 */

#include <stdio.h>
#include <stdlib.h>   /* rand, srand, strtol, exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* isdigit */
#include <time.h>     /* time */

#define CODES 5040
#define MAX_TRIES 10

int digit(int code, int place)        /* place 0 is the first (left) digit */
{
    static const int power[4] = {1000, 100, 10, 1};
    return code / power[place] % 10;
}

int digit_mask(int code)
{
    int mask = 0;
    for (int p = 0; p < 4; p++) {
        mask |= 1 << digit(code, p);
    }
    return mask;
}

int count_bits(int mask)
{
    int count = 0;
    while (mask != 0) {
        mask &= mask - 1;   /* clears the lowest 1 bit */
        count++;
    }
    return count;
}

/* Four different digits? */
int is_valid(int code)
{
    return code >= 0 && code <= 9999 && count_bits(digit_mask(code)) == 4;
}

void score(int secret, int guess, int *bulls, int *cows)
{
    *bulls = 0;
    for (int p = 0; p < 4; p++) {
        if (digit(secret, p) == digit(guess, p)) {
            (*bulls)++;
        }
    }
    *cows = count_bits(digit_mask(secret) & digit_mask(guess)) - *bulls;
}

/* Fill the list with every code of 4 different digits. */
int all_codes(int list[])
{
    int count = 0;
    for (int code = 0; code <= 9999; code++) {
        if (is_valid(code)) {
            list[count++] = code;
        }
    }
    return count;
}

/* Keep only the codes that give the same answer to this guess. */
int keep_matching(int list[], int count, int guess, int bulls, int cows)
{
    int kept = 0;
    for (int i = 0; i < count; i++) {
        int b, c;
        score(list[i], guess, &b, &c);
        if (b == bulls && c == cows) {
            list[kept++] = list[i];
        }
    }
    return kept;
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

/* Read a code of 4 different digits. Returns -1 for q. */
int ask_code(const char *question)
{
    char line[100];
    while (1) {
        read_line(question, line, sizeof line);
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            return -1;
        }
        if (strlen(line) != 4 || !isdigit((unsigned char)line[0]) ||
            !isdigit((unsigned char)line[1]) || !isdigit((unsigned char)line[2]) ||
            !isdigit((unsigned char)line[3])) {
            printf("  Please type exactly 4 digits, such as 0472 (or q to give up).\n");
            continue;
        }
        int code = (int)strtol(line, NULL, 10);
        if (!is_valid(code)) {
            printf("  The 4 digits must all be different.\n");
            continue;
        }
        return code;
    }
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

/* ---------- the games ---------- */

void you_guess(int list[])
{
    int count = all_codes(list);
    int secret = list[rand() % count];
    printf("\nI have a secret of 4 different digits. You have %d tries.\n", MAX_TRIES);
    for (int t = 1; t <= MAX_TRIES; t++) {
        char question[40];
        snprintf(question, sizeof question, "Try %d: ", t);
        int guess = ask_code(question);
        if (guess < 0) {
            break;
        }
        int b, c;
        score(secret, guess, &b, &c);
        if (b == 4) {
            printf("  4 bulls! You found it in %d %s.\n", t, t == 1 ? "try" : "tries");
            return;
        }
        count = keep_matching(list, count, guess, b, c);
        printf("  %d bull%s, %d cow%s. (%d secret%s still possible.)\n",
               b, b == 1 ? "" : "s", c, c == 1 ? "" : "s", count, count == 1 ? " is" : "s are");
    }
    printf("  The secret was %04d.\n", secret);
}

void computer_guesses(int list[])
{
    int count = all_codes(list);
    printf("\nThink of 4 different digits (write them down) and I will guess them.\n");
    printf("Answer each guess with the bulls and the cows, such as 1 2.\n");
    for (int t = 1; ; t++) {
        int guess = list[rand() % count];
        printf("\nGuess %d: %04d (out of %d possible secret%s)\n", t, guess, count,
               count == 1 ? "" : "s");
        int bulls, cows;
        while (1) {
            char line[100];
            char extra;
            read_line("Bulls and cows: ", line, sizeof line);
            if (sscanf(line, "%d %d %c", &bulls, &cows, &extra) == 2 && bulls >= 0 &&
                cows >= 0 && bulls + cows <= 4 && !(bulls == 3 && cows == 1)) {
                break;
            }
            printf("  Please type two numbers, such as 1 2, that add up to 4 or less\n"
                   "  (3 bulls and 1 cow cannot happen).\n");
        }
        if (bulls == 4) {
            printf("  Found it in %d guess%s!\n", t, t == 1 ? "" : "es");
            return;
        }
        count = keep_matching(list, count, guess, bulls, cows);
        if (count == 0) {
            printf("  No secret fits all your answers, so one of them was wrong.\n");
            return;
        }
    }
}

/* Play against every secret. The guess is always the first code still in
 * the list, so the result is the same every time. */
void play_all(int list[])
{
    int secrets[CODES];
    int total = all_codes(secrets);
    int needed[MAX_TRIES + 2] = {0};
    long sum = 0;
    int most = 0, worst = 0;

    for (int s = 0; s < total; s++) {
        int count = all_codes(list);
        int t = 0;
        while (1) {
            t++;
            int guess = list[0];
            int b, c;
            score(secrets[s], guess, &b, &c);
            if (b == 4) {
                break;
            }
            count = keep_matching(list, count, guess, b, c);
        }
        sum += t;
        needed[t <= MAX_TRIES ? t : MAX_TRIES + 1]++;
        if (t > most) {
            most = t;
            worst = secrets[s];
        }
    }
    printf("\nPlaying all %d secrets, always guessing the first code still possible:\n\n",
           total);
    for (int t = 1; t <= MAX_TRIES + 1; t++) {
        if (needed[t] > 0) {
            printf("  %2d guess%s %5d secrets\n", t, t == 1 ? "  " : "es", needed[t]);
        }
    }
    printf("\n  On average %.2f guesses. The most was %d, for %04d.\n",
           (double)sum / total, most, worst);
}

int main(void)
{
    static int list[CODES];

    /* A known example from the top of the file, checked first. */
    int b, c;
    score(472, 2470, &b, &c);
    if (b != 2 || c != 2 || all_codes(list) != CODES) {
        printf("The scoring is WRONG.\n");
        return 1;
    }

    printf("Bulls and Cows with 4 different digits.\n");
    int seed = ask_whole("Seed number for the same games again (Enter for a new one): ",
                         0, 1000000, 0);
    if (seed == 0) {
        seed = (int)(time(NULL) % 1000000) + 1;
    }
    srand((unsigned int)seed);
    printf("The seed is %d.\n", seed);

    while (1) {
        printf("\n1 You guess my secret\n2 I guess your secret\n"
               "3 I play against all 5040 secrets\n0 Quit\n");
        int choice = ask_whole("Choice (Enter for 1): ", 0, 3, 1);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1: you_guess(list); break;
        case 2: computer_guesses(list); break;
        case 3: play_all(list); break;
        }
    }
    printf("Bye!\n");
    return 0;
}
