/* Day 8: the most common words in a text
 *
 * Reads a text file (or lines you type), counts how many times each word
 * appears, and prints the most common ones:
 *
 *     ./day08_word_frequency story.txt        (the 10 most common words)
 *     ./day08_word_frequency story.txt 25     (the 25 most common)
 *     ./day08_word_frequency                  (type lines, then an empty line)
 *
 * (Windows: .\day08_word_frequency.exe story.txt)
 *
 * A word is a run of letters, and an apostrophe inside a word is kept, so
 * "don't" is one word. Capitals are ignored: "The" and "the" are the same.
 * The list of words grows with realloc, so there is no fixed limit on how
 * many different words a file can have.
 *
 * Shows: a growing array of structs, reading one character at a time
 *        with fgetc, qsort with a compare function that looks at two
 *        fields, and command-line arguments.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, realloc, free, qsort, strtol */
#include <string.h>   /* strcmp, strcpy */
#include <ctype.h>    /* isalpha, tolower */

#define MAX_WORD 31   /* longer words are cut to 30 letters */
#define DEFAULT_TOP 10

typedef struct {
    char text[MAX_WORD];
    int count;
} Word;

typedef struct {
    Word *words;      /* array from malloc, grows when it is full */
    int used;
    int room;
    long total;       /* every word read, counting repeats */
} WordList;

/* Add one to the count of text, adding it to the list if it is new.
 * Returns 0 if there is not enough memory. */
int add_word(WordList *list, const char *text)
{
    list->total++;
    for (int i = 0; i < list->used; i++) {
        if (strcmp(list->words[i].text, text) == 0) {
            list->words[i].count++;
            return 1;
        }
    }

    if (list->used == list->room) {
        int new_room = list->room == 0 ? 16 : list->room * 2;
        Word *bigger = realloc(list->words, new_room * sizeof *bigger);
        if (bigger == NULL) {
            return 0;                /* the old list is still there and still valid */
        }
        list->words = bigger;
        list->room = new_room;
    }
    strcpy(list->words[list->used].text, text);
    list->words[list->used].count = 1;
    list->used++;
    return 1;
}

/* Read every word from input. When typing, an empty line ends the input.
 * Returns 0 if there was not enough memory. */
int read_words(FILE *input, int typing, WordList *list)
{
    char word[MAX_WORD];
    int length = 0;
    int ch;
    int at_line_start = 1;

    while ((ch = fgetc(input)) != EOF) {
        if (typing && at_line_start && ch == '\n') {
            break;
        }
        at_line_start = (ch == '\n');

        /* An apostrophe counts only between letters, as in "don't". */
        int part_of_word = isalpha(ch) || (ch == '\'' && length > 0);
        if (part_of_word) {
            if (length < MAX_WORD - 1) {
                word[length++] = (char)tolower(ch);
            }
            continue;
        }
        if (length > 0) {
            if (word[length - 1] == '\'') {
                length--;            /* "students'" ends with one: drop it */
            }
            word[length] = '\0';
            if (!add_word(list, word)) {
                return 0;
            }
            length = 0;
        }
    }
    if (length > 0) {                /* a word right at the end of the file */
        if (word[length - 1] == '\'') {
            length--;
        }
        word[length] = '\0';
        if (!add_word(list, word)) {
            return 0;
        }
    }
    return 1;
}

/* Most common first; words with the same count in A to Z order. */
int by_count(const void *a, const void *b)
{
    const Word *first = a;
    const Word *second = b;
    if (first->count != second->count) {
        return second->count - first->count;
    }
    return strcmp(first->text, second->text);
}

int main(int argc, char *argv[])
{
    WordList list = { NULL, 0, 0, 0 };
    int top = DEFAULT_TOP;
    int ok;

    if (argc > 3) {
        printf("Use: %s [file name] [how many words to show]\n", argv[0]);
        return 1;
    }
    if (argc == 3) {
        char *end;
        long value = strtol(argv[2], &end, 10);
        if (*end != '\0' || end == argv[2] || value < 1 || value > 1000) {
            printf("How many words to show must be a whole number from 1 to 1000, not \"%s\".\n",
                   argv[2]);
            return 1;
        }
        top = (int)value;
    }

    if (argc >= 2) {
        FILE *file = fopen(argv[1], "r");
        if (file == NULL) {
            printf("Could not open %s.\n", argv[1]);
            return 1;
        }
        ok = read_words(file, 0, &list);
        fclose(file);
    } else {
        printf("Type some lines of text, then an empty line:\n");
        ok = read_words(stdin, 1, &list);
    }

    if (!ok) {
        printf("Not enough memory for all the words.\n");
        free(list.words);
        return 1;
    }
    if (list.used == 0) {
        printf("No words found.\n");
        free(list.words);
        return 0;
    }

    qsort(list.words, list.used, sizeof list.words[0], by_count);

    printf("\n%ld word%s, %d different.\n", list.total, list.total == 1 ? "" : "s", list.used);
    if (top > list.used) {
        top = list.used;
    }
    printf("\nThe %d most common:\n", top);
    printf("   #  word                            times     share\n");
    for (int i = 0; i < top; i++) {
        printf("%4d  %-30s %6d  %7.1f%%\n", i + 1, list.words[i].text, list.words[i].count,
               100.0 * list.words[i].count / list.total);
    }

    int once = 0;
    for (int i = 0; i < list.used; i++) {
        if (list.words[i].count == 1) {
            once++;
        }
    }
    printf("\n%d word%s only once.\n", once, once == 1 ? " appears" : "s appear");

    free(list.words);
    return 0;
}
