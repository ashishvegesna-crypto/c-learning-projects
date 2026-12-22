/* Day 11: a queue at the bank, simulated minute by minute
 *
 * Customers come into a bank at random times and wait in one line for
 * the next free counter. How long do they wait with 1, 2 or 3 counters?
 * This is a SIMULATION: the program plays out a whole day, one minute at
 * a time, using random numbers for when people come and how long each
 * one needs.
 *
 * Every minute:
 *   1. With the chance you chose, a new customer comes in and joins the
 *      back of the line. Each one needs 2 to 6 minutes at a counter.
 *   2. Every counter that is free takes the person at the front.
 *   3. Every busy counter works for one minute.
 *
 * The line is a queue built as a linked list with a pointer to the
 * front AND to the back, so joining at the back and leaving at the
 * front are both quick (day06_queue.c used a fixed array instead, which
 * could fill up). A customer who has not been served when the doors
 * close at the end of the day is still served, with no new people.
 *
 * The same seed gives the same customers whatever the number of
 * counters, so the program can play the same day again with 1 to 5
 * counters and compare. When people come faster than the counters can
 * serve them, the line grows all day long.
 *
 * Shows: a queue as a linked list with front and back pointers, malloc
 *        and free for each customer, an array of structs for the
 *        counters, and rand / srand with a seed.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free, rand, srand */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <time.h>     /* time */

#define MAX_COUNTERS 5
#define MIN_SERVICE 2
#define MAX_SERVICE 6
#define SHOW_MINUTES 20     /* minutes printed in detail */

typedef struct Customer {
    int number;
    int arrived;          /* the minute the customer came in */
    int needs;            /* minutes needed at a counter */
    struct Customer *next;
} Customer;

typedef struct {
    Customer *front, *back;
    int length;
} Queue;

typedef struct {
    int busy_for;         /* minutes of work left, 0 if free */
} Counter;

typedef struct {
    int served, total_wait, longest_wait, longest_line;
    int waiting_at_closing, last_out, busy_minutes;
} Result;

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

