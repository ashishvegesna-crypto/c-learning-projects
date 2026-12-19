/* Day 8: a music playlist with a doubly linked list
 *
 * In day06_linked_list.c each node only knew the next one, so you could
 * walk forwards but never back. Here each song also points to the one
 * before it ("prev"), so "previous song" is one step, the list can be
 * printed backwards from the last song, and removing a song does not
 * need a walk from the start to find the one before it.
 *
 * The price: every change has to fix two pointers in each neighbour, and
 * the first and last songs (whose prev or next is NULL) need care.
 *
 * Shows: a struct with two pointers to its own type, a struct that keeps
 *        the head, tail and current song, malloc and free for each node,
 *        and reading a time like 3:45 with sscanf.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn, strlen */

#define TITLE_SIZE 41  /* up to 40 characters */

typedef struct Song {
    char title[TITLE_SIZE];
    int seconds;
    struct Song *prev;     /* NULL for the first song */
    struct Song *next;     /* NULL for the last song */
} Song;

typedef struct {
    Song *head;            /* first song */
    Song *tail;            /* last song */
    Song *current;         /* the song that is playing, NULL if the list is empty */
    int count;
} Playlist;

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

/* Ask for a length such as 3:45 (minutes:seconds). Returns seconds. */
int ask_length(void)
{
    char line[100];
    int minutes, seconds;
    char extra;

    while (1) {
        read_line("Length (m:ss, for example 3:45): ", line, sizeof line);
        if (sscanf(line, "%d:%d %c", &minutes, &seconds, &extra) == 2
            && minutes >= 0 && minutes <= 59 && seconds >= 0 && seconds <= 59
            && minutes * 60 + seconds > 0) {
            return minutes * 60 + seconds;
        }
        printf("  Please type minutes (0 to 59), a colon and seconds (00 to 59).\n");
    }
}

void print_time(int seconds)
{
    if (seconds >= 3600) {
        printf("%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    } else {
        printf("%d:%02d", seconds / 60, seconds % 60);
    }
}

void print_song(const Playlist *p, const Song *s, int number)
{
    printf("  %s %2d. %-40s ", s == p->current ? ">" : " ", number, s->title);
    print_time(s->seconds);
    printf("\n");
}

void add_song(Playlist *p)
{
    Song *song = malloc(sizeof *song);
    if (song == NULL) {
        printf("  Not enough memory.\n");
        return;
    }
    do {
        read_line("Title: ", song->title, TITLE_SIZE);
    } while (song->title[0] == '\0');
    song->seconds = ask_length();

    /* Join it after the last song. */
    song->next = NULL;
    song->prev = p->tail;
    if (p->tail == NULL) {
        p->head = song;            /* the list was empty */
        p->current = song;
    } else {
        p->tail->next = song;
    }
    p->tail = song;
    p->count++;
    printf("  Added as song %d.\n", p->count);
}

void show_forwards(const Playlist *p)
{
    int total = 0;
    int number = 1;
    for (Song *s = p->head; s != NULL; s = s->next) {
        print_song(p, s, number++);
        total += s->seconds;
    }
    printf("  %d song%s, ", p->count, p->count == 1 ? "" : "s");
    print_time(total);
    printf(" in all.\n");
}

void show_backwards(const Playlist *p)
{
    int number = p->count;
    for (Song *s = p->tail; s != NULL; s = s->prev) {   /* follow prev from the end */
        print_song(p, s, number--);
    }
}

void remove_current(Playlist *p)
{
    Song *gone = p->current;

    /* Each neighbour must skip over the song that goes. */
    if (gone->prev != NULL) {
        gone->prev->next = gone->next;
    } else {
        p->head = gone->next;      /* it was the first song */
    }
    if (gone->next != NULL) {
        gone->next->prev = gone->prev;
    } else {
        p->tail = gone->prev;      /* it was the last song */
    }

    /* Play the next song, or the one before if it was the last. */
    p->current = gone->next != NULL ? gone->next : gone->prev;
    p->count--;
    printf("  Removed %s.\n", gone->title);
    free(gone);
}

/* Swap the current song with the one before it, so it plays earlier. */
void move_up(Playlist *p)
{
    Song *song = p->current;
    Song *before = song->prev;
    if (before == NULL) {
        printf("  It is already the first song.\n");
        return;
    }
    /* Before:  A <-> before <-> song <-> B
     * After:   A <-> song <-> before <-> B */
    Song *a = before->prev;
    Song *b = song->next;

    if (a != NULL) {
        a->next = song;
    } else {
        p->head = song;
    }
    if (b != NULL) {
        b->prev = before;
    } else {
        p->tail = before;
    }
    song->prev = a;
    song->next = before;
    before->prev = song;
    before->next = b;
    printf("  Moved %s up.\n", song->title);
}

void free_all(Playlist *p)
{
    Song *s = p->head;
    while (s != NULL) {
        Song *next = s->next;      /* remember it before the node is freed */
        free(s);
        s = next;
    }
    p->head = p->tail = p->current = NULL;
    p->count = 0;
}

int main(void)
{
    Playlist p = { NULL, NULL, NULL, 0 };

    while (1) {
        printf("\nNow playing: ");
        if (p.current == NULL) {
            printf("nothing (the playlist is empty)\n");
        } else {
            printf("%s (", p.current->title);
            print_time(p.current->seconds);
            printf(")\n");
        }
        printf("1. Add a song   2. Show   3. Show backwards   4. Next   5. Previous\n"
               "6. Move this song up   7. Remove this song   8. Quit\n");
        int choice = ask_whole("Choose 1 to 8: ", 1, 8);

        if (choice == 1) {
            add_song(&p);
        } else if (choice == 8) {
            break;
        } else if (p.current == NULL) {
            printf("  The playlist is empty. Add a song first.\n");
        } else if (choice == 2) {
            show_forwards(&p);
        } else if (choice == 3) {
            show_backwards(&p);
        } else if (choice == 4) {
            if (p.current->next == NULL) {
                printf("  This is the last song.\n");
            } else {
                p.current = p.current->next;
            }
        } else if (choice == 5) {
            if (p.current->prev == NULL) {
                printf("  This is the first song.\n");
            } else {
                p.current = p.current->prev;
            }
        } else if (choice == 6) {
            move_up(&p);
        } else {
            remove_current(&p);
        }
    }

    free_all(&p);
    printf("Goodbye!\n");
    return 0;
}
