/* Day 11: Huffman coding, a tree that gives short codes to common letters
 *
 * Normally every character takes 8 bits. But in most text some letters
 * (like e and the space) are much more common than others (like z). If
 * common letters got short codes and rare ones longer codes, the whole
 * text would need fewer bits. Huffman coding finds the best such codes.
 *
 * 1. Count how many times each character appears.
 * 2. Make one leaf for each character, with its count.
 * 3. Take the two nodes with the SMALLEST counts, and join them under a
 *    new node whose count is their sum. Put the new node back.
 * 4. Repeat until only one node is left: that is the root of the tree.
 *
 * The code of a character is the path from the root to its leaf: 0 for
 * going left and 1 for going right. Rare characters were joined first,
 * so they end up deep in the tree with long codes. No code is the start
 * of another code (every character is at a leaf), so the bits can be
 * read back without any spaces between the codes.
 *
 * Finding the two smallest nodes again and again is the job of a min
 * heap: an array where every node is smaller than its two children (the
 * children of index i are at 2*i + 1 and 2*i + 2), like the max heap in
 * day09_heap_sort.c turned upside down.
 *
 * Shows: a tree of structs built from the leaves up, a min heap of
 *        pointers, recursion to find the codes, draw the tree and free
 *        it, and decoding by walking the tree bit by bit.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn, strlen, strcmp, strcpy */

#define MAX_TEXT 500
#define CHARS 256

typedef struct Node {
    int count;
    int order;             /* breaks ties, so the tree is always the same */
    unsigned char ch;      /* only used in a leaf */
    struct Node *left, *right;
} Node;

typedef struct {
    Node *item[CHARS];
    int size;
} Heap;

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
    line[strcspn(line, "\r")] = '\0';
}

Node *new_node(int count, int order, unsigned char ch, Node *left, Node *right)
{
    Node *n = malloc(sizeof *n);
    if (n == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    n->count = count;
    n->order = order;
    n->ch = ch;
    n->left = left;
    n->right = right;
    return n;
}

/* 1 if node a should come out of the heap before node b. */
int smaller(const Node *a, const Node *b)
{
    if (a->count != b->count) {
        return a->count < b->count;
    }
    return a->order < b->order;
}

void heap_push(Heap *h, Node *n)
{
    int i = h->size++;
    h->item[i] = n;
    /* Move the new node up while it is smaller than its parent. */
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!smaller(h->item[i], h->item[parent])) {
            break;
        }
        Node *t = h->item[i];
        h->item[i] = h->item[parent];
        h->item[parent] = t;
        i = parent;
    }
}

Node *heap_pop(Heap *h)
{
    Node *top = h->item[0];
    h->item[0] = h->item[--h->size];
    /* Move the node now at the top down below its smaller child. */
    int i = 0;
    while (1) {
        int left = 2 * i + 1, right = 2 * i + 2, small = i;
        if (left < h->size && smaller(h->item[left], h->item[small])) {
            small = left;
        }
        if (right < h->size && smaller(h->item[right], h->item[small])) {
            small = right;
        }
        if (small == i) {
            break;
        }
        Node *t = h->item[i];
        h->item[i] = h->item[small];
        h->item[small] = t;
        i = small;
    }
    return top;
}

/* Build the tree from the counts. Prints each join. */
Node *build_tree(const int count[CHARS])
{
    Heap heap;
    heap.size = 0;
    int order = 0;
    for (int c = 0; c < CHARS; c++) {
        if (count[c] > 0) {
            heap_push(&heap, new_node(count[c], order++, (unsigned char)c, NULL, NULL));
        }
    }
    if (heap.size == 0) {
        return NULL;
    }
    int joins = 0;
    while (heap.size > 1) {
        Node *a = heap_pop(&heap);
        Node *b = heap_pop(&heap);
        Node *joined = new_node(a->count + b->count, order++, 0, a, b);
        if (joins < 8) {
            printf("  join %d and %d into %d\n", a->count, b->count, joined->count);
        } else if (joins == 8) {
            printf("  ...\n");
        }
        joins++;
        heap_push(&heap, joined);
    }
    printf("  %d join%s in all, the root counts all %d characters.\n",
           joins, joins == 1 ? "" : "s", heap.item[0]->count);
    return heap.item[0];
}

/* Walk the tree and write the code of every leaf into codes. */
void find_codes(const Node *n, char *path, int depth, char codes[CHARS][CHARS])
{
    if (n->left == NULL) {
        path[depth] = '\0';
        /* A tree with only one leaf still needs a code of 1 bit. */
        strcpy(codes[n->ch], depth == 0 ? "0" : path);
        return;
    }
    path[depth] = '0';
    find_codes(n->left, path, depth + 1, codes);
    path[depth] = '1';
    find_codes(n->right, path, depth + 1, codes);
}

/* A character as it should be shown: a space or a control code would
 * be invisible, so they get a name. */
void show_char(unsigned char c)
{
    if (c == ' ') {
        printf("space");
    } else if (c == '\t') {
        printf("tab  ");
    } else if (c < 32 || c > 126) {
        printf("x%02X  ", c);
    } else {
        printf("'%c'  ", c);
    }
}

