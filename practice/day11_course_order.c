/* Day 11: an order for courses with prerequisites (topological sort)
 *
 * Some courses must be done before others: Programming in C before
 * Data Structures, Data Structures before Algorithms, and so on. Draw
 * an arrow from each course to the courses that need it, and you get a
 * "directed graph". A topological order is a list where every arrow
 * points forwards: no course comes before something it needs.
 *
 * The graph is kept as adjacency lists: each course has a linked list
 * of the courses that need it. This only uses memory for the arrows
 * that are really there (day11_dijkstra.c uses a matrix instead, with a
 * box for every pair of towns).
 *
 * Two ways to find an order:
 *
 *   Kahn's way, by semesters: count the arrows coming into each course
 *   (how many prerequisites it still has). Every course with 0 can be
 *   taken now, all in the same semester. Taking them removes their
 *   arrows, which may bring other courses down to 0 for the next
 *   semester. A queue holds the courses that are ready.
 *
 *   Depth-first search: from a course, first visit every course that
 *   needs it (with recursion), and only then put the course at the
 *   front of the list. A course is coloured WHITE (not seen), GREY (we
 *   are still inside its recursion) or BLACK (done). Meeting a GREY
 *   course again means we have gone round in a circle.
 *
 * If the prerequisites go round in a circle (A needs B, B needs A),
 * there is no order at all. Kahn's way notices that some courses never
 * get to 0, and the search prints the circle it found.
 *
 * Shows: an array of linked lists, malloc and free for each arrow, a
 * queue in an array, recursion with three colours kept in an enum, and
 * an array used as a stack to print the circle.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, strtol */
#include <string.h>   /* strchr, strcspn */

#define COURSES 10

static const char *NAME[COURSES] = {
    "Maths 1",               /* 0 */
    "Programming in C",      /* 1 */
    "Maths 2",               /* 2 */
    "Digital Logic",         /* 3 */
    "Data Structures",       /* 4 */
    "Discrete Maths",        /* 5 */
    "Computer Organisation", /* 6 */
    "Algorithms",            /* 7 */
    "Operating Systems",     /* 8 */
    "Compilers",             /* 9 */
};

typedef struct Arrow {
    int to;                  /* the course that needs this one */
    struct Arrow *next;
} Arrow;

typedef struct {
    Arrow *out[COURSES];     /* out[c]: the courses that need course c */
} Graph;

typedef enum { WHITE, GREY, BLACK } Colour;

/* Read one line. Returns 0 if the input has ended. */
int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
    line[strcspn(line, "\r")] = '\0';
    return 1;
}

int has_arrow(const Graph *g, int from, int to)
{
    for (const Arrow *a = g->out[from]; a != NULL; a = a->next) {
        if (a->to == to) {
            return 1;
        }
    }
    return 0;
}

/* Add an arrow at the end of the list, so lists stay in the order they
 * were typed. Returns 0 if there is no memory. */
int add_arrow(Graph *g, int from, int to)
{
    Arrow *a = malloc(sizeof *a);
    if (a == NULL) {
        return 0;
    }
    a->to = to;
    a->next = NULL;
    Arrow **p = &g->out[from];
    while (*p != NULL) {
        p = &(*p)->next;
    }
    *p = a;
    return 1;
}

/* Remove an arrow. Returns 1 if it was there. */
int remove_arrow(Graph *g, int from, int to)
{
    for (Arrow **p = &g->out[from]; *p != NULL; p = &(*p)->next) {
        if ((*p)->to == to) {
            Arrow *gone = *p;
            *p = gone->next;
            free(gone);
            return 1;
        }
    }
    return 0;
}

void free_graph(Graph *g)
{
    for (int c = 0; c < COURSES; c++) {
        while (g->out[c] != NULL) {
            Arrow *next = g->out[c]->next;
            free(g->out[c]);
            g->out[c] = next;
        }
    }
}

void show_lists(const Graph *g)
{
    printf("\nEach course and the courses that need it:\n");
    for (int c = 0; c < COURSES; c++) {
        printf("  %d %-22s ->", c, NAME[c]);
        if (g->out[c] == NULL) {
            printf(" (nothing)");
        }
        for (const Arrow *a = g->out[c]; a != NULL; a = a->next) {
            printf(" %d%s", a->to, a->next != NULL ? "," : "");
        }
        printf("\n");
    }
}

/* Kahn's way. Prints one line per semester. Returns how many courses
 * got a place (COURSES if there is no circle). */
int by_semesters(const Graph *g)
{
    int needs[COURSES] = {0};    /* prerequisites not taken yet */
    for (int c = 0; c < COURSES; c++) {
        for (const Arrow *a = g->out[c]; a != NULL; a = a->next) {
            needs[a->to]++;
        }
    }

    int queue[COURSES];
    int front = 0, back = 0;
    for (int c = 0; c < COURSES; c++) {
        if (needs[c] == 0) {
            queue[back++] = c;
        }
    }

    printf("\nBy semesters (Kahn's way, taking every course that is ready):\n");
    int semester = 0;
    while (front < back) {
        /* Everything in the queue now is ready this semester. */
        int end = back;
        printf("  Semester %d:", ++semester);
        for (; front < end; front++) {
            int c = queue[front];
            printf(" %s%s", NAME[c], front < end - 1 ? "," : "");
            for (const Arrow *a = g->out[c]; a != NULL; a = a->next) {
                needs[a->to]--;
                if (needs[a->to] == 0) {
                    queue[back++] = a->to;
                }
            }
        }
        printf("\n");
    }

    if (back < COURSES) {
        printf("  Never ready (in a circle of prerequisites, or needing a course that is):\n   ");
        for (int c = 0; c < COURSES; c++) {
            if (needs[c] > 0) {
                printf(" %d %s (still needs %d);", c, NAME[c], needs[c]);
            }
        }
        printf("\n");
    }
    return back;
}

