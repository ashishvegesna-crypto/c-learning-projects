/* Day 10: the game of Nim against a computer that plays perfectly
 *
 * There are 3 heaps of stones. On your turn you take any number of
 * stones (at least 1) from ONE heap. Whoever takes the last stone wins.
 *
 * There is a neat winning rule. XOR all the heap sizes together; this is
 * the "nim-sum". If it is 0 before your turn, any move you make leaves a
 * nim-sum that is not 0, and the other player can always bring it back to
 * 0. So the player who leaves a nim-sum of 0 every time wins.
 *
 * To make the nim-sum 0, find a heap h where (h ^ nim_sum) < h. Reduce
 * that heap to (h ^ nim_sum), because then the total XOR becomes 0. If
 * the nim-sum is already 0 the computer is losing, so it just takes one
 * stone and hopes you make a mistake.
 *
 * The heaps start at 3, 4 and 5, whose nim-sum is 2, so whoever goes
 * first can win. Choose who starts: if you go first you can beat the
 * computer by playing the same rule, and if it goes first it never loses.
 *
 * Shows: the ^ operator on whole numbers, arrays of heaps, a turn loop,
 *        and reading two numbers from one line with sscanf.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define HEAPS 3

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

/* Ask for a whole number between min and max. Enter gives the default. */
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

int nim_sum(const int heap[])
{
    int x = 0;
    for (int i = 0; i < HEAPS; i++) {
        x ^= heap[i];
    }
    return x;
}

int total(const int heap[])
{
    int t = 0;
    for (int i = 0; i < HEAPS; i++) {
        t += heap[i];
    }
    return t;
}

void show(const int heap[])
{
    printf("\n");
    for (int i = 0; i < HEAPS; i++) {
        printf("  Heap %d (%2d): ", i + 1, heap[i]);
        for (int s = 0; s < heap[i]; s++) {
            putchar('O');
        }
        printf("\n");
    }
    printf("  Nim-sum (all heaps XORed): %d\n", nim_sum(heap));
}

/* The computer's move: sets *which (0 to 2) and *take. */
void computer_move(const int heap[], int *which, int *take)
{
    int x = nim_sum(heap);
    if (x != 0) {
        for (int i = 0; i < HEAPS; i++) {
            if ((heap[i] ^ x) < heap[i]) {
                *which = i;
                *take = heap[i] - (heap[i] ^ x);
                return;
            }
        }
    }
    /* Losing anyway: take one stone from the biggest heap. */
    int best = 0;
    for (int i = 1; i < HEAPS; i++) {
        if (heap[i] > heap[best]) {
            best = i;
        }
    }
    *which = best;
    *take = 1;
}

/* Ask for "heap stones", like 2 3. Asks again until the move is allowed. */
void player_move(const int heap[], int *which, int *take)
{
    char line[100];
    while (1) {
        read_line("Your move (heap number and how many stones, like 2 3): ", line, sizeof line);
        int h, n;
        char extra;
        if (sscanf(line, "%d %d %c", &h, &n, &extra) != 2) {
            printf("  Type two numbers, like 2 3.\n");
        } else if (h < 1 || h > HEAPS) {
            printf("  The heaps are numbered 1 to %d.\n", HEAPS);
        } else if (heap[h - 1] == 0) {
            printf("  Heap %d is empty.\n", h);
        } else if (n < 1 || n > heap[h - 1]) {
            printf("  Take from 1 to %d stones from heap %d.\n", heap[h - 1], h);
        } else {
            *which = h - 1;
            *take = n;
            return;
        }
    }
}

int main(void)
{
    printf("Nim: take stones from one heap at a time. Taking the last stone wins.\n");
    int you_wins = 0, computer_wins = 0;
    while (1) {
        int heap[HEAPS] = {3, 4, 5};
        int you_first = ask_whole("\nWho starts? 1 = you, 2 = computer, 0 = quit (Enter for 1): ", 0, 2, 1);
        if (you_first == 0) {
            break;
        }
        int your_turn = you_first == 1;
        printf("  The heaps start at 3, 4 and 5, with a nim-sum of %d. A player who starts\n"
               "  on a nim-sum that is not 0 can always win by making it 0 on every turn.\n",
               nim_sum(heap));
        while (1) {
            show(heap);
            int which, take;
            if (your_turn) {
                player_move(heap, &which, &take);
            } else {
                computer_move(heap, &which, &take);
                printf("  The computer takes %d from heap %d.\n", take, which + 1);
            }
            heap[which] -= take;
            if (total(heap) == 0) {
                show(heap);
                if (your_turn) {
                    printf("\nYou took the last stone. You win!\n");
                    you_wins++;
                } else {
                    printf("\nThe computer took the last stone. It wins.\n");
                    computer_wins++;
                }
                break;
            }
            your_turn = !your_turn;
        }
        printf("Score: you %d, computer %d\n", you_wins, computer_wins);
    }
    printf("Bye!\n");
    return 0;
}
