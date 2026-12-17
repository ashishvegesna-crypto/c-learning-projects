/* Day 6: count the lines, words and characters in a text file
 *
 * Reads a file one character at a time with fgetc until EOF. Try it on
 * its own source code: type day06_file_count.c
 *
 * Shows: fopen in read mode, checking for NULL, fgetc and EOF (stored in
 *        an int, not a char), ferror and fclose.
 */

#include <ctype.h>    /* isspace */
#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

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
    char name[200];
    read_line("File name: ", name, sizeof name);

    FILE *file = fopen(name, "r");
    if (file == NULL) {
        printf("Cannot open \"%s\". Check the name and the folder.\n", name);
        return 1;
    }

    long characters = 0, words = 0, lines = 0;
    long length = 0, longest = 0;  /* length of this line, longest line */
    int in_word = 0;
    int last = '\n';
    int ch;                        /* int, because EOF is not a char */

    while ((ch = fgetc(file)) != EOF) {
        characters++;
        if (ch == '\n') {
            lines++;
            length = 0;
        } else {
            length++;
            if (length > longest) {
                longest = length;
            }
        }
        if (isspace(ch)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;           /* a new word starts here */
            words++;
        }
        last = ch;
    }
    if (last != '\n') {
        lines++;                   /* the last line had no Enter */
    }

    if (ferror(file)) {
        printf("Something went wrong while reading the file.\n");
        fclose(file);
        return 1;
    }
    fclose(file);

    printf("\nLines:        %ld\n", lines);
    printf("Words:        %ld\n", words);
    printf("Characters:   %ld\n", characters);
    printf("Longest line: %ld characters\n", longest);
    return 0;
}
