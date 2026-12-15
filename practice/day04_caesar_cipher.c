/* Day 4: Caesar cipher
 *
 * Julius Caesar hid messages by moving every letter a fixed number of
 * places along the alphabet. With a shift of 3: A->D, B->E, ... X->A.
 * To decode, shift back by the same amount.
 *
 * Shows: strings (char arrays), <ctype.h>, a loop over characters,
 *        and % to wrap around from Z back to A.
 *        This is a puzzle, NOT real security: anyone can break it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen */
#include <ctype.h>    /* isupper, islower */

/* Ask for a whole number between min and max. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Shift every letter by 'shift' places (can be negative). Other
 * characters, such as spaces and digits, are left alone. */
void shift_text(char *text, int shift)
{
    for (int i = 0; text[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)text[i];
        if (isupper(ch)) {
            /* 26 is added so the % never sees a negative number */
            text[i] = (char)('A' + (ch - 'A' + shift % 26 + 26) % 26);
        } else if (islower(ch)) {
            text[i] = (char)('a' + (ch - 'a' + shift % 26 + 26) % 26);
        }
    }
}

int main(void)
{
    char text[200];

    int mode = ask_whole("1 = encode, 2 = decode: ", 1, 2);
    int shift = ask_whole("Shift (1-25): ", 1, 25);

    printf("Text (up to %d characters): ", (int)sizeof text - 2);
    if (fgets(text, sizeof text, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        return 1;
    }
    if (strchr(text, '\n') == NULL && !feof(stdin)) {
        printf("That line is too long. Please use a shorter text.\n");
        return 1;
    }
    text[strcspn(text, "\r\n")] = '\0';        /* remove the newline */
    if (text[0] == '\0') {
        printf("Nothing to do: the text is empty.\n");
        return 1;
    }

    shift_text(text, mode == 1 ? shift : -shift);
    printf("%s: %s\n", mode == 1 ? "Encoded" : "Decoded", text);
    return 0;
}
