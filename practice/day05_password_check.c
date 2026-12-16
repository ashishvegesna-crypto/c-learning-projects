/* Day 5: password strength check
 *
 * Checks the length and the kinds of characters in a SAMPLE password
 * and gives it a score. Do NOT type a real password here: use an
 * invented one such as "Sample#2024". Nothing is saved or sent anywhere,
 * but typed text can still be seen on screen.
 *
 * Shows: <ctype.h> (isupper, islower, isdigit, ispunct), counting with
 *        flags, and an if / else if chain for the final rating.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen, strchr, strcspn */
#include <ctype.h>

#define MAX_LENGTH 40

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

int main(void)
{
    char password[MAX_LENGTH + 1];

    printf("Password strength check\n");
    printf("WARNING: never type a real password. Use an invented sample.\n\n");

    read_line("Sample password: ", password, sizeof password);
    int length = (int)strlen(password);
    if (length == 0) {
        printf("Nothing typed. Please run the program again.\n");
        return 1;
    }

    int upper = 0, lower = 0, digits = 0, symbols = 0, spaces = 0;
    for (int i = 0; i < length; i++) {
        unsigned char c = (unsigned char)password[i];
        if (isupper(c)) {
            upper++;
        } else if (islower(c)) {
            lower++;
        } else if (isdigit(c)) {
            digits++;
        } else if (isspace(c)) {
            spaces++;
        } else {
            symbols++;
        }
    }

    printf("\nLength: %d characters\n", length);
    printf("  Capital letters: %d\n  Small letters:   %d\n", upper, lower);
    printf("  Digits:          %d\n  Symbols:         %d\n", digits, symbols);
    if (spaces > 0) {
        printf("  Spaces:          %d\n", spaces);
    }

    /* One point for each kind of character, and for a good length. */
    int score = 0;
    score += (upper > 0) + (lower > 0) + (digits > 0) + (symbols > 0);
    if (length >= 8) {
        score++;
    }
    if (length >= 12) {
        score++;
    }

    printf("\nScore: %d out of 6\n", score);
    if (length < 8) {
        printf("Too short: use at least 8 characters.\n");
    }
    if (upper == 0 || lower == 0) {
        printf("Tip: mix capital and small letters.\n");
    }
    if (digits == 0) {
        printf("Tip: add a digit.\n");
    }
    if (symbols == 0) {
        printf("Tip: add a symbol such as # or !.\n");
    }

    if (score <= 2) {
        printf("Rating: weak\n");
    } else if (score <= 4) {
        printf("Rating: medium\n");
    } else {
        printf("Rating: strong\n");
    }
    printf("(This is only a simple learning check, not a real security test.)\n");
    return 0;
}
