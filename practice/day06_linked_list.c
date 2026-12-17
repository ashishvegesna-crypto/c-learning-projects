/* Day 6: a linked list
 *
 * Each node holds a number and a pointer to the next node. The last
 * node points to NULL. Unlike an array, nothing has to be shifted when
 * a number is removed: only one pointer changes.
 *
 * Shows: a struct that points to its own type, malloc and free for each
 *        node, and walking along the list until NULL.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

typedef struct Node {
    int value;
    struct Node *next;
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

/* Add a number at the end. Returns the first node of the list. */
Node *add_last(Node *head, int value)
{
    Node *node = malloc(sizeof *node);
    if (node == NULL) {
        printf("  Not enough memory: not added.\n");
        return head;
    }
    node->value = value;
    node->next = NULL;

    if (head == NULL) {
        return node;               /* the list was empty */
    }
    Node *last = head;
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = node;
    return head;
}

/* Remove the first node with this value. *removed becomes 1 or 0. */
Node *remove_value(Node *head, int value, int *removed)
{
    Node *before = NULL;
    Node *node = head;

    *removed = 0;
    while (node != NULL && node->value != value) {
        before = node;
        node = node->next;
    }
    if (node == NULL) {
        return head;               /* not found */
    }
    if (before == NULL) {
        head = node->next;         /* it was the first node */
    } else {
        before->next = node->next;
    }
    free(node);
    *removed = 1;
    return head;
}

/* Turn every arrow around, so the last node becomes the first. */
Node *reverse(Node *head)
{
    Node *done = NULL;
    while (head != NULL) {
        Node *next = head->next;
        head->next = done;
        done = head;
        head = next;
    }
    return done;
}

void show(const Node *head)
{
    printf("  ");
    for (const Node *n = head; n != NULL; n = n->next) {
        printf("%d -> ", n->value);
    }
    printf("NULL\n");
}

void free_list(Node *head)
{
    while (head != NULL) {
        Node *next = head->next;   /* save it before freeing the node */
        free(head);
        head = next;
    }
}

int main(void)
{
    Node *head = NULL;

    while (1) {
        printf("\n1. Add\n2. Remove\n3. Reverse\n4. Quit\n");
        int choice = ask_whole("Choose 1 to 4: ", 1, 4);

        if (choice == 1) {
            head = add_last(head, ask_whole("Number to add (-9999 to 9999): ", -9999, 9999));
        } else if (choice == 2) {
            int removed;
            int value = ask_whole("Number to remove (-9999 to 9999): ", -9999, 9999);
            head = remove_value(head, value, &removed);
            if (!removed) {
                printf("  %d is not in the list.\n", value);
            }
        } else if (choice == 3) {
            head = reverse(head);
        } else {
            free_list(head);
            printf("Goodbye!\n");
            return 0;
        }
        show(head);
    }
}