/* Join the back of the line. */
void enqueue(Queue *q, int number, int arrived, int needs)
{
    Customer *c = malloc(sizeof *c);
    if (c == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    c->number = number;
    c->arrived = arrived;
    c->needs = needs;
    c->next = NULL;
    if (q->back == NULL) {
        q->front = c;     /* the line was empty */
    } else {
        q->back->next = c;
    }
    q->back = c;
    q->length++;
}

/* Take the customer at the front. The caller must free it. */
Customer *dequeue(Queue *q)
{
    Customer *c = q->front;
    if (c == NULL) {
        return NULL;
    }
    q->front = c->next;
    if (q->front == NULL) {
        q->back = NULL;   /* the line is empty now */
    }
    q->length--;
    return c;
}

void print_line(const Queue *q)
{
    printf("[");
    int shown = 0;
    for (const Customer *c = q->front; c != NULL; c = c->next) {
        if (shown == 8) {
            printf(" ...");
            break;
        }
        printf("%s%d", shown == 0 ? "" : " ", c->number);
        shown++;
    }
    printf("]");
}

/* Play one day. Prints the first minutes if show is 1. */
Result simulate(unsigned int seed, int minutes, int chance, int counters, int show)
{
    Queue q = {NULL, NULL, 0};
    Counter desk[MAX_COUNTERS] = {{0}};
    Result r = {0, 0, 0, 0, 0, 0, 0};
    int next_number = 1;

    srand(seed);
    for (int t = 0; ; t++) {
        int open = t < minutes;
        if (!open && q.length == 0) {
            int all_free = 1;
            for (int k = 0; k < counters; k++) {
                if (desk[k].busy_for > 0) {
                    all_free = 0;
                }
            }
            if (all_free) {
                r.last_out = t;
                break;
            }
        }
        if (t == minutes) {
            r.waiting_at_closing = q.length;
            if (show) {
                printf("  Minute %d: the doors close with %d in the line.\n", t, q.length);
            }
        }
        int detail = show && t < SHOW_MINUTES;
        if (detail) {
            printf("  Minute %2d:", t);
        }

        /* 1. Maybe someone comes in. Two random numbers are always drawn
         *    while the bank is open, so the customers are the same
         *    whatever the number of counters. */
        if (open) {
            int comes = rand() % 100 < chance;
            int needs = MIN_SERVICE + rand() % (MAX_SERVICE - MIN_SERVICE + 1);
            if (comes) {
                enqueue(&q, next_number, t, needs);
                if (detail) {
                    printf(" %d comes in (needs %d min).", next_number, needs);
                }
                next_number++;
            }
        }

        /* 2. Free counters take the person at the front. */
        for (int k = 0; k < counters; k++) {
            if (desk[k].busy_for == 0 && q.front != NULL) {
                Customer *c = dequeue(&q);
                int wait = t - c->arrived;
                r.served++;
                r.total_wait += wait;
                if (wait > r.longest_wait) {
                    r.longest_wait = wait;
                }
                desk[k].busy_for = c->needs;
                if (detail) {
                    printf(" Counter %d takes %d (waited %d).", k + 1, c->number, wait);
                }
                free(c);
            }
        }
        if (q.length > r.longest_line) {
            r.longest_line = q.length;
        }
        if (detail) {
            printf(" Line: ");
            print_line(&q);
            printf("\n");
        }

        /* 3. Busy counters work for one minute. */
        for (int k = 0; k < counters; k++) {
            if (desk[k].busy_for > 0) {
                desk[k].busy_for--;
                r.busy_minutes++;
            }
        }
    }
    if (show && r.last_out > SHOW_MINUTES) {
        printf("  ... (the other minutes are not printed)\n");
    }

    /* Nothing should be left, but free the line anyway. */
    while (q.front != NULL) {
        free(dequeue(&q));
    }
    return r;
}

void print_result(const Result *r, int counters, int minutes)
{
    printf("\n  Customers served:        %d\n", r->served);
    if (r->served > 0) {
        printf("  Average wait:            %.1f minutes\n", (double)r->total_wait / r->served);
    }
    printf("  Longest wait:            %d minutes\n", r->longest_wait);
    printf("  Longest line:            %d people\n", r->longest_line);
    printf("  In the line at closing:  %d\n", r->waiting_at_closing);
    printf("  Last customer left at:   minute %d (%d after closing)\n",
           r->last_out, r->last_out > minutes ? r->last_out - minutes : 0);
    if (r->last_out > 0) {
        printf("  Counters were busy:      %.0f%% of the time\n",
               100.0 * r->busy_minutes / ((double)r->last_out * counters));
    }
}

int main(void)
{
    char line[50];
    char extra;
    unsigned int seed;

    printf("A day at the bank: customers wait in one line for %d to %d counters.\n",
           1, MAX_COUNTERS);
    printf("Each customer needs %d to %d minutes at a counter.\n\n", MIN_SERVICE, MAX_SERVICE);

    while (1) {
        int minutes = ask_whole("Minutes the bank is open (Enter for 240): ", 10, 1000, 240);
        int chance = ask_whole("Chance in percent that someone comes in each minute (Enter for 40): ",
                               1, 100, 40);
        int counters = ask_whole("Number of counters (Enter for 2): ", 1, MAX_COUNTERS, 2);

        while (1) {
            read_line("Seed number (Enter for a new day): ", line, sizeof line);
            if (line[0] == '\0') {
                seed = (unsigned int)time(NULL);
                break;
            }
            if (sscanf(line, "%u %c", &seed, &extra) == 1 && line[0] != '-') {
                break;
            }
            printf("  Please type a whole number from 0 up, or press Enter.\n");
        }
        printf("Seed: %u\n\n", seed);

        Result r = simulate(seed, minutes, chance, counters, 1);
        print_result(&r, counters, minutes);

        /* The average customer needs 4 minutes, so the counters can only
         * keep up if chance / 100 x 4 is less than the number of them. */
        double load = chance / 100.0 * (MIN_SERVICE + MAX_SERVICE) / 2.0;
        printf("\n  On average %.2f minutes of work come in each minute, so at least\n"
               "  %d counter%s needed to keep up.\n",
               load, (int)load + 1, (int)load + 1 == 1 ? " is" : "s are");

        printf("\nThe same day with each number of counters:\n\n");
        printf("  Counters  Served  Avg wait  Longest wait  Longest line  Last out\n");
        for (int k = 1; k <= MAX_COUNTERS; k++) {
            Result s = simulate(seed, minutes, chance, k, 0);
            printf("  %8d  %6d  %8.1f  %12d  %12d  %8d%s\n", k, s.served,
                   s.served > 0 ? (double)s.total_wait / s.served : 0.0,
                   s.longest_wait, s.longest_line, s.last_out,
                   k == counters ? "  <- above" : "");
        }

        read_line("\nAnother day? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