/* What the depth-first search needs to remember. */
typedef struct {
    Colour colour[COURSES];
    int order[COURSES];          /* filled from the back */
    int placed;
    int path[COURSES];           /* the courses we are inside now */
    int depth;
    int circle_found;
} Search;

void visit(const Graph *g, Search *s, int c)
{
    s->colour[c] = GREY;
    s->path[s->depth++] = c;
    for (const Arrow *a = g->out[c]; a != NULL && !s->circle_found; a = a->next) {
        if (s->colour[a->to] == GREY) {
            /* a->to is on the path: print from there round to c. */
            printf("  Circle found: ");
            int start = 0;
            while (s->path[start] != a->to) {
                start++;
            }
            for (int i = start; i < s->depth; i++) {
                printf("%s -> ", NAME[s->path[i]]);
            }
            printf("%s\n", NAME[a->to]);
            s->circle_found = 1;
        } else if (s->colour[a->to] == WHITE) {
            visit(g, s, a->to);
        }
    }
    s->depth--;
    s->colour[c] = BLACK;
    /* Everything that needs c is already placed after it. */
    s->order[COURSES - 1 - s->placed] = c;
    s->placed++;
}

void by_search(const Graph *g)
{
    Search s;
    for (int c = 0; c < COURSES; c++) {
        s.colour[c] = WHITE;
    }
    s.placed = 0;
    s.depth = 0;
    s.circle_found = 0;

    printf("\nOne course at a time (depth-first search):\n");
    for (int c = 0; c < COURSES && !s.circle_found; c++) {
        if (s.colour[c] == WHITE) {
            visit(g, &s, c);
        }
    }
    if (s.circle_found) {
        printf("  So there is no order that works.\n");
        return;
    }
    for (int i = 0; i < COURSES; i++) {
        printf("  %2d. %s\n", i + 1, NAME[s.order[i]]);
    }

    /* Check the answer: every arrow must point forwards in the list. */
    int place[COURSES];
    for (int i = 0; i < COURSES; i++) {
        place[s.order[i]] = i;
    }
    int arrows = 0, wrong = 0;
    for (int c = 0; c < COURSES; c++) {
        for (const Arrow *a = g->out[c]; a != NULL; a = a->next) {
            arrows++;
            if (place[c] > place[a->to]) {
                wrong++;
            }
        }
    }
    if (wrong == 0) {
        printf("  Checked: all %d prerequisites come before the courses that need them.\n", arrows);
    } else {
        printf("  %d of the %d prerequisites come too late!\n", wrong, arrows);
    }
}

/* Read two course numbers such as "4 7". Returns 0 if the line is wrong. */
int read_pair(const char *line, int *from, int *to)
{
    char *end;
    long a = strtol(line, &end, 10);
    if (end == line) {
        return 0;
    }
    char *end2;
    long b = strtol(end, &end2, 10);
    if (end2 == end) {
        return 0;
    }
    while (*end2 == ' ') {
        end2++;
    }
    if (*end2 != '\0' || a < 0 || a >= COURSES || b < 0 || b >= COURSES) {
        return 0;
    }
    *from = (int)a;
    *to = (int)b;
    return 1;
}

int main(void)
{
    Graph g = {{NULL}};
    /* course, then a course that needs it */
    const int start[][2] = {
        {0, 2}, {0, 5}, {1, 4}, {3, 6}, {1, 6}, {4, 7}, {5, 7},
        {6, 8}, {4, 8}, {7, 9}, {5, 9},
    };
    for (size_t i = 0; i < sizeof start / sizeof start[0]; i++) {
        if (!add_arrow(&g, start[i][0], start[i][1])) {
            printf("Out of memory.\n");
            free_graph(&g);
            return 1;
        }
    }

    printf("Course order with prerequisites\n");
    show_lists(&g);
    by_semesters(&g);
    by_search(&g);

    char line[100];
    while (1) {
        printf("\n1. Add a prerequisite   2. Remove one   3. Show the lists\n");
        printf("4. Find an order\n");
        if (!read_line("Choice (Enter to stop): ", line, sizeof line) || line[0] == '\0') {
            break;
        }
        int choice = line[0] - '0';
        if (line[1] != '\0' || choice < 1 || choice > 4) {
            printf("  Please type 1, 2, 3 or 4.\n");
            continue;
        }
        if (choice == 3) {
            show_lists(&g);
            continue;
        }
        if (choice == 4) {
            by_semesters(&g);
            by_search(&g);
            continue;
        }

        if (!read_line("Two course numbers, the one needed first (such as 4 7): ",
                       line, sizeof line)) {
            break;
        }
        int from, to;
        if (!read_pair(line, &from, &to)) {
            printf("  Please type two numbers from 0 to %d.\n", COURSES - 1);
        } else if (from == to) {
            printf("  A course cannot need itself.\n");
        } else if (choice == 1) {
            if (has_arrow(&g, from, to)) {
                printf("  %s already needs %s.\n", NAME[to], NAME[from]);
            } else if (!add_arrow(&g, from, to)) {
                printf("  Out of memory.\n");
            } else {
                printf("  Now %s needs %s.\n", NAME[to], NAME[from]);
            }
        } else {
            if (remove_arrow(&g, from, to)) {
                printf("  %s no longer needs %s.\n", NAME[to], NAME[from]);
            } else {
                printf("  %s did not need %s.\n", NAME[to], NAME[from]);
            }
        }
    }
    free_graph(&g);
    printf("Bye!\n");
    return 0;
}
