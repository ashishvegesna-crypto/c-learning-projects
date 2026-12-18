/* Day 7: a binary search tree
 *
 * Each node holds a number and two pointers: left and right. Smaller
 * numbers go to the left, bigger ones to the right. Because of that,
 * visiting left, then the node, then right ("in order") prints the
 * numbers sorted, and a search only has to follow one path down.
 *
 * Shows: a struct with two pointers to its own type, recursion on a
 *        tree, malloc and free, and a sideways drawing of the tree.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn */

typedef struct Node {
    int value;
    struct Node *left;        /* smaller numbers */
    struct Node *right;       /* bigger numbers */
} Node;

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

/* Ask for a whole number between min and max, again until it is valid. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Put a number in its place. Returns the root of the (sub)tree.
 * *added becomes 1 if it was added, 0 if it was already in the tree,
 * or -1 if there was not enough memory. */
Node *insert(Node *root, int value, int *added)
{
    if (root == NULL) {
        Node *node = malloc(sizeof *node);
        if (node == NULL) {
            *added = -1;
            return NULL;
        }
        node->value = value;
        node->left = NULL;
        node->right = NULL;
        *added = 1;
        return node;
    }
    if (value < root->value) {
        root->left = insert(root->left, value, added);
    } else if (value > root->value) {
        root->right = insert(root->right, value, added);
    } else {
        *added = 0;                /* no duplicates in this tree */
    }
    return root;
}

/* Follow one path down. Returns how many nodes were looked at,
 * as a negative number if the value was not found. */
int search(const Node *root, int value)
{
    int steps = 0;
    while (root != NULL) {
        steps++;
        printf("  looked at %d", root->value);
        if (value == root->value) {
            printf(": found\n");
            return steps;
        }
        if (value < root->value) {
            printf(", go left\n");
            root = root->left;
        } else {
            printf(", go right\n");
            root = root->right;
        }
    }
    printf("  reached an empty place\n");
    return -steps;
}

/* Left, node, right: prints the numbers from smallest to largest. */
void print_in_order(const Node *root)
{
    if (root == NULL) {
        return;
    }
    print_in_order(root->left);
    printf("%d ", root->value);
    print_in_order(root->right);
}

int count_nodes(const Node *root)
{
    if (root == NULL) {
        return 0;
    }
    return 1 + count_nodes(root->left) + count_nodes(root->right);
}

/* Number of levels: an empty tree has 0, a single node has 1. */
int height(const Node *root)
{
    if (root == NULL) {
        return 0;
    }
    int left = height(root->left);
    int right = height(root->right);
    return 1 + (left > right ? left : right);
}

/* Draw the tree turned on its side: the root is on the left and the
 * bigger numbers are at the top. Tilt your head to the left to see it. */
void draw(const Node *root, int depth)
{
    if (root == NULL) {
        return;
    }
    draw(root->right, depth + 1);
    printf("  %*s%d\n", depth * 6, "", root->value);
    draw(root->left, depth + 1);
}

/* Free the children before the node itself. */
void free_tree(Node *root)
{
    if (root == NULL) {
        return;
    }
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

int main(void)
{
    Node *root = NULL;

    printf("Binary search tree: smaller numbers go left, bigger go right.\n");
    printf("Try adding 50, 30, 70, 20, 40, 60, 80.\n");

    while (1) {
        printf("\n1. Add a number\n2. Search\n3. Print in order\n4. Draw the tree\n5. Quit\n");
        int choice = ask_whole("Choose 1 to 5: ", 1, 5);

        if (choice == 1) {
            if (count_nodes(root) >= 50) {
                printf("  The tree is full (50 numbers is enough to practise).\n");
                continue;
            }
            int added;
            int value = ask_whole("Number to add (-999 to 999): ", -999, 999);
            root = insert(root, value, &added);
            if (added) {
                printf("  Added %d.\n", value);
            } else if (added == 0) {
                printf("  %d is already in the tree.\n", value);
            } else {
                printf("  Not enough memory: %d was not added.\n", value);
            }
        } else if (choice == 2) {
            int value = ask_whole("Number to find (-999 to 999): ", -999, 999);
            int steps = search(root, value);
            if (steps > 0) {
                printf("  %d is in the tree (%d step%s).\n", value, steps, steps == 1 ? "" : "s");
            } else {
                printf("  %d is not in the tree (%d step%s).\n", value, -steps, -steps == 1 ? "" : "s");
            }
        } else if (choice == 3) {
            if (root == NULL) {
                printf("  The tree is empty.\n");
            } else {
                printf("  ");
                print_in_order(root);
                printf("\n");
            }
        } else if (choice == 4) {
            if (root == NULL) {
                printf("  The tree is empty.\n");
            } else {
                draw(root, 0);
                printf("  %d number%s, %d level%s.\n", count_nodes(root),
                       count_nodes(root) == 1 ? "" : "s", height(root),
                       height(root) == 1 ? "" : "s");
            }
        } else {
            free_tree(root);
            printf("Goodbye!\n");
            return 0;
        }
    }
}
