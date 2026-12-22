/* Day 11: merge sort on a linked list, and finding a loop in a list
 *
 * day07_merge_sort.c sorted an ARRAY and needed a helper array for the
 * merging. A linked list can be merge sorted with no extra memory at
 * all, because merging only changes the next pointers of the nodes that
 * are already there. Splitting a list in half uses two pointers: "slow"
 * moves 1 node at a time and "fast" moves 2, so when fast reaches the
 * end, slow is in the middle.
 *
 *   sort(list):
 *     a list of 0 or 1 nodes is already sorted
 *     split it into two halves at the middle
 *     sort each half (recursion)
 *     merge the two sorted halves by always taking the smaller front node
 *
 * The same two speeds find a LOOP (Floyd's "tortoise and hare"). If the
 * last node points back to an earlier node by mistake, walking the list
 * never ends. But if slow and fast both walk it, fast gains one node per
 * step and must land on slow inside the loop. Then:
 *   - keeping one where they met and walking the other round once gives
 *     the length of the loop, and
 *   - putting one pointer back at the head and moving both 1 at a time,
 *     they meet exactly where the loop starts.
 *
 * Shows: a list sorted by changing pointers only, slow and fast pointers,
 *        recursion on lists, a pointer to a pointer for the tail of the
 *        merged list, and breaking a loop so every node can be freed.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free, rand, srand, strtol */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <errno.h>    /* errno */
#include <time.h>     /* time */

#define MAX_TYPED 16
#define BIG 20000

typedef struct Node {
    int value;
    struct Node *next;
} Node;

long comparisons = 0;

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

Node *push_front(Node *head, int value)
{
    Node *n = malloc(sizeof *n);
    if (n == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    n->value = value;
    n->next = head;
    return n;
}

void free_list(Node *head)
{
    while (head != NULL) {
        Node *next = head->next;
        free(head);
        head = next;
    }
}

void print_list(const Node *head)
{
    printf("[");
    for (const Node *n = head; n != NULL; n = n->next) {
        printf("%d%s", n->value, n->next != NULL ? " " : "");
    }
    printf("]");
}

int length(const Node *head)
{
    int count = 0;
    for (; head != NULL; head = head->next) {
        count++;
    }
    return count;
}

/* Cut the list in two at the middle. Returns the head of the second half. */
Node *split(Node *head)
{
    Node *slow = head, *fast = head->next;
    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
    }
    Node *second = slow->next;
    slow->next = NULL;
    return second;
}

/* Join two sorted lists into one by relinking their nodes. */
Node *merge(Node *a, Node *b)
{
    Node *head = NULL;
    Node **tail = &head;      /* where the next node must be hooked on */
    while (a != NULL && b != NULL) {
        comparisons++;
        if (a->value <= b->value) {   /* <= keeps equal numbers in order */
            *tail = a;
            a = a->next;
        } else {
            *tail = b;
            b = b->next;
        }
        tail = &(*tail)->next;
    }
    *tail = (a != NULL) ? a : b;      /* the rest is already sorted */
    return head;
}

Node *merge_sort(Node *head, int depth, int show)
{
    if (head == NULL || head->next == NULL) {
        return head;
    }
    Node *second = split(head);
    if (show) {
        printf("%*ssplit ", depth * 2, "");
        print_list(head);
        printf(" ");
        print_list(second);
        printf("\n");
    }
    head = merge_sort(head, depth + 1, show);
    second = merge_sort(second, depth + 1, show);
    Node *joined = merge(head, second);
    if (show) {
        printf("%*smerge ", depth * 2, "");
        print_list(joined);
        printf("\n");
    }
    return joined;
}

int is_sorted(const Node *head)
{
    for (; head != NULL && head->next != NULL; head = head->next) {
        if (head->value > head->next->value) {
            return 0;
        }
    }
    return 1;
}

long long sum(const Node *head)
{
    long long total = 0;
    for (; head != NULL; head = head->next) {
        total += head->value;
    }
    return total;
}

/* Read up to MAX_TYPED numbers. Enter makes random ones. Returns the list
 * in the order typed. */
Node *read_numbers(void)
{
    char line[300];
    while (1) {
        read_line("Numbers with spaces between them (Enter for 12 random ones): ",
                  line, sizeof line);
        int values[MAX_TYPED];
        int count = 0;
        int ok = 1;
        if (line[0] == '\0') {
            for (count = 0; count < 12; count++) {
                values[count] = rand() % 100;
            }
        } else {
            char *p = line;
            while (ok) {
                while (*p == ' ' || *p == '\t') {
                    p++;
                }
                if (*p == '\0') {
                    break;
                }
                char *end;
                errno = 0;
                long v = strtol(p, &end, 10);
                if (end == p || (*end != ' ' && *end != '\t' && *end != '\0')) {
                    printf("  \"%s\" has something that is not a whole number.\n", p);
                    ok = 0;
                } else if (errno == ERANGE || v < -99999 || v > 99999) {
                    printf("  Please keep the numbers from -99999 to 99999.\n");
                    ok = 0;
                } else if (count == MAX_TYPED) {
                    printf("  Please type at most %d numbers.\n", MAX_TYPED);
                    ok = 0;
                } else {
                    values[count++] = (int)v;
                    p = end;
                }
            }
            if (ok && count == 0) {
                printf("  Type at least one number.\n");
                ok = 0;
            }
        }
        if (ok) {
            Node *head = NULL;
            for (int i = count - 1; i >= 0; i--) {
                head = push_front(head, values[i]);
            }
            return head;
        }
    }
}

