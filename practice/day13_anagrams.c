/* Day 13: anagrams
 *
 * Two phrases are anagrams when they use exactly the same letters the
 * same number of times, such as "listen" and "silent", or
 * "dormitory" and "dirty room" (spaces, capitals and punctuation are
 * ignored).
 *
 * Choice 1 checks two phrases by counting letters: an array of 26
 * counts, one for each letter, goes up for every letter of the first
 * phrase and down for every letter of the second. They are anagrams
 * when every count ends at 0. When they are not, it says which
 * letters are left over on each side.
 *
 * Choice 2 puts a list of words into groups of anagrams. Each word
 * gets a "key": its letters in alphabetical order, so "listen",
 * "silent" and "enlist" all have the key "eilnst". Sorting the words
 * by key with qsort puts every group next to each other, and one walk
 * down the sorted list prints the groups. Words come from a file
 * (./day13_anagrams words.txt) or a list of 40 built-in words.
 *
 * Choice 3 finds every word in the list that can be made from the
 * letters of a word you type (like a word game): a word fits when no
 * letter is needed more times than it is in yours.
 *
 * Shows: an array of counts indexed by letter - 'a', <ctype.h>, an
 *        array of structs, qsort with two compare functions, strcmp,
 *        and reading words from a file given on the command line.
 */

#include <stdio.h>
#include <stdlib.h>   /* qsort, exit */
#include <string.h>   /* strlen, strcmp, strchr, strcspn */
#include <ctype.h>    /* isalpha, ispunct, tolower */

#define MAX_WORDS 2000
#define WORD_SIZE 32

typedef struct {
    char word[WORD_SIZE];
    char key[WORD_SIZE];
} Entry;

static Entry list[MAX_WORDS];
static int list_count = 0;

static const char *built_in[] = {
    "listen", "silent", "enlist", "tinsel", "inlets", "google", "stop",
    "pots", "tops", "spot", "post", "opts", "night", "thing", "evil",
    "vile", "live", "veil", "study", "heart", "earth", "hater", "rat",
    "tar", "art", "loop", "pool", "polo", "code", "coed", "deco",
    "array", "pointer", "protein", "repoint", "struct", "stack",
    "tacks", "queue", "dusty"
};

/* ---------- letters ---------- */

void count_letters(const char *text, int counts[26], int sign)
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (isalpha((unsigned char)text[i])) {
            int c = tolower((unsigned char)text[i]);
            if (c >= 'a' && c <= 'z') {
                counts[c - 'a'] += sign;
            }
        }
    }
}

int compare_chars(const void *a, const void *b)
{
    return *(const char *)a - *(const char *)b;
}

/* The key is the small letters of the word in alphabetical order. */
void make_key(const char *word, char *key)
{
    int len = 0;
    for (int i = 0; word[i] != '\0' && len < WORD_SIZE - 1; i++) {
        if (isalpha((unsigned char)word[i])) {
            key[len++] = (char)tolower((unsigned char)word[i]);
        }
    }
    key[len] = '\0';
    qsort(key, (size_t)len, 1, compare_chars);
}

/* By key, then by the word itself, so each group is in order too. */
int compare_entries(const void *a, const void *b)
{
    const Entry *x = a;
    const Entry *y = b;
    int by_key = strcmp(x->key, y->key);
    if (by_key != 0) {
        return by_key;
    }
    return strcmp(x->word, y->word);
}

/* ---------- the word list ---------- */

/* Keeps a word made of letters only, in small letters, after taking
 * punctuation off its ends ("Stop," and "tops!" are kept, "don't" is
 * not). Returns 1 if added. */
int add_word(const char *word)
{
    if (list_count >= MAX_WORDS) {
        return 0;
    }
    int start = 0;
    int end = (int)strlen(word);
    while (start < end && ispunct((unsigned char)word[start])) {
        start++;
    }
    while (end > start && ispunct((unsigned char)word[end - 1])) {
        end--;
    }
    char clean[WORD_SIZE];
    int len = 0;
    for (int i = start; i < end; i++) {
        if (!isalpha((unsigned char)word[i]) || len >= WORD_SIZE - 1) {
            return 0;
        }
        clean[len++] = (char)tolower((unsigned char)word[i]);
    }
    if (len == 0) {
        return 0;
    }
    clean[len] = '\0';
    for (int i = 0; i < list_count; i++) {      /* no repeats */
        if (strcmp(list[i].word, clean) == 0) {
            return 0;
        }
    }
    strcpy(list[list_count].word, clean);
    make_key(clean, list[list_count].key);
    list_count++;
    return 1;
}

void load_built_in(void)
{
    for (int i = 0; i < (int)(sizeof built_in / sizeof built_in[0]); i++) {
        add_word(built_in[i]);
    }
}

