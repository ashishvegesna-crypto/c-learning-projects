/* Day 5: word count
 *
 * Type a line of text. The program counts the characters, the words
 * and the vowels, and also finds the longest word and the average
 * word length. (day04_text_counter.c counts letter kinds; this one
 * is about words.)
 *
 * Shows: <ctype.h>, a flag (in_word) that remembers whether the last
 *        character was part of a word, and strchr to look a letter up
 *        in a string of vowels.
 */

#include <ctype.h>    /* isspace, tolower */
#include <stdio.h>
#include <string.h>   /* strchr, strcspn */

#define LINE_SIZE 200

int main(void)
{
    char line[LINE_SIZE];

    printf("Type a line of text (up to %d characters): ", LINE_SIZE - 1);
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        return 1;
    }
    int cut = strchr(line, '\n') == NULL && strlen(line) == LINE_SIZE - 1;
    line[strcspn(line, "\n")] = '\0';
    if (cut) {
        printf("(The line was too long, so only the first %d characters are used.)\n",
               LINE_SIZE - 1);
    }

    int characters = 0;       /* every character except spaces */
    int words = 0;
    int vowels = 0;
    int in_word = 0;          /* 1 while we are inside a word  */
    int word_length = 0;      /* length of the word so far     */
    int longest = 0;

    for (int i = 0; line[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)line[i];

        if (isspace(ch)) {
            in_word = 0;
            word_length = 0;
            continue;
        }
        if (!in_word) {       /* a new word starts here */
            in_word = 1;
            words++;
        }
        characters++;
        word_length++;
        if (word_length > longest) {
            longest = word_length;
        }
        if (isalpha(ch) && strchr("aeiou", tolower(ch)) != NULL) {
            vowels++;
        }
    }

    if (words == 0) {
        printf("There is no text in that line.\n");
        return 0;
    }

    printf("Characters (without spaces): %d\n", characters);
    printf("Words:                       %d\n", words);
    printf("Vowels:                      %d\n", vowels);
    printf("Longest word:                %d characters\n", longest);
    printf("Average word length:         %.1f characters\n", (double)characters / words);
    return 0;
}
