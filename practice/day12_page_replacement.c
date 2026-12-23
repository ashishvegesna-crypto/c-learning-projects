/* Day 12: page replacement with FIFO, LRU and the best possible choice
 *
 * A computer keeps programs in pages, and only a few pages fit in fast
 * memory at once (the "frames"). When a page is needed and it is in a
 * frame, that is a HIT. If it is not, that is a MISS (a page fault): the
 * page must be read in, and if every frame is full, one page has to go.
 * Which one? The same question comes up in every cache, such as the
 * pictures a web browser keeps.
 *
 * - FIFO throws out the page that came in first. The frames are a queue
 *   in an array that wraps around with %, as in day06_queue.c.
 * - LRU (least recently used) throws out the page that has not been used
 *   for the longest time. The pages are kept in a doubly linked list
 *   from the newest use to the oldest: a hit moves the page to the
 *   front, and the page to throw out is always at the back. To find a
 *   page's node without walking the list, node_of[page] points straight
 *   at it, so every step takes the same short time however many frames
 *   there are.
 * - OPT throws out the page that will be needed again furthest in the
 *   future (or never). It needs to know the future, so a real computer
 *   cannot use it, but it shows the fewest misses possible.
 *
 * A strange thing about FIFO (Belady's anomaly): with the pages
 * 1 2 3 4 1 2 5 1 2 3 4 5 it misses 9 times with 3 frames but 10 times
 * with 4. More memory, more misses! LRU and OPT never do that.
 *
 * Shows: a circular queue in an array, a doubly linked list with malloc
 *        and free, an array of pointers used as a quick lookup table,
 *        and looking ahead in an array.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, strtol */
#include <string.h>   /* strchr, strcspn, strcpy */

#define MAX_PAGES 40      /* length of the list of pages used */
#define PAGE_NUMBERS 100  /* pages are numbered 0 to 99 */
#define MAX_FRAMES 8
#define EMPTY (-1)

typedef enum { FIFO, LRU, OPT } Way;
const char *WAY_NAME[] = {"FIFO", "LRU", "OPT"};

/* ---------- LRU: a doubly linked list ---------- */

typedef struct Node {
    int page;
    struct Node *newer;   /* towards the front */
    struct Node *older;   /* towards the back */
} Node;

typedef struct {
    Node *front;          /* used most recently */
    Node *back;           /* used least recently: the next to go */
    int count;
    Node *node_of[PAGE_NUMBERS];   /* NULL if the page is not in memory */
} Lru;

void lru_start(Lru *l)
{
    l->front = l->back = NULL;
    l->count = 0;
    for (int p = 0; p < PAGE_NUMBERS; p++) {
        l->node_of[p] = NULL;
    }
}

void lru_unlink(Lru *l, Node *n)
{
    if (n->newer != NULL) {
        n->newer->older = n->older;
    } else {
        l->front = n->older;
    }
    if (n->older != NULL) {
        n->older->newer = n->newer;
    } else {
        l->back = n->newer;
    }
}

void lru_push_front(Lru *l, Node *n)
{
    n->newer = NULL;
    n->older = l->front;
    if (l->front != NULL) {
        l->front->newer = n;
    } else {
        l->back = n;
    }
    l->front = n;
}

/* Use a page. Returns 1 for a hit, 0 for a miss, and puts the page that
 * was thrown out in *out (or EMPTY). Returns -1 if there is no memory. */
int lru_use(Lru *l, int page, int frames, int *out)
{
    *out = EMPTY;
    Node *n = l->node_of[page];
    if (n != NULL) {                 /* a hit: move it to the front */
        lru_unlink(l, n);
        lru_push_front(l, n);
        return 1;
    }
    if (l->count == frames) {        /* full: throw out the back one */
        Node *old = l->back;
        lru_unlink(l, old);
        l->node_of[old->page] = NULL;
        *out = old->page;
        free(old);
        l->count--;
    }
    n = malloc(sizeof *n);
    if (n == NULL) {
        return -1;
    }
    n->page = page;
    lru_push_front(l, n);
    l->node_of[page] = n;
    l->count++;
    return 0;
}

void lru_free(Lru *l)
{
    Node *n = l->front;
    while (n != NULL) {
        Node *next = n->older;
        free(n);
        n = next;
    }
    lru_start(l);
}

/* ---------- running one way ---------- */

/* Run the pages through one way of choosing and return the misses, or
 * -1 if there was no memory. With show set, print a line for every page. */
