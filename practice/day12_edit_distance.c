/* Day 12: edit distance and a small spelling checker
 *
 * How different are two words? The edit distance (Levenshtein distance)
 * is the smallest number of single-letter changes that turn one word
 * into the other, where a change is one of:
 *     insert a letter, delete a letter, or replace one letter by another.
 * "kitten" -> "sitting" is 3: replace k by s, replace e by i, insert g.
 *
 * day11_diff.c only keeps or removes, with a longest common subsequence.
 * Here replacing is allowed too, and dynamic programming again fills a
 * table. d[i][j] is the distance between the first i letters of a and
 * the first j letters of b:
 *     d[i][0] = i          (delete all i letters)
 *     d[0][j] = j          (insert all j letters)
 *     d[i][j] = d[i-1][j-1]                 if a[i-1] == b[j-1]
 *             = 1 + smallest of d[i-1][j]   (delete a[i-1])
 *                               d[i][j-1]   (insert b[j-1])
 *                               d[i-1][j-1] (replace)    otherwise
 * Every box uses only the box above, to the left and above-left, so
 * filling the rows from the top gives the answer in d[len a][len b].
 * Walking back from that corner along the boxes that gave each value
 * lists the changes.
 *
 * Typing "teh" for "the" is a swap of two letters next to each other,
 * which costs 2 in the plain distance. With a fourth kind of change,
 *     d[i][j] = d[i-2][j-2] + 1   if the last two letters are swapped,
 * it costs 1. Both are shown.
 *
 * The spelling checker looks each word of a line up in a list of 75
 * words about computers (and a few short everyday ones) and, for a word
 * that is not there, suggests the words with the smallest distance: at
 * most 2 changes, or 1 for a word of 3 letters or less, because any two
 * short words are only a couple of changes apart.
 *
 * Shows: a 2D table filled from small parts to big ones, walking back
 *        through the table, an array of strings, tolower and isalpha.
 */

#include <stdio.h>
#include <string.h>   /* strlen, strcmp, strchr, strcspn */
#include <ctype.h>    /* tolower, isalpha */

#define MAX_WORD 30
#define MAX_LINE 300

const char *WORDS[] = {
    "algorithm", "argument", "array", "binary", "bit", "boolean", "buffer",
    "byte", "character", "compile", "compiler", "computer", "condition",
    "constant", "data", "debug", "declare", "define", "double", "element",
    "error", "expression", "file", "float", "function", "global", "header",
    "index", "input", "integer", "keyboard", "library", "linker", "list",
    "local", "loop", "memory", "node", "number", "operator", "output",
    "parameter", "pointer", "print", "program", "queue", "recursion",
    "return", "scan", "search", "sort", "stack", "statement", "string",
    "structure", "syntax", "the", "tree", "type", "union", "value",
    "variable", "warning", "while", "word", "a", "an", "and", "for", "in",
    "is", "it", "of", "on", "to"
};
#define WORD_COUNT ((int)(sizeof WORDS / sizeof WORDS[0]))

int smallest3(int x, int y, int z)
{
    int m = x < y ? x : y;
    return m < z ? m : z;
}

/* Fill the table for a and b. With swaps set to 1, swapping two letters
 * next to each other counts as one change. Returns the distance. */
int fill_table(const char *a, const char *b, int d[MAX_WORD + 1][MAX_WORD + 1], int swaps)
{
    int n = (int)strlen(a), m = (int)strlen(b);
    for (int i = 0; i <= n; i++) {
        d[i][0] = i;
    }
    for (int j = 0; j <= m; j++) {
        d[0][j] = j;
    }
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (a[i - 1] == b[j - 1]) {
                d[i][j] = d[i - 1][j - 1];
            } else {
                d[i][j] = 1 + smallest3(d[i - 1][j], d[i][j - 1], d[i - 1][j - 1]);
            }
            if (swaps && i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] &&
                a[i - 1] != a[i - 2] && d[i - 2][j - 2] + 1 < d[i][j]) {
                d[i][j] = d[i - 2][j - 2] + 1;
            }
        }
    }
    return d[n][m];
}

