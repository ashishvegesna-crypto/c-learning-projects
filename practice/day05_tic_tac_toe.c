/* Day 5: tic-tac-toe for two players
 *
 * Players X and O take turns to choose a square from 1 to 9.
 * The first to get three in a row wins; a full board is a draw.
 *
 *      1 | 2 | 3
 *     ---+---+---
 *      4 | 5 | 6
 *     ---+---+---
 *      7 | 8 | 9
 *
 * Shows: a 3 x 3 2D array, a table of the 8 winning lines, converting
 *        a square number (1 to 9) into a row and column with / and %.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

/* The 8 winning lines, as square numbers 0 to 8 (row * 3 + column). */
const int LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},      /* rows    */
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},      /* columns */
    {0, 4, 8}, {2, 4, 6}                  /* diagonals */
};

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

void show_board(char board[3][3])
{
    printf("\n");
    for (int r = 0; r < 3; r++) {
        printf(" ");
        for (int c = 0; c < 3; c++) {
            /* An empty square shows its number, so players know what to type. */
            char shown = board[r][c] == ' ' ? (char)('1' + r * 3 + c) : board[r][c];
            printf(" %c ", shown);
            if (c < 2) {
                printf("|");
            }
        }
        printf("\n");
        if (r < 2) {
            printf(" ---+---+---\n");
        }
    }
    printf("\n");
}

/* Returns 'X' or 'O' if that player has three in a row, otherwise ' '. */
char find_winner(char board[3][3])
{
    for (int i = 0; i < 8; i++) {
        char a = board[LINES[i][0] / 3][LINES[i][0] % 3];
        char b = board[LINES[i][1] / 3][LINES[i][1] % 3];
        char c = board[LINES[i][2] / 3][LINES[i][2] % 3];
        if (a != ' ' && a == b && b == c) {
            return a;
        }
    }
    return ' ';
}

/* One game. Returns 'X', 'O', or 'D' for a draw. */
char play_game(void)
{
    char board[3][3];
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            board[r][c] = ' ';
        }
    }

    char player = 'X';
    for (int turn = 0; turn < 9; turn++) {
        show_board(board);
        int square;
        while (1) {
            char question[40];
            sprintf(question, "Player %c, choose a square (1-9): ", player);
            square = ask_whole(question, 1, 9) - 1;
            if (board[square / 3][square % 3] == ' ') {
                break;
            }
            printf("  That square is taken.\n");
        }
        board[square / 3][square % 3] = player;

        if (find_winner(board) == player) {
            show_board(board);
            return player;
        }
        player = (player == 'X') ? 'O' : 'X';
    }
    show_board(board);
    return 'D';
}

int main(void)
{
    int wins_x = 0, wins_o = 0, draws = 0;
    char line[100];

    printf("Tic-tac-toe: X goes first.\n");
    while (1) {
        char result = play_game();
        if (result == 'D') {
            printf("It is a draw!\n");
            draws++;
        } else {
            printf("Player %c wins!\n", result);
            if (result == 'X') {
                wins_x++;
            } else {
                wins_o++;
            }
        }
        printf("Score: X %d, O %d, draws %d\n", wins_x, wins_o, draws);

        read_line("Play again? (y = yes, Enter = no): ", line, sizeof line);
        if (line[0] != 'y' && line[0] != 'Y') {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
