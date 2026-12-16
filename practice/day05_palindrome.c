/* Day 5: palindrome phrase checker
 *
 * Checks whether a phrase reads the same forwards and backwards,
 * ignoring spaces, capital letters and punctuation:
 *     "A man, a plan, a canal: Panama"  is a palindrome.
 * (day03_palindrome.c does the same for numbers.)
 *
 * Shows: two index variables moving towards each other (left and right),
 *        <ctype.h> (isalnum, tolower), and skipping characters in a loop.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen, strchr, strcspn */
#include <ctype.h>

#define TEXT_SIZE 100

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

/* Returns 1 for a palindrome, 0 if not, -1 if there are no letters or digits. */
int check_phrase(const char *text)
{
    int left = 0;
    int right = (int)strlen(text) - 1;
    int seen = 0;                       /* letters and digits compared */

    while (left < right) {
        if (!isalnum((unsigned char)text[left])) {
            left++;                     /* skip a space or symbol on the left */
        } else if (!isalnum((unsigned char)text[right])) {
            right--;                    /* ... and on the right */
        } else {
            if (tolower((unsigned char)text[left]) != tolower((unsigned char)text[right])) {
                return 0;
            }
            seen += 2;
            left++;
            right--;
        }
    }
    /* The middle character (if any) was not compared, but it still counts. */
    if (left == right && isalnum((unsigned char)text[left])) {
        seen++;
    }
    return seen > 0 ? 1 : -1;
}

int main(void)
{
    char text[TEXT_SIZE];

    printf("Palindrome phrase checker (spaces, capitals and punctuation are ignored)\n");
    printf("Press Enter on an empty line to stop.\n");
    while (1) {
        read_line("\nPhrase: ", text, sizeof text);
        if (text[0] == '\0') {
            printf("Goodbye!\n");
            return 0;
        }
        int result = check_phrase(text);
        if (result == 1) {
            printf("  Yes, it is a palindrome.\n");
        } else if (result == 0) {
            printf("  No, it is not a palindrome.\n");
        } else {
            printf("  There are no letters or digits to check.\n");
        }
    }
}