/* The distance only, for the spelling checker. */
int distance(const char *a, const char *b, int swaps)
{
    int d[MAX_WORD + 1][MAX_WORD + 1];
    return fill_table(a, b, d, swaps);
}

void draw_table(const char *a, const char *b, int d[MAX_WORD + 1][MAX_WORD + 1])
{
    int n = (int)strlen(a), m = (int)strlen(b);
    printf("\n       ");
    for (int j = 0; j < m; j++) {
        printf("%3c", b[j]);
    }
    printf("\n");
    for (int i = 0; i <= n; i++) {
        printf("   %c", i == 0 ? ' ' : a[i - 1]);
        for (int j = 0; j <= m; j++) {
            printf("%3d", d[i][j]);
        }
        printf("\n");
    }
}

/* Walk back from the bottom right corner and print the changes in
 * order, by remembering them in arrays first. */
void print_changes(const char *a, const char *b, int d[MAX_WORD + 1][MAX_WORD + 1], int swaps)
{
    char what[2 * MAX_WORD + 2][60];
    int count = 0;
    int i = (int)strlen(a), j = (int)strlen(b);

    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && a[i - 1] == b[j - 1] && d[i][j] == d[i - 1][j - 1]) {
            snprintf(what[count++], sizeof what[0], "keep    %c", a[i - 1]);
            i--;
            j--;
        } else if (swaps && i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] &&
                   a[i - 1] != a[i - 2] && d[i][j] == d[i - 2][j - 2] + 1) {
            snprintf(what[count++], sizeof what[0], "swap    %c%c -> %c%c",
                     a[i - 2], a[i - 1], b[j - 2], b[j - 1]);
            i -= 2;
            j -= 2;
        } else if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + 1) {
            snprintf(what[count++], sizeof what[0], "replace %c -> %c", a[i - 1], b[j - 1]);
            i--;
            j--;
        } else if (i > 0 && d[i][j] == d[i - 1][j] + 1) {
            snprintf(what[count++], sizeof what[0], "delete  %c", a[i - 1]);
            i--;
        } else {
            snprintf(what[count++], sizeof what[0], "insert  %c", b[j - 1]);
            j--;
        }
    }
    for (int k = count - 1; k >= 0; k--) {
        printf("    %s\n", what[k]);
    }
}

/* Read one line. Returns 0 if the input has ended. */
int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

/* Take the first word of a line in small letters. Returns 0 (with a
 * message) if it is empty, too long or not only letters. */
int clean_word(const char *line, char *word)
{
    while (*line == ' ' || *line == '\t') {
        line++;
    }
    int n = 0;
    while (line[n] != '\0' && line[n] != ' ' && line[n] != '\t') {
        if (!isalpha((unsigned char)line[n])) {
            printf("  Please use only letters.\n");
            return 0;
        }
        if (n == MAX_WORD) {
            printf("  A word can have up to %d letters.\n", MAX_WORD);
            return 0;
        }
        word[n] = (char)tolower((unsigned char)line[n]);
        n++;
    }
    word[n] = '\0';
    return 1;
}

void compare_two(void)
{
    char line[MAX_LINE], a[MAX_WORD + 1], b[MAX_WORD + 1];
    if (!read_line("\nFirst word (Enter for kitten): ", line, sizeof line) ||
        !clean_word(line, a)) {
        return;
    }
    if (a[0] == '\0') {
        strcpy(a, "kitten");
    }
    if (!read_line("Second word (Enter for sitting): ", line, sizeof line) ||
        !clean_word(line, b)) {
        return;
    }
    if (b[0] == '\0') {
        strcpy(b, "sitting");
    }

    int d[MAX_WORD + 1][MAX_WORD + 1];
    int plain = fill_table(a, b, d, 0);
    if ((int)strlen(a) <= 12 && (int)strlen(b) <= 16) {
        draw_table(a, b, d);
    } else {
        printf("\n  (The table is drawn only for words of up to 12 and 16 letters.)\n");
    }
    printf("\n  Edit distance from %s to %s: %d\n", a, b, plain);
    print_changes(a, b, d, 0);

    int with_swaps = fill_table(a, b, d, 1);
    if (with_swaps < plain) {
        printf("  When swapping two letters next to each other counts as 1: %d\n", with_swaps);
        print_changes(a, b, d, 1);
    } else {
        printf("  Counting swaps of two letters as 1 does not make it shorter.\n");
    }
}

