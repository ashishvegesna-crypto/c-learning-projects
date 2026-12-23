/* Day 12: an AVL tree that keeps itself balanced
 *
 * day07_bst.c builds a binary search tree: smaller numbers go left and
 * bigger ones go right. But if the numbers come in order (1, 2, 3, ...),
 * every new number goes to the right of the last one and the "tree" is
 * just a long chain, so searching is as slow as a list.
 *
 * An AVL tree (named after Adelson-Velsky and Landis) fixes this. Every
 * node remembers its HEIGHT (a leaf is 1), and the BALANCE of a node is
 *     height(left) - height(right),
 * which must always be -1, 0 or 1. After an insert or a delete, the
 * program walks back up and, at any node whose balance became 2 or -2,
 * turns part of the tree with a ROTATION:
 *
 *   right rotation at z (left side too tall):     z            y
 *                                                / \          / \
 *                                               y   T4  ->   x   z
 *                                              / \              / \
 *                                             x   T3          T3  T4
 *
 * - left-left:   the new number went into the left child's left side:
 *                one right rotation.
 * - right-right: the same the other way: one left rotation.
 * - left-right:  first a left rotation at the left child, then a right
 *                rotation (and right-left is the mirror of that).
 *
 * A rotation only changes a few pointers and keeps the numbers in order,
 * so the tree is still a search tree. The height then stays below
 * 1.45 x log2(n), so 1000 numbers in order give a height of 10, not 1000.
 *
 * Shows: a struct with two pointers and a height, recursion that returns
 *        the new root of a part of the tree, pointer changes for the
 *        rotations, a sideways drawing, and a self-check on random
 *        inserts and deletes.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, rand, srand, strtol */
#include <string.h>   /* strchr, strcspn, strcpy, strcmp */

typedef struct Node {
    int value;
    int height;
    struct Node *left, *right;
} Node;

int rotations = 0;     /* counted, and printed when show_steps is 1 */
int show_steps = 0;
int no_memory = 0;     /* set by insert() when malloc gives NULL */

int height(const Node *n)
{
    return n == NULL ? 0 : n->height;
}

int bigger(int a, int b)
{
    return a > b ? a : b;
}

void update_height(Node *n)
{
    n->height = 1 + bigger(height(n->left), height(n->right));
}

int balance(const Node *n)
{
    return n == NULL ? 0 : height(n->left) - height(n->right);
}

Node *rotate_right(Node *z)
{
    Node *y = z->left;
    z->left = y->right;   /* T3 moves across */
    y->right = z;
    update_height(z);     /* z is lower now, so it goes first */
    update_height(y);
    rotations++;
    return y;
}

Node *rotate_left(Node *z)
{
    Node *y = z->right;
    z->right = y->left;
    y->left = z;
    update_height(z);
    update_height(y);
    rotations++;
    return y;
}

/* Fix the node if it is out of balance. Returns the new top. */
Node *rebalance(Node *n)
{
    update_height(n);
    int b = balance(n);
    if (b > 1) {
        if (balance(n->left) < 0) {
            if (show_steps) {
                printf("  %d is out of balance (left-right): rotate left at %d, then right at %d.\n",
                       n->value, n->left->value, n->value);
            }
            n->left = rotate_left(n->left);
        } else if (show_steps) {
            printf("  %d is out of balance (left-left): rotate right at %d.\n",
                   n->value, n->value);
        }
        return rotate_right(n);
    }
    if (b < -1) {
        if (balance(n->right) > 0) {
            if (show_steps) {
                printf("  %d is out of balance (right-left): rotate right at %d, then left at %d.\n",
                       n->value, n->right->value, n->value);
            }
            n->right = rotate_right(n->right);
        } else if (show_steps) {
            printf("  %d is out of balance (right-right): rotate left at %d.\n",
                   n->value, n->value);
        }
        return rotate_left(n);
    }
    return n;
}

/* Insert value. *added is set to 1 if it was new. Returns the new root,
 * or the old one if there was no memory (*added stays 0). */
Node *insert(Node *root, int value, int *added)
{
    if (root == NULL) {
        Node *n = malloc(sizeof *n);
        if (n == NULL) {
            no_memory = 1;
            return NULL;
        }
        n->value = value;
        n->height = 1;
        n->left = n->right = NULL;
        *added = 1;
        return n;
    }
    if (value < root->value) {
        Node *child = insert(root->left, value, added);
        if (child != NULL) {
            root->left = child;
        }
    } else if (value > root->value) {
        Node *child = insert(root->right, value, added);
        if (child != NULL) {
            root->right = child;
        }
    } else {
        return root;   /* already there */
    }
    return rebalance(root);
}

