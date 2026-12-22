/* Day 11: a trie (prefix tree) for finishing words, like a phone keyboard
 *
 * A trie keeps words letter by letter. Each node has 26 children, one
 * for each letter a to z, and a flag that says "a word ends here". The
 * words "for", "free" and "fopen" share the first node for f:
 *
 *   (root)
 *     f
 *     +-- o --- r*
 *     |    \--- p --- e --- n*
 *     \-- r --- e --- e*
 *
 * (* marks the end of a word.) To look up a word, start at the root and
 * follow one child per letter: it takes as many steps as the word has
 * letters, however many words are stored. To finish a word, walk down
 * the letters typed so far and then list every word below that node.
 * Going through the children from a to z gives the words in A to Z
 * order without any sorting.
 *
 * Removing a word clears its flag, and then frees each node on the way
 * back up that no longer leads to any word, so no memory is wasted.
 *
 * It starts with C keywords and library functions.
 *
 * Shows: a struct with an array of 26 pointers to itself, walking a tree
 *        with a loop and with recursion, a buffer that grows and shrinks
 *        one letter at a time, and freeing nodes on the way back up.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, calloc, free */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* isalpha, tolower, isspace */

#define LETTERS 26
#define MAX_WORD 30

typedef struct Node {
    struct Node *child[LETTERS];   /* child[0] is 'a', child[25] is 'z' */
    int is_word;
} Node;

int node_count = 0;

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