/* Is the word in the list? */
int known(const char *word)
{
    for (int i = 0; i < WORD_COUNT; i++) {
        if (strcmp(WORDS[i], word) == 0) {
            return 1;
        }
    }
    return 0;
}

void suggest(const char *word)
{
    int limit = strlen(word) <= 3 ? 1 : 2;   /* the most changes to suggest */
    int best = limit + 1;
    for (int i = 0; i < WORD_COUNT; i++) {
        int dist = distance(word, WORDS[i], 1);
        if (dist < best) {
            best = dist;
        }
    }
    if (best > limit) {
        printf("  %-14s not in the list, and nothing close\n", word);
        return;
    }
    printf("  %-14s did you mean", word);
    int first = 1;
    for (int i = 0; i < WORD_COUNT; i++) {
        if (distance(word, WORDS[i], 1) == best) {
            printf("%s %s", first ? "" : ",", WORDS[i]);
            first = 0;
        }
    }
    printf("? (%d change%s)\n", best, best == 1 ? "" : "s");
}

void check_spelling(void)
{
    char line[MAX_LINE];
    if (!read_line("\nType a line (Enter for \"teh pionter to an arary of strng\"):\n> ",
                   line, sizeof line)) {
        return;
    }
    if (line[0] == '\0') {
        strcpy(line, "teh pionter to an arary of strng");
    }

    int words = 0, wrong = 0;
    const char *p = line;
    while (*p != '\0') {
        while (*p != '\0' && !isalpha((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        char word[MAX_WORD + 1];
        int n = 0;
        while (isalpha((unsigned char)*p)) {
            if (n < MAX_WORD) {
                word[n++] = (char)tolower((unsigned char)*p);
            }
            p++;
        }
        word[n] = '\0';
        words++;
        if (!known(word)) {
            wrong++;
            suggest(word);
        }
    }
    if (words == 0) {
        printf("  There were no words in that line.\n");
    } else if (wrong == 0) {
        printf("  All %d word%s are in the list.\n", words, words == 1 ? "" : "s");
    } else {
        printf("  %d of %d words are not in the list of %d words.\n", wrong, words, WORD_COUNT);
    }
}

/* Known answers, checked once at the start. */
int self_check(void)
{
    struct { const char *a, *b; int plain, swaps; } test[] = {
        {"kitten", "sitting", 3, 3}, {"", "abc", 3, 3}, {"abc", "", 3, 3},
        {"same", "same", 0, 0}, {"teh", "the", 2, 1}, {"flaw", "lawn", 2, 2},
        {"intention", "execution", 5, 5}, {"ab", "ba", 2, 1}, {"ca", "abc", 3, 3}
    };
    int n = (int)(sizeof test / sizeof test[0]), bad = 0;
    for (int i = 0; i < n; i++) {
        int p = distance(test[i].a, test[i].b, 0);
        int s = distance(test[i].a, test[i].b, 1);
        int back = distance(test[i].b, test[i].a, 0);   /* the same both ways */
        if (p != test[i].plain || s != test[i].swaps || back != p) {
            printf("  WRONG: \"%s\" and \"%s\" give %d and %d\n", test[i].a, test[i].b, p, s);
            bad++;
        }
    }
    printf("Checked %d pairs of words with known distances: %s\n", n, bad == 0 ? "all right" : "SOME WRONG");
    return bad == 0;
}

int main(void)
{
    printf("Edit distance: the fewest letters to insert, delete or replace.\n");
    self_check();
    while (1) {
        char line[MAX_LINE];
        printf("\n1 Compare two words\n2 Check the spelling of a line\n0 Quit\n");
        if (!read_line("Choice (Enter for 1): ", line, sizeof line)) {
            break;
        }
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            compare_two();
        } else if (strcmp(line, "2") == 0) {
            check_spelling();
        } else if (strcmp(line, "0") == 0) {
            break;
        } else {
            printf("  Please type 1, 2 or 0.\n");
        }
    }
    printf("Bye!\n");
    return 0;
}
