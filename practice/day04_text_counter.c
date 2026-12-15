/* Day 4: count the letters in a line of text and reverse it
 *
 * A string in C is an array of char that ends with '\0'. We walk
 * along it with a for loop until we reach that '\0', and use the
 * <ctype.h> helpers to decide what each character is.
 *
 * Shows: strings, fgets, a for loop over characters, <ctype.h>
 *        (isalpha, isdigit, isspace, tolower), and reversing in place.
 */

#include <stdio.h>
#include <string.h>   /* strlen */
#include <ctype.h>    /* isalpha, isdigit, isspace, tolower */

#define MAX_LINE 200

int main(void)
{
    char text[MAX_LINE];

    while (1) {
        printf("Type a line of text (up to %d characters): ", MAX_LINE - 2);
        if (fgets(text, sizeof text, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            return 1;
        }

        /* No newline means the line did not fit. Throw away the rest. */
        if (strchr(text, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("  That line is too long.\n");
            continue;
        }

        text[strcspn(text, "\r\n")] = '\0';     /* remove the newline */
        if (text[0] == '\0') {
            printf("  The line is empty.\n");
            continue;
        }
        break;
    }

    int vowels = 0, consonants = 0, digits = 0, spaces = 0, others = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        /* ctype functions need an unsigned char value */
        unsigned char ch = (unsigned char)text[i];

        if (isalpha(ch)) {
            char lower = (char)tolower(ch);
            if (lower == 'a' || lower == 'e' || lower == 'i'
                || lower == 'o' || lower == 'u') {
                vowels++;
            } else {
                consonants++;
            }
        } else if (isdigit(ch)) {
            digits++;
        } else if (isspace(ch)) {
            spaces++;
        } else {
            others++;
        }
    }

    printf("\nLength:      %d characters\n", (int)strlen(text));
    printf("Vowels:      %d\n", vowels);
    printf("Consonants:  %d\n", consonants);
    printf("Digits:      %d\n", digits);
    printf("Spaces:      %d\n", spaces);
    printf("Other:       %d (punctuation and symbols)\n", others);

    /* Reverse: swap the first and last characters, then move inwards. */
    int length = (int)strlen(text);
    for (int i = 0, j = length - 1; i < j; i++, j--) {
        char temp = text[i];
        text[i] = text[j];
        text[j] = temp;
    }
    printf("\nReversed:    %s\n", text);
    return 0;
}
