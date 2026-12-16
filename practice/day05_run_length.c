/* Day 5: run-length encoding
 *
 * Squeezes repeated characters: "aaabccdddd" becomes "a3b1c2d4", and
 * the second option turns it back. This is how some simple image and
 * file formats save space. It is for learning only: it is a way to
 * shrink text, not a way to keep it secret.
 * (It replaces the planned Caesar cipher, which already exists as
 * day04_caesar_cipher.c.)
 *
 * Shows: a loop that counts a run of equal characters, building a
 *        string in a char array, and checking its size before writing.
 *        Digits in the text are not allowed, because they would be
 *        mixed up with the counts.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen, strchr, strcspn */
#include <ctype.h>

#define TEXT_SIZE 60
#define OUT_SIZE 200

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

/* Returns 1 if the text has no digits, otherwise 0. */
int has_no_digits(const char *text)
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (isdigit((unsigned char)text[i])) {
            return 0;
        }
    }
    return 1;
}

void encode(const char *text, char *out)
{
    int length = (int)strlen(text);
    int pos = 0;
    int i = 0;

    while (i < length) {
        int run = 1;
        while (i + run < length && text[i + run] == text[i]) {
            run++;
        }
        /* Each run needs 1 character and up to 2 digits (run <= 60). */
        out[pos++] = text[i];
        pos += sprintf(out + pos, "%d", run);
        i += run;
    }
    out[pos] = '\0';
}

/* Returns 1 if the encoded text is valid and was decoded, otherwise 0. */
int decode(const char *code, char *out, int out_size)
{
    int pos = 0;
    int i = 0;

    while (code[i] != '\0') {
        char c = code[i++];
        if (isdigit((unsigned char)c) || !isdigit((unsigned char)code[i])) {
            return 0;                   /* needs a letter, then a count */
        }
        int count = 0;
        while (isdigit((unsigned char)code[i])) {
            count = count * 10 + (code[i] - '0');
            i++;
            if (count > out_size) {
                return 0;               /* far too big */
            }
        }
        if (count == 0 || pos + count >= out_size) {
            return 0;
        }
        for (int k = 0; k < count; k++) {
            out[pos++] = c;
        }
    }
    out[pos] = '\0';
    return pos > 0;
}

int main(void)
{
    char text[TEXT_SIZE];
    char out[OUT_SIZE];

    printf("Run-length encoding (for learning, not for secrets)\n");
    while (1) {
        printf("\n1. Encode a line\n2. Decode a line\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 3) {
            printf("Goodbye!\n");
            return 0;
        }
        if (choice == 1) {
            read_line("Text (no digits, up to 59 characters): ", text, sizeof text);
            if (text[0] == '\0') {
                printf("  Nothing typed.\n");
            } else if (!has_no_digits(text)) {
                printf("  Please do not use digits.\n");
            } else {
                encode(text, out);
                printf("  Encoded: %s\n  %d characters became %d.\n",
                       out, (int)strlen(text), (int)strlen(out));
            }
        } else {
            read_line("Encoded text, for example a3b1: ", text, sizeof text);
            if (decode(text, out, sizeof out)) {
                printf("  Decoded: %s\n", out);
            } else {
                printf("  That is not valid. Use a letter followed by a count, such as a3b1.\n");
            }
        }
    }
}