int run(Way way, const int page[], int count, int frames, int show)
{
    int frame[MAX_FRAMES];    /* for FIFO and OPT */
    int used = 0, oldest = 0, misses = 0;
    Lru lru;
    lru_start(&lru);

    if (show) {
        printf("\n%s with %d frame%s", WAY_NAME[way], frames, frames == 1 ? "" : "s");
        if (way == FIFO) {
            printf(" (memory shown from the oldest page in):\n");
        } else if (way == LRU) {
            printf(" (memory shown from the newest use to the oldest):\n");
        } else {
            printf(" (memory shown frame by frame):\n");
        }
    }

    for (int i = 0; i < count; i++) {
        int p = page[i], hit = 0, out = EMPTY;

        if (way == LRU) {
            hit = lru_use(&lru, p, frames, &out);
            if (hit < 0) {
                printf("  Not enough memory.\n");
                lru_free(&lru);
                return -1;
            }
        } else {
            for (int f = 0; f < used; f++) {
                if (frame[f] == p) {
                    hit = 1;
                }
            }
            if (!hit && used < frames) {
                frame[used++] = p;                   /* a free frame */
            } else if (!hit && way == FIFO) {
                out = frame[oldest];                 /* the first one in goes */
                frame[oldest] = p;
                oldest = (oldest + 1) % frames;
            } else if (!hit) {
                /* OPT: the page used again furthest ahead, or never. */
                int victim = 0, furthest = -1;
                for (int f = 0; f < used; f++) {
                    int next = count;                /* "never again" */
                    for (int j = i + 1; j < count; j++) {
                        if (page[j] == frame[f]) {
                            next = j;
                            break;
                        }
                    }
                    if (next > furthest) {
                        furthest = next;
                        victim = f;
                    }
                }
                out = frame[victim];
                frame[victim] = p;
            }
        }
        if (!hit) {
            misses++;
        }

        if (show) {
            printf("  %2d:  ", p);
            if (way == LRU) {
                int shown = 0;
                for (Node *n = lru.front; n != NULL; n = n->older) {
                    printf("%3d", n->page);
                    shown++;
                }
                for (; shown < frames; shown++) {
                    printf("  .");
                }
            } else {
                for (int k = 0; k < frames; k++) {
                    int f = way == FIFO && used == frames ? (oldest + k) % frames : k;
                    if (k < used) {
                        printf("%3d", frame[f]);
                    } else {
                        printf("  .");
                    }
                }
            }
            printf("   %s", hit ? "hit" : "MISS");
            if (out != EMPTY) {
                printf(", %d out", out);
            }
            printf("\n");
        }
    }
    lru_free(&lru);
    if (show) {
        printf("  %d miss%s and %d hit%s out of %d.\n", misses, misses == 1 ? "" : "es",
               count - misses, count - misses == 1 ? "" : "s", count);
    }
    return misses;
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

/* Read the pages from a line. Returns how many, or -1 if it is wrong. */
int parse_pages(const char *line, int page[])
{
    int count = 0;
    const char *p = line;
    while (1) {
        while (*p == ' ' || *p == ',' || *p == '\t') {
            p++;
        }
        if (*p == '\0') {
            return count;
        }
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && *end != ' ' && *end != ',' && *end != '\t')) {
            printf("  Only page numbers, please, split by spaces.\n");
            return -1;
        }
        if (value < 0 || value >= PAGE_NUMBERS) {
            printf("  Page numbers go from 0 to %d.\n", PAGE_NUMBERS - 1);
            return -1;
        }
        if (count == MAX_PAGES) {
            printf("  Only the first %d pages are used.\n", MAX_PAGES);
            return count;
        }
        page[count++] = (int)value;
        p = end;
    }
}

/* Ask for a whole number between min and max. Returns -1 if the input
 * has ended. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    while (1) {
        if (!read_line(question, line, sizeof line)) {
            return -1;
        }
        if (line[0] == '\0') {
            return default_value;
        }
        char *end;
        long value = strtol(line, &end, 10);
        if (end != line && *end == '\0' && value >= min && value <= max) {
            return (int)value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* A table of misses for 1 to MAX_FRAMES frames, with FIFO getting worse
 * marked. */
void table_of_misses(const int page[], int count)
{
    printf("\nMisses for each number of frames:\n\n  frames ");
    for (int f = 1; f <= MAX_FRAMES; f++) {
        printf("%4d", f);
    }
    printf("\n");
    int anomaly = 0;
    for (int w = FIFO; w <= OPT; w++) {
        printf("  %-6s ", WAY_NAME[w]);
        int before = count + 1;
        for (int f = 1; f <= MAX_FRAMES; f++) {
            int m = run((Way)w, page, count, f, 0);
            printf("%3d%c", m, m > before ? '!' : ' ');
            if (m > before) {
                anomaly = 1;
            }
            before = m;
        }
        printf("\n");
    }
    if (anomaly) {
        printf("\n  ! means MORE misses with one more frame: Belady's anomaly.\n");
    }
}

int main(void)
{
    const char *example = "7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1";
    const char *belady = "1 2 3 4 1 2 5 1 2 3 4 5";
    char line[300];
    int page[MAX_PAGES];

    printf("Page replacement: which page leaves memory when a new one comes in?\n");
    while (1) {
        int count;
        while (1) {
            printf("\nType the pages used, from 0 to 99 (up to %d of them),\n", MAX_PAGES);
            printf("b for Belady's example, or Enter for %s:\n", example);
            if (!read_line("> ", line, sizeof line)) {
                printf("Bye!\n");
                return 0;
            }
            if (line[0] == '\0') {
                strcpy(line, example);
            } else if (strcmp(line, "b") == 0 || strcmp(line, "B") == 0) {
                strcpy(line, belady);
            }
            count = parse_pages(line, page);
            if (count > 0) {
                break;
            }
            if (count == 0) {
                printf("  There were no pages in that line.\n");
            }
        }

        int frames = ask_whole("How many frames (1 to 8, Enter for 3)? ", 1, MAX_FRAMES, 3);
        if (frames < 0) {
            break;
        }
        int misses[3];
        for (int w = FIFO; w <= OPT; w++) {
            misses[w] = run((Way)w, page, count, frames, 1);
            if (misses[w] < 0) {
                return 1;
            }
        }
        printf("\nWith %d frame%s: FIFO %d miss%s, LRU %d, OPT %d (the fewest possible).\n",
               frames, frames == 1 ? "" : "s", misses[FIFO], misses[FIFO] == 1 ? "" : "es",
               misses[LRU], misses[OPT]);
        table_of_misses(page, count);

        if (ask_whole("\nTry other pages? 1 for yes (Enter means no): ", 0, 1, 0) != 1) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
