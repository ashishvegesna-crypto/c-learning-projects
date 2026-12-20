/* Day 10: Morse code, with the decoding tree kept in an array
 *
 * In Morse code every letter and digit is a short pattern of dots (.)
 * and dashes (-): A is .-, S is ..., O is ---. Typed out, the letters of
 * a word are split by spaces, and words are split by a / .
 *
 * Encoding is a lookup in a table of strings: the code for 'C' is
 * CODES[2] because 'C' - 'A' is 2.
 *
 * Decoding could search the whole table for each pattern, but there is a
 * neater way. Put the letters in a binary tree: start at the top, go
 * left for a dot and right for a dash, and the place you stop at holds
 * the letter. Like the heap in day09_heap_sort.c, the tree fits in a
 * plain array: the top is at index 1, and from index i a dot goes to
 * 2 * i and a dash to 2 * i + 1. So "-.-" (K) is 1 -> 3 -> 6 -> 13, and
 * tree[13] is 'K'. No pointers or malloc are needed.
 *
 * The program can also draw the code as it would be sent: a dot is 1
 * unit of sound, a dash is 3, the gap inside a letter is 1 unit of
 * silence, between letters 3 and between words 7.
 *
 * Shows: an array of strings, a binary tree stored in an array, walking
 *        a string with two indexes, and toupper / isalpha.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* toupper, isalpha, isdigit, isspace */

#define MAX_LINE 200
#define MAX_CODE 6        /* the longest pattern in the table */
#define TREE_SIZE 128     /* index 1 to 127 covers patterns of up to 6 symbols */

const char *LETTERS[26] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---",
    "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-",
    "..-", "...-", ".--", "-..-", "-.--", "--..",
};
const char *DIGITS[10] = {
    "-----", ".----", "..---", "...--", "....-",
    ".....", "-....", "--...", "---..", "----.",
};

char tree[TREE_SIZE];     /* tree[i] is the character at place i, or 0 */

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* The pattern for a character, or NULL if Morse has none here. */
const char *code_for(char ch)
{
    ch = (char)toupper((unsigned char)ch);
    if (ch >= 'A' && ch <= 'Z') {
        return LETTERS[ch - 'A'];
    }
    if (ch >= '0' && ch <= '9') {
        return DIGITS[ch - '0'];
    }
    return NULL;
}

/* Walk down from the top: left (2 * i) for a dot, right (2 * i + 1) for
 * a dash. Returns the place in the tree, or 0 if the pattern is too long
 * or has other characters. */
int tree_index(const char *code, int length)
{
    int i = 1;
    if (length < 1 || length > MAX_CODE) {
        return 0;
    }
    for (int k = 0; k < length; k++) {
        if (code[k] == '.') {
            i = 2 * i;
        } else if (code[k] == '-') {
            i = 2 * i + 1;
        } else {
            return 0;
        }
    }
    return i;
}

void build_tree(void)
{
    for (int ch = 'A'; ch <= 'Z'; ch++) {
        const char *code = code_for((char)ch);
        tree[tree_index(code, (int)strlen(code))] = (char)ch;
    }
    for (int ch = '0'; ch <= '9'; ch++) {
        const char *code = code_for((char)ch);
        tree[tree_index(code, (int)strlen(code))] = (char)ch;
    }
}

void encode(const char *text)
{
    int first = 1, skipped = 0, word_gap = 0;
    printf("  Morse: ");
    for (int i = 0; text[i] != '\0'; i++) {
        if (isspace((unsigned char)text[i])) {
            word_gap = 1;
            continue;
        }
        const char *code = code_for(text[i]);
        if (code == NULL) {
            skipped++;
            continue;
        }
        if (!first) {
            printf(word_gap ? " / " : " ");
        }
        printf("%s", code);
        first = 0;
        word_gap = 0;
    }
    if (first) {
        printf("(nothing to send)");
    }
    printf("\n");
    if (skipped > 0) {
        printf("  (%d character%s with no Morse code here %s left out)\n",
               skipped, skipped == 1 ? "" : "s", skipped == 1 ? "was" : "were");
    }
}