void sort_typed(void)
{
    Node *head = read_numbers();
    int n = length(head);
    long long before = sum(head);
    printf("\nList: ");
    print_list(head);
    printf("\n\n");
    comparisons = 0;
    head = merge_sort(head, 0, 1);
    printf("\nSorted: ");
    print_list(head);
    printf("\n%ld comparison%s for %d number%s.", comparisons, comparisons == 1 ? "" : "s",
           n, n == 1 ? "" : "s");
    if (is_sorted(head) && length(head) == n && sum(head) == before) {
        printf(" (Checked: in order, and the same numbers.)\n");
    } else {
        printf(" (Something went WRONG.)\n");
    }
    free_list(head);
}

void sort_big(void)
{
    Node *head = NULL;
    for (int i = 0; i < BIG; i++) {
        head = push_front(head, rand() % 1000000);
    }
    comparisons = 0;
    head = merge_sort(head, 0, 0);
    /* log2 of BIG without the maths library: how many halvings to 1. */
    int log2 = 0;
    for (int k = BIG; k > 1; k = (k + 1) / 2) {
        log2++;
    }
    printf("\n%d random numbers: %ld comparisons, and n x log2(n) is about %ld.\n",
           BIG, comparisons, (long)BIG * log2);
    printf("Insertion sort would need about n x n / 4 = %ld.\n", (long)BIG * BIG / 4);
    printf("%s\n", is_sorted(head) && length(head) == BIG ? "Checked: in order." : "WRONG order.");
    free_list(head);
}

/* Floyd's tortoise and hare. Returns 1 if there is a loop, and gives
 * the node where it starts and its length. */
int find_loop(Node *head, Node **start, int *loop_length, int *steps)
{
    Node *slow = head, *fast = head;
    *steps = 0;
    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
        (*steps)++;
        if (slow == fast) {
            int len = 1;
            for (Node *p = slow->next; p != slow; p = p->next) {
                len++;
            }
            *loop_length = len;
            slow = head;
            while (slow != fast) {
                slow = slow->next;
                fast = fast->next;
            }
            *start = slow;
            return 1;
        }
    }
    return 0;
}

void loop_demo(void)
{
    int n = ask_whole("\nHow many nodes in the list? (Enter for 10): ", 1, 1000, 10);
    Node *head = NULL;
    for (int i = n; i >= 1; i--) {
        head = push_front(head, i);    /* nodes hold 1, 2, 3, ... n */
    }
    Node *last = head;
    while (last->next != NULL) {
        last = last->next;
    }
    char question[100];
    snprintf(question, sizeof question,
             "Make node %d point back to node (0 = no loop, Enter for 4): ", n);
    int back = ask_whole(question, 0, n, n >= 4 ? 4 : 1);
    if (back > 0) {
        Node *target = head;
        for (int i = 1; i < back; i++) {
            target = target->next;
        }
        last->next = target;
        printf("  Now node %d points to node %d. Printing the list would never stop:\n  ",
               n, back);
        Node *p = head;
        for (int i = 0; i < 25; i++, p = p->next) {
            printf("%d ", p->value);
        }
        printf("...\n");
    }

    Node *start;
    int loop_length, steps;
    if (find_loop(head, &start, &loop_length, &steps)) {
        printf("  The hare met the tortoise after %d step%s, so there is a loop.\n",
               steps, steps == 1 ? "" : "s");
        printf("  The loop starts at node %d and has %d node%s.\n",
               start->value, loop_length, loop_length == 1 ? "" : "s");
        /* Break it: the node before the start, going round, is the last. */
        Node *p = start;
        while (p->next != start) {
            p = p->next;
        }
        p->next = NULL;
        int count = length(head);
        printf("  Loop broken at node %d, so the list ends again: %d node%s.\n",
               p->value, count, count == 1 ? "" : "s");
    } else {
        printf("  The hare reached the end after %d step%s: there is no loop.\n",
               steps, steps == 1 ? "" : "s");
    }
    free_list(head);
}

int main(void)
{
    char line[50];
    char extra;
    unsigned int seed;

    printf("Merge sort on a linked list, and Floyd's way to find a loop.\n\n");
    while (1) {
        read_line("Seed number for the random numbers (Enter for a new one): ", line, sizeof line);
        if (line[0] == '\0') {
            seed = (unsigned int)time(NULL);
            break;
        }
        if (sscanf(line, "%u %c", &seed, &extra) == 1 && line[0] != '-') {
            break;
        }
        printf("  Please type a whole number from 0 up, or press Enter.\n");
    }
    printf("Seed: %u\n", seed);
    srand(seed);

    while (1) {
        printf("\n1 Sort numbers, showing every split and merge\n"
               "2 Sort %d random numbers and count the comparisons\n"
               "3 Make a loop in a list and find it\n0 Quit\n", BIG);
        int choice = ask_whole("Choice (Enter for 1): ", 0, 3, 1);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1: sort_typed(); break;
        case 2: sort_big(); break;
        case 3: loop_demo(); break;
        }
    }
    printf("Bye!\n");
    return 0;
}
