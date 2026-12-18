/* Day 7: hangman
 *
 * The computer picks a secret word and shows one _ for each letter.
 * Guess one letter at a time: a right letter is shown in every place it
 * appears, and a wrong one adds a part to the drawing. Six wrong guesses
 * and the game is lost.
 *
 * Shows: an array of strings to pick from with rand, an array of 26
 *        flags indexed by letter - 'a', and a drawing kept as strings.
 */

#include <ctype.h>    /* isalpha, tolower */
#include <stdio.h>
#include <stdlib.h>   /* exit, rand, srand */
#include <string.h>   /* strchr, strcspn, strcmp, strlen */
#include <time.h>     /* time */

#define MAX_WRONG 6

const char *words[] = {
    "pointer", "variable", "function", "compiler", "keyboard", "program",
    "integer", "boolean", "recursion", "structure", "terminal", "library",
    "algorithm", "memory", "string", "array", "loop", "header",
};
const int word_count = sizeof words / sizeof words[0];

/* The drawing after 0, 1, ... 6 wrong guesses: 5 lines each. */
const char *drawing[MAX_WRONG + 1][5] = {
    {"  +---+", "  |   |", "      |", "      |", "      |"},
    {"  +---+", "  |   |", "  O   |", "      |", "      |"},
    {"  +---+", "  |   |", "  O   |", "  |   |", "      |"},
    {"  +---+", "  |   |", "  O   |", " /|   |", "      |"},
    {"  +---+", "  |   |", "  O   |", " /|\\  |", "      |"},
    {"  +---+", "  |   |", "  O   |", " /|\\  |", " /    |"},
    {"  +---+", "  |   |", "  O   |", " /|\\  |", " / \\  |"},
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

void show(int wrong, const char *secret, const int guessed[26])
{
    printf("\n");
    for (int row = 0; row < 5; row++) {
        printf("%s\n", drawing[wrong][row]);
    }
    printf("=========\n\nWord: ");
    for (int i = 0; secret[i] != '\0'; i++) {
        printf("%c ", guessed[secret[i] - 'a'] ? secret[i] : '_');
    }
    printf("\nTried:");
    for (int letter = 0; letter < 26; letter++) {
        if (guessed[letter]) {
            printf(" %c", 'a' + letter);
        }
    }
    printf("\nWrong guesses left: %d\n", MAX_WRONG - wrong);
}

/* Ask until the player types one new letter. Returns it in lowercase. */
char ask_letter(const int guessed[26])
{
    char line[50];
    while (1) {
        read_line("Your letter: ", line, sizeof line);
        if (strlen(line) != 1 || !isalpha((unsigned char)line[0])) {
            printf("  Please type one letter from a to z.\n");
            continue;
        }
        char letter = (char)tolower((unsigned char)line[0]);
        if (guessed[letter - 'a']) {
            printf("  You already tried %c.\n", letter);
            continue;
        }
        return letter;
    }
}

/* Play one game. Returns 1 if the player found the word. */
int play(void)
{
    const char *secret = words[rand() % word_count];
    int guessed[26] = {0};          /* guessed[0] is 'a', guessed[25] is 'z' */
    int wrong = 0;
    int letters_left = (int)strlen(secret);

    while (wrong < MAX_WRONG && letters_left > 0) {
        show(wrong, secret, guessed);
        char letter = ask_letter(guessed);
        guessed[letter - 'a'] = 1;

        int found = 0;
        for (int i = 0; secret[i] != '\0'; i++) {
            if (secret[i] == letter) {
                found++;
            }
        }
        if (found > 0) {
            printf("  Yes! %c is in the word %d time%s.\n", letter, found, found == 1 ? "" : "s");
            letters_left -= found;
        } else {
            printf("  No %c in the word.\n", letter);
            wrong++;
        }
    }

    show(wrong, secret, guessed);
    if (letters_left == 0) {
        printf("\nYou found \"%s\" with %d wrong guess%s!\n", secret, wrong, wrong == 1 ? "" : "es");
        return 1;
    }
    printf("\nOut of guesses. The word was \"%s\".\n", secret);
    return 0;
}

int main(void)
{
    srand((unsigned)time(NULL));
    int games = 0, wins = 0;

    printf("Hangman: guess the word one letter at a time (%d words about computers).\n", word_count);
    while (1) {
        wins += play();
        games++;
        printf("Score: %d won out of %d.\n", wins, games);

        char answer[20];
        read_line("Play again? Type 1 for yes (Enter means no): ", answer, sizeof answer);
        if (strcmp(answer, "1") != 0) {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