Node *new_node(void)
{
    Node *n = calloc(1, sizeof *n);     /* calloc sets every pointer to NULL */
    if (n == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    node_count++;
    return n;
}

/* Make a word small letters only. Returns 0 if it has anything else or
 * is too long, with the reason in why. */
int clean_word(char *word, const char **why)
{
    int len = (int)strlen(word);
    if (len == 0) {
        *why = "it is empty";
        return 0;
    }
    if (len > MAX_WORD) {
        *why = "it is longer than 30 letters";
        return 0;
    }
    for (int i = 0; i < len; i++) {
        if (!isalpha((unsigned char)word[i])) {
            *why = "only the letters a to z are allowed";
            return 0;
        }
        word[i] = (char)tolower((unsigned char)word[i]);
    }
    return 1;
}

/* Add a word. Returns 1 if it is new, 0 if it was there already. */
int insert(Node *root, const char *word)
{
    Node *n = root;
    for (int i = 0; word[i] != '\0'; i++) {
        int k = word[i] - 'a';
        if (n->child[k] == NULL) {
            n->child[k] = new_node();
        }
        n = n->child[k];
    }
    if (n->is_word) {
        return 0;
    }
    n->is_word = 1;
    return 1;
}

/* The node at the end of the letters of prefix, or NULL. */
Node *walk(Node *root, const char *prefix)
{
    Node *n = root;
    for (int i = 0; prefix[i] != '\0' && n != NULL; i++) {
        n = n->child[prefix[i] - 'a'];
    }
    return n;
}

/* Print every word below node n. buffer holds the letters so far. */
int list_words(const Node *n, char *buffer, int depth, int *shown, int limit)
{
    int found = 0;
    if (n->is_word) {
        buffer[depth] = '\0';
        if (*shown < limit) {
            int len = (int)strlen(buffer);
            printf("%s%s", *shown % 6 == 0 ? "\n  " : "", buffer);
            printf("%*s", len < 12 ? 12 - len : 1, "");
        }
        (*shown)++;
        found++;
    }
    for (int k = 0; k < LETTERS; k++) {
        if (n->child[k] != NULL) {
            buffer[depth] = (char)('a' + k);
            found += list_words(n->child[k], buffer, depth + 1, shown, limit);
        }
    }
    return found;
}

int has_children(const Node *n)
{
    for (int k = 0; k < LETTERS; k++) {
        if (n->child[k] != NULL) {
            return 1;
        }
    }
    return 0;
}

/* Remove word from below n. Sets *removed to 1 if it was there. Returns
 * 1 if n itself is no longer needed and the caller should free it. */
int remove_word(Node *n, const char *word, int *removed)
{
    if (word[0] == '\0') {
        if (n->is_word) {
            n->is_word = 0;
            *removed = 1;
        }
    } else {
        int k = word[0] - 'a';
        Node *next = n->child[k];
        if (next != NULL && remove_word(next, word + 1, removed)) {
            free(next);
            node_count--;
            n->child[k] = NULL;
        }
    }
    return !n->is_word && !has_children(n);
}

void free_trie(Node *n)
{
    for (int k = 0; k < LETTERS; k++) {
        if (n->child[k] != NULL) {
            free_trie(n->child[k]);
        }
    }
    free(n);
    node_count--;
}

/* Count the words below n without printing them. */
int count_words(const Node *n)
{
    int total = n->is_word;
    for (int k = 0; k < LETTERS; k++) {
        if (n->child[k] != NULL) {
            total += count_words(n->child[k]);
        }
    }
    return total;
}

/* Split a line at spaces and call add or remove for each word. */
void for_each_word(Node *root, char *line, int adding)
{
    char *word = strtok(line, " \t,");
    if (word == NULL) {
        printf("  No words typed.\n");
    }
    while (word != NULL) {
        const char *why;
        if (!clean_word(word, &why)) {
            printf("  Skipped \"%s\": %s.\n", word, why);
        } else if (adding) {
            if (insert(root, word)) {
                printf("  Added %s.\n", word);
            } else {
                printf("  %s is there already.\n", word);
            }
        } else {
            int removed = 0;
            remove_word(root, word, &removed);
            if (removed) {
                printf("  Removed %s.\n", word);
            } else {
                printf("  %s is not in the trie.\n", word);
            }
        }
        word = strtok(NULL, " \t,");
    }
}

void complete(Node *root, int limit)
{
    char prefix[100];
    char buffer[MAX_WORD + 1];
    const char *why;
    read_line("Start of the word (Enter lists every word): ", prefix, sizeof prefix);
    if (prefix[0] != '\0' && !clean_word(prefix, &why)) {
        printf("  That cannot start a word: %s.\n", why);
        return;
    }
    Node *n = walk(root, prefix);
    if (n == NULL) {
        printf("  No word starts with \"%s\".\n", prefix);
        return;
    }
    strcpy(buffer, prefix);
    int shown = 0;
    int found = list_words(n, buffer, (int)strlen(prefix), &shown, limit);
    printf("\n  %d word%s", found, found == 1 ? "" : "s");
    if (prefix[0] != '\0') {
        printf(" start%s with \"%s\"", found == 1 ? "s" : "", prefix);
    }
    if (found > limit) {
        printf(" (the first %d are shown)", limit);
    }
    printf(".\n");
}

void find(Node *root)
{
    char word[100];
    const char *why;
    read_line("Word to find: ", word, sizeof word);
    if (!clean_word(word, &why)) {
        printf("  That is not a word: %s.\n", why);
        return;
    }
    Node *n = walk(root, word);
    int steps = (int)strlen(word);
    if (n != NULL && n->is_word) {
        printf("  Yes, %s is in the trie (found in %d steps, one per letter).\n", word, steps);
    } else {
        printf("  No, %s is not in the trie.\n", word);
    }
    if (n != NULL) {
        int below = count_words(n) - n->is_word;
        if (below > 0) {
            printf("  %d longer word%s start%s with %s.\n", below, below == 1 ? "" : "s",
                   below == 1 ? "s" : "", word);
        }
    }
}

int main(void)
{
    const char *start[] = {
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "double", "else", "enum", "extern", "float", "for", "goto", "if", "int",
        "long", "register", "return", "short", "signed", "sizeof", "static",
        "struct", "switch", "typedef", "union", "unsigned", "void", "volatile",
        "while", "printf", "scanf", "malloc", "calloc", "realloc", "free",
        "fopen", "fclose", "fgets", "fputs", "fprintf", "fread", "fwrite",
        "strlen", "strcpy", "strcmp", "strcat", "strchr", "strtok", "putchar",
        "getchar", "puts", "exit", "qsort", "rand", "srand"
    };
    int start_count = (int)(sizeof start / sizeof start[0]);

    Node *root = new_node();
    for (int i = 0; i < start_count; i++) {
        insert(root, start[i]);
    }
    printf("A trie that finishes words. It starts with %d C keywords and functions.\n",
           start_count);

    char line[300];
    while (1) {
        printf("\n1 Finish a word\n2 Find a word\n3 Add words\n4 Remove words\n"
               "5 How big is the trie?\n0 Quit\n");
        int choice = ask_whole("Choice (Enter for 1): ", 0, 5, 1);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1:
            complete(root, 60);
            break;
        case 2:
            find(root);
            break;
        case 3:
            read_line("Words to add (spaces between them): ", line, sizeof line);
            for_each_word(root, line, 1);
            break;
        case 4:
            read_line("Words to remove (spaces between them): ", line, sizeof line);
            for_each_word(root, line, 0);
            break;
        case 5: {
            int words = count_words(root);
            printf("  %d words in %d nodes of %zu bytes each (%zu bytes).\n",
                   words, node_count, sizeof(Node), (size_t)node_count * sizeof(Node));
            printf("  Words that start the same way share their first nodes.\n");
            break;
        }
        }
    }

    free_trie(root);
    printf("All nodes freed (%d left). Bye!\n", node_count);
    return 0;
}