/* Delete value. *removed is set to 1 if it was there. */
Node *delete_value(Node *root, int value, int *removed)
{
    if (root == NULL) {
        return NULL;
    }
    if (value < root->value) {
        root->left = delete_value(root->left, value, removed);
    } else if (value > root->value) {
        root->right = delete_value(root->right, value, removed);
    } else {
        *removed = 1;
        if (root->left == NULL || root->right == NULL) {
            Node *child = root->left != NULL ? root->left : root->right;
            free(root);
            return child;   /* 0 or 1 child: the child takes its place */
        }
        /* Two children: copy in the smallest value of the right side,
         * then delete that value from the right side. */
        Node *next = root->right;
        while (next->left != NULL) {
            next = next->left;
        }
        root->value = next->value;
        int dummy = 0;
        root->right = delete_value(root->right, next->value, &dummy);
    }
    return rebalance(root);
}

int count_nodes(const Node *n)
{
    return n == NULL ? 0 : 1 + count_nodes(n->left) + count_nodes(n->right);
}

void free_tree(Node *n)
{
    if (n != NULL) {
        free_tree(n->left);
        free_tree(n->right);
        free(n);
    }
}

/* Drawn sideways: the right side at the top, so tilt your head left. */
void draw(const Node *n, int depth)
{
    if (n == NULL) {
        return;
    }
    draw(n->right, depth + 1);
    printf("  %*s%d", depth * 6, "", n->value);
    if (balance(n) != 0) {
        printf(" (%+d)", balance(n));
    }
    printf("\n");
    draw(n->left, depth + 1);
}

void print_in_order(const Node *n, int *first)
{
    if (n != NULL) {
        print_in_order(n->left, first);
        printf("%s%d", *first ? "" : " ", n->value);
        *first = 0;
        print_in_order(n->right, first);
    }
}

/* Is it a search tree with the right heights and balances? Values must
 * be strictly between low and high. Returns the height, or -1 if not. */
int check(const Node *n, long low, long high)
{
    if (n == NULL) {
        return 0;
    }
    if (n->value <= low || n->value >= high) {
        return -1;
    }
    int l = check(n->left, low, n->value);
    int r = check(n->right, n->value, high);
    if (l < 0 || r < 0 || n->height != 1 + bigger(l, r) || l - r > 1 || r - l > 1) {
        return -1;
    }
    return n->height;
}

/* ---------- a plain search tree, to compare ---------- */

/* Without balancing a sorted list makes a chain, and recursion that deep
 * could use up the stack, so this insert uses a loop. */
Node *plain_insert(Node *root, int value)
{
    Node *n = malloc(sizeof *n);
    if (n == NULL) {
        return root;
    }
    n->value = value;
    n->height = 1;
    n->left = n->right = NULL;
    if (root == NULL) {
        return n;
    }
    Node *at = root;
    while (1) {
        Node **next = value < at->value ? &at->left : &at->right;
        if (*next == NULL) {
            *next = n;
            return root;
        }
        at = *next;
    }
}

int plain_height(const Node *root)
{
    /* Only used on the chain made from sorted numbers, so follow the
     * right pointers. */
    int h = 0;
    for (; root != NULL; root = root->right) {
        h++;
    }
    return h;
}

void free_chain(Node *root)
{
    while (root != NULL) {
        Node *next = root->right;
        free(root);
        root = next;
    }
}

/* ---------- input ---------- */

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

/* Insert (or delete) every number on a line, showing the steps. */
Node *each_number(Node *root, const char *line, int deleting)
{
    const char *p = line;
    while (1) {
        while (*p == ' ' || *p == ',' || *p == '\t') {
            p++;
        }
        if (*p == '\0') {
            return root;
        }
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && *end != ' ' && *end != ',' && *end != '\t')) {
            printf("  Skipping \"%.*s\": not a whole number.\n", (int)strcspn(p, " ,\t"), p);
            p += strcspn(p, " ,\t");
            continue;
        }
        p = end;
        if (value < -99999 || value > 99999) {
            printf("  Skipping %ld: keep the numbers from -99999 to 99999.\n", value);
            continue;
        }
        int done = 0;
        printf("%s %ld\n", deleting ? "Delete" : "Insert", value);
        if (deleting) {
            root = delete_value(root, (int)value, &done);
            if (!done) {
                printf("  %ld is not in the tree.\n", value);
            }
        } else {
            no_memory = 0;
            root = insert(root, (int)value, &done);
            if (no_memory) {
                printf("  There is not enough memory for %ld.\n", value);
            } else if (!done) {
                printf("  %ld is already in the tree.\n", value);
            }
        }
    }
}

