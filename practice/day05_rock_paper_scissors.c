/* Day 5: rock, paper, scissors
 *
 * Play against the computer. It picks with rand(), you type 1, 2 or 3,
 * and the program keeps the score for wins, losses and draws.
 * Type 0 to stop and see the final score.
 * (Replaces the planned guessing game, which already exists as
 *  day03_guess_number.c.)
 *
 * Shows: rand() with srand(time(NULL)), an array of strings as a lookup
 *        table, and the % trick: (you - computer + 3) % 3 gives 0 for a
 *        draw, 1 for a win and 2 for a loss.
 */

#include <time.h>     /* time, for the random seed */
#include <stdio.h>
#include <stdlib.h>   /* rand, srand */

const char *NAMES[] = { "Rock", "Paper", "Scissors" };

/* Ask for 0 to 3. Asks again on anything else. Returns -1 if the input ended. */
int ask_move(void)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("1 = Rock, 2 = Paper, 3 = Scissors, 0 = stop: ");
        if (fgets(line, sizeof line, stdin) == NULL) {
            return -1;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= 0 && value <= 3) {
            return value;
        }
        printf("  Please type 0, 1, 2 or 3.\n");
    }
}

int main(void)
{
    srand((unsigned)time(NULL));
    int wins = 0, losses = 0, draws = 0;

    while (1) {
        int move = ask_move();
        if (move <= 0) {                 /* 0 = stop, -1 = no more input */
            break;
        }
        int you = move - 1;              /* 0 Rock, 1 Paper, 2 Scissors */
        int computer = rand() % 3;
        printf("  You: %s   Computer: %s  ->  ", NAMES[you], NAMES[computer]);

        /* Paper beats Rock, Scissors beats Paper, Rock beats Scissors:
         * each move beats the one just before it in the list. */
        int result = (you - computer + 3) % 3;
        if (result == 0) {
            printf("Draw.\n");
            draws++;
        } else if (result == 1) {
            printf("You win!\n");
            wins++;
        } else {
            printf("Computer wins.\n");
            losses++;
        }
    }

    printf("\nFinal score: %d won, %d lost, %d drawn (%d rounds).\n",
           wins, losses, draws, wins + losses + draws);
    return 0;
}