/* One word on each line, or several split by spaces. */
int load_file(const char *name)
{
    FILE *f = fopen(name, "r");
    if (f == NULL) {
        printf("Could not open %s, so the built-in words are used.\n", name);
        return 0;
    }
    char word[200];
    int skipped = 0;
    while (fscanf(f, "%199s", word) == 1) {
        if (!add_word(word)) {
            skipped++;
        }
    }
    fclose(f);
    printf("Read %d words from %s", list_count, name);
    if (skipped > 0) {
        printf(" (%d skipped: repeated, too long, not only letters, or past %d)",
               skipped, MAX_WORDS);
    }
    printf(".\n");
    if (list_count == 0) {
        printf("There were no words in it, so the built-in words are used.\n");
        return 0;
    }
    return 1;
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

int count_alpha(const char *text)
{
    int n = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        if (isalpha((unsigned char)text[i])) {
            n++;
        }
    }
    return n;
}

/* ---------- the three choices ---------- */

void print_side(const int counts[26], int sign)
{
    int any = 0;
    for (int c = 0; c < 26; c++) {
        int n = counts[c] * sign;
        for (int k = 0; k < n; k++) {
            printf("%c", 'a' + c);
            any = 1;
        }
    }
    if (!any) {
        printf("(nothing)");
    }
    printf("\n");
}

void check_two(void)
{
    char first[200], second[200];
    read_line("\nFirst phrase (Enter for \"dormitory\"): ", first, sizeof first);
    if (first[0] == '\0') {
        strcpy(first, "dormitory");
    }
    read_line("Second phrase (Enter for \"dirty room\"): ", second, sizeof second);
    if (second[0] == '\0') {
        strcpy(second, "dirty room");
    }
    if (count_alpha(first) == 0 || count_alpha(second) == 0) {
        printf("  Each phrase needs at least one letter.\n");
        return;
    }

    int counts[26] = {0};
    count_letters(first, counts, +1);
    count_letters(second, counts, -1);

    int same = 1;
    for (int c = 0; c < 26; c++) {
        if (counts[c] != 0) {
            same = 0;
        }
    }
    if (same) {
        printf("  Yes: \"%s\" and \"%s\" are anagrams (%d letters each).\n",
               first, second, count_alpha(first));
    } else {
        printf("  No, they are not anagrams.\n");
        printf("  Only in the first:  ");
        print_side(counts, +1);
        printf("  Only in the second: ");
        print_side(counts, -1);
    }
}

void show_groups(void)
{
    Entry *sorted = malloc(sizeof(Entry) * (size_t)list_count);
    if (sorted == NULL) {
        printf("Out of memory.\n");
        return;
    }
    memcpy(sorted, list, sizeof(Entry) * (size_t)list_count);
    qsort(sorted, (size_t)list_count, sizeof(Entry), compare_entries);

    int groups = 0, in_groups = 0, biggest = 0;
    printf("\n");
    for (int i = 0; i < list_count; ) {
        int j = i;
        while (j < list_count && strcmp(sorted[j].key, sorted[i].key) == 0) {
            j++;
        }
        int size = j - i;              /* words i to j - 1 share a key */
        if (size >= 2) {
            printf("  %-10s ", sorted[i].key);
            for (int k = i; k < j; k++) {
                printf(" %s", sorted[k].word);
            }
            printf("\n");
            groups++;
            in_groups += size;
            if (size > biggest) {
                biggest = size;
            }
        }
        i = j;
    }
    if (groups == 0) {
        printf("  No two words in the list are anagrams.\n");
    } else {
        printf("  %d group%s, %d of the %d words are in one, the biggest has %d words.\n",
               groups, groups == 1 ? "" : "s", in_groups, list_count, biggest);
    }
    free(sorted);
}

void words_from_letters(void)
{
    char letters[200];
    read_line("\nYour letters (Enter for \"pointers\"): ", letters, sizeof letters);
    if (letters[0] == '\0') {
        strcpy(letters, "pointers");
    }
    if (count_alpha(letters) == 0) {
        printf("  Please type some letters.\n");
        return;
    }
    int have[26] = {0};
    count_letters(letters, have, +1);

    /* print the words that fit, longest first */
    int found = 0;
    for (int len = WORD_SIZE - 1; len >= 1; len--) {
        for (int i = 0; i < list_count; i++) {
            if ((int)strlen(list[i].word) != len) {
                continue;
            }
            int need[26] = {0};
            count_letters(list[i].word, need, +1);
            int fits = 1;
            for (int c = 0; c < 26; c++) {
                if (need[c] > have[c]) {
                    fits = 0;
                    break;
                }
            }
            if (fits) {
                if (len == count_alpha(letters)) {
                    printf("  %-12s (uses every letter)\n", list[i].word);
                } else {
                    printf("  %s\n", list[i].word);
                }
                found++;
            }
        }
    }
    printf("  %d word%s can be made from \"%s\".\n", found, found == 1 ? "" : "s", letters);
}

int main(int argc, char *argv[])
{
    printf("Anagrams\n");
    if (argc > 2) {
        printf("Usage: %s [file of words]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        if (!load_file(argv[1])) {
            list_count = 0;
            load_built_in();
        }
    } else {
        load_built_in();
        printf("Using %d built-in words (give a file name to use your own).\n", list_count);
    }

    char line[100];
    while (1) {
        printf("\n1. Are two phrases anagrams?\n");
        printf("2. Groups of anagrams in the word list\n");
        printf("3. Words that can be made from your letters\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            check_two();
        } else if (strcmp(line, "2") == 0) {
            show_groups();
        } else if (strcmp(line, "3") == 0) {
            words_from_letters();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
