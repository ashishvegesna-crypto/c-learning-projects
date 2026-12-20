/* Day 10: finding a word inside a text, the plain way and the KMP way
 *
 * The plain way slides the word along the text one place at a time and
 * compares letters from the start of the word at each place. When a
 * letter does not match, it forgets everything and moves on by 1. For a
 * text of n letters and a word of m letters that can take n * m
 * comparisons.
 *
 * The Knuth-Morris-Pratt (KMP) way never goes back in the text. Before
 * searching, it works out for every place in the word how long a piece
 * at the start of the word is also a piece at the end of what has been
 * matched so far. This is the table `fail`. For the word "abcabd":
 *
 *     word:  a b c a b d
 *     fail:  0 0 0 1 2 0
 *
 * fail[4] = 2 says: after matching "abcab", the last 2 letters "ab" are
 * also the first 2 letters of the word. So if the next letter does not
 * match, we do not start again from 0, we carry on as if "ab" had been
 * matched, and the text position stays where it is.
 *
 * Both functions count the letter comparisons so the two can be
 * compared on the same text.
 *
 * Shows: strings as char arrays, two indexes, a table built by a loop
 *        that uses its own earlier answers, and counting work done.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

#define MAX_TEXT 2000
#define MAX_WORD 100
#define MAX_SHOWN 12      /* positions to print */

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

/* Plain search. Fills found[] with the places the word starts (up to
 * max_found of them) and returns how many places there are in all. */
int plain_search(const char *text, const char *word, int found[], int max_found, long *comparisons)
{
    int n = (int)strlen(text), m = (int)strlen(word), count = 0;
    *comparisons = 0;
    for (int start = 0; start + m <= n; start++) {
        int k = 0;
        while (k < m) {
            (*comparisons)++;
            if (text[start + k] != word[k]) {
                break;
            }
            k++;
        }
        if (k == m) {
            if (count < max_found) {
                found[count] = start;
            }
            count++;
        }
    }
    return count;
}

/* fail[i] is the length of the longest piece at the start of word[0..i]
 * that is also a piece at its end, not counting the whole of it. */
void build_fail(const char *word, int fail[])
{
    int m = (int)strlen(word);
    int k = 0;                    /* length of the piece matched so far */
    fail[0] = 0;
    for (int i = 1; i < m; i++) {
        while (k > 0 && word[i] != word[k]) {
            k = fail[k - 1];      /* fall back to a shorter piece */
        }
        if (word[i] == word[k]) {
            k++;
        }
        fail[i] = k;
    }
}

/* KMP search. Same result as plain_search. */
int kmp_search(const char *text, const char *word, int found[], int max_found, long *comparisons)
{
    int n = (int)strlen(text), m = (int)strlen(word), count = 0;
    int fail[MAX_WORD];
    build_fail(word, fail);

    *comparisons = 0;
    int k = 0;                    /* letters of the word matched so far */
    for (int i = 0; i < n; i++) {
        while (k > 0) {
            (*comparisons)++;
            if (text[i] == word[k]) {
                break;
            }
            k = fail[k - 1];      /* do not move i: try a shorter match */
        }
        if (k == 0) {
            (*comparisons)++;
        }
        if (text[i] == word[k]) {
            k++;
        }
        if (k == m) {
            if (count < max_found) {
                found[count] = i - m + 1;
            }
            count++;
            k = fail[k - 1];      /* overlapping matches are allowed */
        }
    }
    return count;
}

void show_fail_table(const char *word)
{
    int fail[MAX_WORD];
    int m = (int)strlen(word);
    build_fail(word, fail);
    printf("  word:");
    for (int i = 0; i < m; i++) {
        printf(" %c", word[i]);
    }
    printf("\n  fail:");
    for (int i = 0; i < m; i++) {
        printf(" %d", fail[i]);   /* single digits for words up to 9 long; fine to read */
    }
    printf("\n");
}

void report(const char *name, int count, const int found[], long comparisons)
{
    printf("  %-5s %d match%s, %ld comparisons", name, count, count == 1 ? "" : "es", comparisons);
    if (count > 0) {
        printf(", at place");
        for (int i = 0; i < count && i < MAX_SHOWN; i++) {
            printf(" %d", found[i]);
        }
        if (count > MAX_SHOWN) {
            printf(" ...");
        }
    }
    printf("\n");
}

/* Draw the text with ^ under the first match, for short texts. */
void show_first(const char *text, const char *word, int place)
{
    if (strlen(text) > 70) {
        return;
    }
    printf("  %s\n  %*s", text, place, "");
    for (size_t i = 0; i < strlen(word); i++) {
        putchar('^');
    }
    printf("\n");
}

void search_both(const char *text, const char *word)
{
    int found_plain[MAX_SHOWN], found_kmp[MAX_SHOWN];
    long plain_count, kmp_count;
    int a = plain_search(text, word, found_plain, MAX_SHOWN, &plain_count);
    int b = kmp_search(text, word, found_kmp, MAX_SHOWN, &kmp_count);

    printf("\n");
    report("plain", a, found_plain, plain_count);
    report("KMP", b, found_kmp, kmp_count);
    if (a != b || memcmp(found_plain, found_kmp, sizeof(int) * (size_t)(a < MAX_SHOWN ? a : MAX_SHOWN)) != 0) {
        printf("  THE TWO DO NOT AGREE.\n");
        return;
    }
    if (a > 0) {
        show_first(text, word, found_plain[0]);
    }
    if (strlen(word) <= 9) {
        printf("\n  The table KMP builds from the word:\n");
        show_fail_table(word);
    }
}

/* A text of `n` letters made of 'a' with one 'b' at the end, and a word
 * of 'a's with a 'b': the worst case for the plain way. */
void worst_case(void)
{
    static char text[MAX_TEXT + 1];
    char word[MAX_WORD + 1];
    int n = 1500, m = 30;
    memset(text, 'a', (size_t)n);
    text[n] = '\0';
    memset(word, 'a', (size_t)m - 1);
    word[m - 1] = 'b';
    word[m] = '\0';
    printf("\nThe worst case: a text of %d letters 'a' and the word of %d - 1 letters 'a' and a 'b'.\n", n, m);
    search_both(text, word);
}

int main(void)
{
    static char text[MAX_TEXT + 1];
    char word[MAX_WORD + 1];
    const char *sample = "abracadabra: abra then cadabra, and abracadabra again";

    printf("Find a word in a text\n");
    while (1) {
        read_line("\nText (Enter for a sample, w for the worst case, q to quit): ", text, sizeof text);
        if (strcmp(text, "q") == 0) {
            break;
        }
        if (strcmp(text, "w") == 0) {
            worst_case();
            continue;
        }
        if (text[0] == '\0') {
            strcpy(text, sample);
            printf("  Using: %s\n", text);
        }
        while (1) {
            read_line("Word to find (Enter for abra): ", word, sizeof word);
            if (word[0] == '\0') {
                strcpy(word, "abra");
            }
            if (strlen(word) > strlen(text)) {
                printf("  The word is longer than the text. Try a shorter word.\n");
                continue;
            }
            break;
        }
        search_both(text, word);
    }
    printf("Bye!\n");
    return 0;
}