void sorted_compare(void)
{
    printf("\nInserting 1, 2, 3, ... in order:\n\n   numbers   plain tree height   AVL height   AVL rotations\n");
    for (int n = 10; n <= 10000; n *= 10) {
        Node *plain = NULL, *avl = NULL;
        rotations = 0;
        for (int v = 1; v <= n; v++) {
            int added = 0;
            plain = plain_insert(plain, v);
            avl = insert(avl, v, &added);
        }
        printf("  %8d %15d %14d %14d\n", n, plain_height(plain), height(avl), rotations);
        free_chain(plain);
        free_tree(avl);
    }
}

int self_check(void)
{
    Node *root = NULL;
    int in[2000] = {0};   /* in[v] is 1 when v is in the tree */
    int size = 0, ok = 1;
    srand(12);
    for (int step = 0; step < 20000 && ok; step++) {
        int v = rand() % 2000, changed = 0;
        if (rand() % 3 == 0) {
            root = delete_value(root, v, &changed);
            if (changed != in[v]) {
                ok = 0;
            }
            if (changed) {
                in[v] = 0;
                size--;
            }
        } else {
            root = insert(root, v, &changed);
            if (changed == in[v]) {
                ok = 0;
            }
            if (changed) {
                in[v] = 1;
                size++;
            }
        }
        if (step % 100 == 0 && (check(root, -1000000L, 1000000L) < 0 || count_nodes(root) != size)) {
            ok = 0;
        }
    }
    if (check(root, -1000000L, 1000000L) < 0 || count_nodes(root) != size) {
        ok = 0;
    }
    printf("Self-check: 20000 random inserts and deletes, tree of %d numbers, height %d: %s\n",
           size, height(root), ok ? "all balanced and in order" : "SOMETHING IS WRONG");
    free_tree(root);
    return ok;
}

int main(void)
{
    char line[300];
    Node *root = NULL;

    printf("An AVL tree: a search tree that rotates to stay balanced.\n");
    self_check();
    rotations = 0;
    show_steps = 1;

    while (1) {
        printf("\n1 Insert numbers\n2 Delete numbers\n3 Draw the tree\n"
               "4 Insert 1, 2, 3, ... in order: plain tree against AVL\n5 Empty the tree\n0 Quit\n");
        if (!read_line("Choice (Enter for 1): ", line, sizeof line)) {
            break;
        }
        if (strcmp(line, "0") == 0) {
            break;
        }
        if (line[0] == '\0' || strcmp(line, "1") == 0 || strcmp(line, "2") == 0) {
            int deleting = strcmp(line, "2") == 0;
            const char *example = deleting ? "40" : "10 20 30 40 50 25";
            printf("Numbers to %s, split by spaces (Enter for %s):\n",
                   deleting ? "delete" : "insert", example);
            if (!read_line("> ", line, sizeof line)) {
                break;
            }
            if (line[0] == '\0') {
                strcpy(line, example);
            }
            root = each_number(root, line, deleting);
            strcpy(line, "3");   /* draw it after every change */
        }
        if (strcmp(line, "3") == 0) {
            if (root == NULL) {
                printf("\n  The tree is empty.\n");
                continue;
            }
            printf("\n  The tree on its side (the right side is at the top), with the\n"
                   "  balance next to any node that is not exactly balanced:\n\n");
            draw(root, 0);
            int first = 1;
            printf("\n  %d numbers, height %d. In order: ", count_nodes(root), height(root));
            print_in_order(root, &first);
            printf("\n  Still an AVL tree? %s\n", check(root, -1000000L, 1000000L) > 0 ? "yes" : "NO");
        } else if (strcmp(line, "4") == 0) {
            int saved = show_steps;
            show_steps = 0;
            sorted_compare();
            show_steps = saved;
        } else if (strcmp(line, "5") == 0) {
            free_tree(root);
            root = NULL;
            printf("  The tree is empty.\n");
        } else {
            printf("  Please type a number from 0 to 5.\n");
        }
    }
    free_tree(root);
    printf("Bye!\n");
    return 0;
}