/* Draw the tree on its side: the right branch is above, the left below. */
void draw(const Node *n, int depth)
{
    if (n == NULL) {
        return;
    }
    draw(n->right, depth + 1);
    printf("  %*s", depth * 6, "");
    if (n->left == NULL) {
        show_char(n->ch);
        printf(" %d\n", n->count);
    } else {
        printf("(%d)\n", n->count);
    }
    draw(n->left, depth + 1);
}

void free_tree(Node *n)
{
    if (n == NULL) {
        return;
    }
    free_tree(n->left);
    free_tree(n->right);
    free(n);
}

/* Read the bits back by walking the tree. Returns the number of
 * characters written to out. */
int decode(const Node *root, const char *bits, char *out)
{
    int len = 0;
    const Node *n = root;
    for (int i = 0; bits[i] != '\0'; i++) {
        if (root->left != NULL) {          /* more than one leaf */
            n = (bits[i] == '0') ? n->left : n->right;
        }
        if (n->left == NULL) {
            out[len++] = (char)n->ch;
            n = root;
        }
    }
    out[len] = '\0';
    return len;
}

void compress(const char *text)
{
    int count[CHARS] = {0};
    int len = (int)strlen(text);
    for (int i = 0; i < len; i++) {
        count[(unsigned char)text[i]]++;
    }

    printf("\nBuilding the tree:\n");
    Node *root = build_tree(count);

    static char codes[CHARS][CHARS];
    char path[CHARS];
    for (int c = 0; c < CHARS; c++) {
        codes[c][0] = '\0';
    }
    find_codes(root, path, 0, codes);

    int kinds = 0;
    for (int c = 0; c < CHARS; c++) {
        if (count[c] > 0) {
            kinds++;
        }
    }
    if (kinds <= 16) {
        printf("\nThe tree on its side (left branch = 0 is below, right = 1 above):\n\n");
        draw(root, 0);
    } else {
        printf("\n(%d different characters, too many to draw the tree.)\n", kinds);
    }

    /* The table, most common first. */
    printf("\n  Char   Count  Code\n");
    long total_bits = 0;
    int shown[CHARS] = {0};
    for (int k = 0; k < kinds; k++) {
        int best = -1;
        for (int c = 0; c < CHARS; c++) {
            if (count[c] > 0 && !shown[c] && (best < 0 || count[c] > count[best])) {
                best = c;
            }
        }
        shown[best] = 1;
        printf("  ");
        show_char((unsigned char)best);
        printf("  %4d  %s\n", count[best], codes[best]);
        total_bits += (long)count[best] * (long)strlen(codes[best]);
    }

    /* Join the codes of all the characters. */
    static char bits[MAX_TEXT * CHARS];
    bits[0] = '\0';
    size_t used = 0;
    for (int i = 0; i < len; i++) {
        const char *code = codes[(unsigned char)text[i]];
        size_t code_len = strlen(code);
        memcpy(bits + used, code, code_len);
        used += code_len;
    }
    bits[used] = '\0';

    printf("\nThe text as bits:\n  ");
    for (size_t i = 0; i < used && i < 192; i++) {
        putchar(bits[i]);
        if (i % 64 == 63) {
            printf("\n  ");
        }
    }
    printf(used > 192 ? "...\n" : "\n");

    long plain_bits = 8L * len;
    printf("\n  Plain text:   %d characters x 8 = %ld bits\n", len, plain_bits);
    size_t bytes = (used + 7) / 8;
    printf("  Huffman code: %zu bits (%zu byte%s when packed 8 to a byte)\n",
           used, bytes, bytes == 1 ? "" : "s");
    printf("  That is %.1f%% of the plain size, %.2f bits per character on average.\n",
           100.0 * (double)used / (double)plain_bits, (double)used / len);
    if (total_bits != (long)used) {
        printf("  Check FAILED: count x code length adds up to %ld.\n", total_bits);
    }
    printf("  (The tree or the table must be stored too, so a very short text\n"
           "  does not really get smaller.)\n");

    char back[MAX_TEXT + 1];
    decode(root, bits, back);
    if (strcmp(back, text) == 0) {
        printf("\nDecoding the bits with the tree gives the same text back.\n");
    } else {
        printf("\nDecoding FAILED, it gave: %s\n", back);
    }

    free_tree(root);
}

int main(void)
{
    char text[MAX_TEXT + 2];
    char line[20];
    const char *example = "this is an example of a huffman tree";

    printf("Huffman coding: short codes for common characters.\n");
    while (1) {
        read_line("\nText to compress (Enter for an example): ", text, sizeof text);
        if (text[0] == '\0') {
            strcpy(text, example);
            printf("  Using: %s\n", text);
        } else if (strlen(text) > MAX_TEXT) {
            printf("  That is longer than %d characters, so only the start is used.\n", MAX_TEXT);
            text[MAX_TEXT] = '\0';
        }
        compress(text);
        read_line("\nAnother text? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
