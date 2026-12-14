/* Day 3: guess the number
 *
 * The computer picks a secret number from 1 to 100 and says
 * "higher" or "lower" after each guess. You have 7 tries:
 * enough to always win by halving the range each time.
 *
 * Shows: rand() with srand(time(NULL)), a loop that ends early,
 *        and counting tries.
 */

#include <time.h>     /* time, for the random seed */
#include <stdio.h>
#include <stdlib.h>   /* exit */

/* Ask for a whole number between min and max. Asks again if the
 * input is not a whole number, has extra text, or is out of range. */
long ask_whole(const char *question, long min, long max)
{
    char line[100];
    long value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%ld %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %ld to %ld.\n", min, max);
    }
}

#define MAX_TRIES 7

int main(void)
{
    srand((unsigned)time(NULL));         /* a new secret each run */
    int secret = rand() % 100 + 1;       /* 1 to 100 */
    int won = 0;

    printf("I am thinking of a number from 1 to 100. You have %d tries.\n", MAX_TRIES);

    for (int tries = 1; tries <= MAX_TRIES && !won; tries++) {
        char question[40];
        snprintf(question, sizeof question, "Guess %d: ", tries);
        int guess = (int)ask_whole(question, 1, 100);

        if (guess == secret) {
            printf("Correct! You got it in %d %s.\n", tries,
                   tries == 1 ? "try" : "tries");
            won = 1;
        } else if (guess < secret) {
            printf("  Higher.\n");
        } else {
            printf("  Lower.\n");
        }
    }

    if (!won) printf("Out of tries. The number was %d.\n", secret);
    return 0;
}
