/* Day 9: the Josephus problem with a circular linked list
 *
 * n people stand in a circle, numbered 1 to n. Counting starts at person
 * 1, and every k-th person counted leaves the circle. Counting carries on
 * from the next person, round and round, until only one is left. Who is
 * it?
 *
 * A circular linked list fits this exactly: it is like the list in
 * day06_linked_list.c, but the last node points back to the first one
 * instead of to NULL, so walking "next" goes round forever. We keep a
 * pointer to the person just before the one being counted, because to
 * remove a node from a singly linked list we have to change the "next"
 * of the node before it.
 *
 * For k = 2 there is a neat formula to check the answer: write n as
 * 2^m + extra (with 2^m the biggest power of 2 that fits), and the
 * survivor is 2 * extra + 1.
 *
 * Shows: a circular linked list, a loop that must stop when only one node
 *        is left (it never reaches NULL), malloc and free for each node,
 *        and checking the answer with a recursive formula.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn */

#define MAX_PEOPLE 10000
#define MAX_SHOWN 30   /* print the order people leave only for small circles */

typedef struct Person {
    int number;
    struct Person *next;
} Person;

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

/* Make a circle of people 1 to n. Returns the LAST person (whose next is
 * person 1), or NULL if there is no memory. */
Person *make_circle(int n)
{
    Person *first = NULL, *last = NULL;
    for (int i = 1; i <= n; i++) {
        Person *p = malloc(sizeof *p);
        if (p == NULL) {
            /* Free the ones made so far. The list is not closed yet. */
            while (first != NULL) {
                Person *next = first->next;
                free(first);
                first = next;
            }
            return NULL;
        }
        p->number = i;
        p->next = NULL;
        if (first == NULL) {
            first = p;
        } else {
            last->next = p;
        }
        last = p;
    }
    last->next = first;          /* close the circle */
    return last;
}

void print_circle(const Person *last)
{
    const Person *p = last->next;     /* start at the first person */
    printf("  Circle:");
    do {
        printf(" %d", p->number);
        p = p->next;
    } while (p != last->next);        /* stop when we are back at the start */
    printf("\n");
}

/* Remove every k-th person until one is left. Returns the survivor's
 * number, or -1 if there is no memory. */
int josephus(int n, int k)
{
    Person *before = make_circle(n);  /* the person before the one counted as 1 */
    if (before == NULL) {
        return -1;
    }
    int show = n <= MAX_SHOWN;
    if (show) {
        print_circle(before);
        if (n > 1) {
            printf("  Leaving in this order:");
        } else {
            printf("  Only one person: nobody has to leave.");
        }
    }

    while (before->next != before) {  /* more than one person left */
        /* Count k people: move on k - 1 times, so before->next is the k-th. */
        for (int i = 1; i < k; i++) {
            before = before->next;
        }
        Person *out = before->next;
        before->next = out->next;     /* the circle closes up around the gap */
        if (show) {
            printf(" %d", out->number);
        }
        free(out);
    }
    if (show) {
        printf("\n");
    }

    int survivor = before->number;
    free(before);
    return survivor;
}

/* The same answer without a list, counting from 0:
 * with one person the survivor is person 0, and adding a person to the
 * circle moves the answer k places on. */
int josephus_formula(int n, int k)
{
    if (n == 1) {
        return 0;
    }
    return (josephus_formula(n - 1, k) + k) % n;
}

int main(void)
{
    char question[100];

    printf("The Josephus problem: every k-th person leaves the circle.\n");
    while (1) {
        snprintf(question, sizeof question,
                 "\nPeople in the circle (1 to %d, Enter for 7, 0 to quit): ", MAX_PEOPLE);
        int n = ask_whole(question, 0, MAX_PEOPLE, 7);
        if (n == 0) {
            break;
        }
        int k = ask_whole("Every k-th person leaves. k (1 to 100, Enter for 3): ", 1, 100, 3);

        int survivor = josephus(n, k);
        if (survivor < 0) {
            printf("  Not enough memory for %d people.\n", n);
            continue;
        }
        printf("  Person %d is the last one left.\n", survivor);

        int check = josephus_formula(n, k) + 1;
        printf("  The formula (f(n) = (f(n - 1) + k) %% n) also gives %d: %s.\n",
               check, check == survivor ? "they agree" : "THEY DO NOT AGREE");
        if (k == 2) {
            int power = 1;
            while (power * 2 <= n) {
                power *= 2;
            }
            printf("  For k = 2: %d = %d + %d, and 2 x %d + 1 = %d.\n",
                   n, power, n - power, n - power, 2 * (n - power) + 1);
        }
    }
    printf("Bye!\n");
    return 0;
}