void decode(const char *morse)
{
    char text[MAX_LINE];
    int n = 0, unknown = 0;
    int i = 0;
    while (morse[i] != '\0') {
        if (morse[i] == ' ') {
            i++;
            continue;
        }
        if (morse[i] == '/') {
            if (n > 0 && text[n - 1] != ' ') {
                text[n++] = ' ';
            }
            i++;
            continue;
        }
        /* One pattern runs from i up to the next space or / . */
        int start = i;
        while (morse[i] != '\0' && morse[i] != ' ' && morse[i] != '/') {
            i++;
        }
        int place = tree_index(morse + start, i - start);
        char ch = place != 0 ? tree[place] : 0;
        if (ch == 0) {
            printf("  \"%.*s\" is not a letter or digit.\n", i - start, morse + start);
            ch = '?';
            unknown++;
        }
        text[n++] = ch;
    }
    if (n > 0 && text[n - 1] == ' ') {
        n--;                     /* no space after the last word */
    }
    text[n] = '\0';
    printf("  Text: %s\n", text);
    if (unknown > 0) {
        printf("  (%d pattern%s shown as ?)\n", unknown, unknown == 1 ? "" : "s");
    }
}

/* Draw the sound: = for 1 unit of sound, _ for 1 unit of silence. */
void draw_timing(const char *text)
{
    char line[1000];
    int n = 0, letters = 0, need_gap = 0, gap = 3;

    for (int i = 0; text[i] != '\0'; i++) {
        if (isspace((unsigned char)text[i])) {
            gap = 7;
            continue;
        }
        const char *code = code_for(text[i]);
        if (code == NULL) {
            continue;
        }
        if (n + 7 + 4 * MAX_CODE >= (int)sizeof line) {
            break;               /* keep the drawing inside the array */
        }
        if (need_gap) {
            for (int k = 0; k < gap; k++) {
                line[n++] = '_';
            }
        }
        for (int k = 0; code[k] != '\0'; k++) {
            if (k > 0) {
                line[n++] = '_';               /* gap inside a letter */
            }
            int units = code[k] == '.' ? 1 : 3;
            for (int u = 0; u < units; u++) {
                line[n++] = '=';
            }
        }
        letters++;
        need_gap = 1;
        gap = 3;
    }
    line[n] = '\0';
    if (letters == 0) {
        printf("  Nothing to send.\n");
        return;
    }
    printf("  %s\n", line);
    printf("  %d units long (= is sound, _ is silence).\n", n);
}

void print_table(void)
{
    for (int ch = 'A'; ch <= 'Z'; ch++) {
        printf("  %c %-6s", ch, code_for((char)ch));
        if ((ch - 'A') % 6 == 5) {
            printf("\n");
        }
    }
    printf("\n");
    for (int ch = '0'; ch <= '9'; ch++) {
        printf("  %c %-6s", ch, code_for((char)ch));
        if (ch == '5') {
            printf("\n");
        }
    }
    printf("\n");
}

int main(void)
{
    char line[MAX_LINE];
    build_tree();

    printf("Morse code\n");
    while (1) {
        printf("\n1. Text to Morse\n2. Morse to text\n3. Draw how text sounds\n"
               "4. Show the table\n0. Quit\n");
        int choice = ask_whole("Choice (Enter for 1): ", 0, 4, 1);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1:
            read_line("Text: ", line, sizeof line);
            encode(line);
            break;
        case 2:
            read_line("Morse (spaces between letters, / between words): ", line, sizeof line);
            decode(line);
            break;
        case 3:
            read_line("Text: ", line, sizeof line);
            draw_timing(line);
            break;
        case 4:
            print_table();
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
