/* Day 8: a phone book in a hash table
 *
 * To find a name in a list, we might have to look at every entry. A hash
 * table is faster: a "hash function" turns the name into a number, and
 * that number (modulo the number of buckets) says which bucket the name
 * lives in. To find it later, we work out the same number and only look
 * in that one bucket.
 *
 * Two names can land in the same bucket (a "collision"). Here each bucket
 * is a small linked list, so the second name is simply added to the list.
 * This is called "chaining". With 13 buckets and a few names, choice 4
 * shows the buckets so you can see the chains.
 *
 * The hash function (it is the well-known "djb2"):
 *   hash = 5381, then for each letter: hash = hash * 33 + letter
 * Capitals are made small first, so "Asha" and "asha" are the same name.
 * The number of buckets matters too: 33 is 3 x 11, so with 11 buckets
 * every letter but the last would be multiplied away, and only the last
 * letter would choose the bucket. 13 has no such problem.
 * The hash is an unsigned int, which is 32 bits on Windows and Linux, so
 * a name lands in the same bucket on both.
 *
 * Shows: an array of pointers (one linked list per bucket), a hash
 *        function with unsigned numbers (they wrap around instead of
 *        overflowing), malloc and free, and tolower.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* tolower, isdigit, isspace */

#define BUCKETS 13            /* a prime number spreads names out better */
#define NAME_SIZE 31
#define PHONE_SIZE 21

typedef struct Entry {
    char name[NAME_SIZE];
    char phone[PHONE_SIZE];
    struct Entry *next;       /* the next entry in the same bucket */
} Entry;

typedef struct {
    Entry *bucket[BUCKETS];   /* each one is the head of a linked list */
    int count;
} Table;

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

/* Remove spaces at the start and the end of text. */
void trim(char *text)
{
    int start = 0;
    while (isspace((unsigned char)text[start])) {
        start++;
    }
    int end = (int)strlen(text);
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }
    memmove(text, text + start, end - start);
    text[end - start] = '\0';
}

unsigned int hash(const char *name)
{
    unsigned int h = 5381;
    for (int i = 0; name[i] != '\0'; i++) {
        h = h * 33 + (unsigned char)tolower((unsigned char)name[i]);
    }
    return h;
}

int bucket_of(const char *name)
{
    return (int)(hash(name) % BUCKETS);
}

int same_name(const char *a, const char *b)
{
    while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

/* Find a name. Also tells how many entries were looked at. */
Entry *find(const Table *t, const char *name, int *looked)
{
    *looked = 0;
    for (Entry *e = t->bucket[bucket_of(name)]; e != NULL; e = e->next) {
        (*looked)++;
        if (same_name(e->name, name)) {
            return e;
        }
    }
    return NULL;
}

/* Add a name, or change the number if the name is already there.
 * Returns 1 if added, 2 if changed. */
int put(Table *t, const char *name, const char *phone)
{
    int looked;
    Entry *e = find(t, name, &looked);
    if (e != NULL) {
        snprintf(e->phone, sizeof e->phone, "%s", phone);
        return 2;
    }
    e = malloc(sizeof *e);
    if (e == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    snprintf(e->name, sizeof e->name, "%s", name);
    snprintf(e->phone, sizeof e->phone, "%s", phone);
    int b = bucket_of(name);
    e->next = t->bucket[b];      /* put it at the front of its bucket's list */
    t->bucket[b] = e;
    t->count++;
    return 1;
}

/* Remove a name. Returns 1 if it was there. */
int remove_name(Table *t, const char *name)
{
    Entry **link = &t->bucket[bucket_of(name)];
    while (*link != NULL) {
        if (same_name((*link)->name, name)) {
            Entry *gone = *link;
            *link = gone->next;          /* the list skips over it */
            free(gone);
            t->count--;
            return 1;
        }
        link = &(*link)->next;
    }
    return 0;
}

void show_buckets(const Table *t)
{
    int used = 0, longest = 0;
    printf("\n");
    for (int b = 0; b < BUCKETS; b++) {
        int length = 0;
        printf("  bucket %2d:", b);
        for (Entry *e = t->bucket[b]; e != NULL; e = e->next) {
            printf(" %s ->", e->name);
            length++;
        }
        printf(" NULL\n");
        if (length > 0) {
            used++;
        }
        if (length > longest) {
            longest = length;
        }
    }
    printf("  %d name%s in %d of %d buckets. The longest chain has %d.\n",
           t->count, t->count == 1 ? "" : "s", used, BUCKETS, longest);
    if (t->count > 1) {
        printf("  So finding a name looks at %d entr%s at most, not all %d.\n",
               longest, longest == 1 ? "y" : "ies", t->count);
    }
}

void free_table(Table *t)
{
    for (int b = 0; b < BUCKETS; b++) {
        Entry *e = t->bucket[b];
        while (e != NULL) {
            Entry *next = e->next;
            free(e);
            e = next;
        }
        t->bucket[b] = NULL;
    }
    t->count = 0;
}

/* Ask for a name that is not empty. A long name is cut to fit. */
void ask_name(char *name)
{
    while (1) {
        read_line("Name: ", name, NAME_SIZE);
        trim(name);
        if (name[0] != '\0') {
            return;
        }
        printf("  Please type a name.\n");
    }
}

/* A phone number: 3 to 20 characters, digits with an optional + at the
 * start, and spaces or - between them (they are kept as typed). */
int good_phone(const char *phone)
{
    if (strlen(phone) >= PHONE_SIZE) {
        return 0;
    }
    int digits = 0;
    for (int i = 0; phone[i] != '\0'; i++) {
        if (isdigit((unsigned char)phone[i])) {
            digits++;
        } else if (!(phone[i] == '+' && i == 0) && phone[i] != ' ' && phone[i] != '-') {
            return 0;
        }
    }
    return digits >= 3;
}

int main(void)
{
    Table t = {0};                       /* every bucket starts as NULL */
    char name[NAME_SIZE];
    char phone[100];                     /* longer than allowed, so we can say it is too long */
    char line[20];

    /* A few names to start with, so the buckets are not empty. */
    put(&t, "Asha", "98480 12345");
    put(&t, "Ravi", "99887 66554");
    put(&t, "Meena", "91234 56789");
    put(&t, "John", "+44 20 7946 0000");
    put(&t, "Priya", "90000 11111");
    put(&t, "Kiran", "93939 39393");

    printf("Phone book in a hash table of %d buckets (%d names to start).\n", BUCKETS, t.count);

    while (1) {
        printf("\n1. Add or change a number\n2. Find a name\n3. Remove a name\n"
               "4. Show the buckets\n5. Quit\n");
        read_line("Choose 1 to 5: ", line, sizeof line);
        trim(line);

        if (strcmp(line, "1") == 0) {
            ask_name(name);
            while (1) {
                read_line("Phone number: ", phone, sizeof phone);
                trim(phone);
                if (good_phone(phone)) {
                    break;
                }
                printf("  Use 3 to %d characters: digits, spaces, - and a + at the start.\n", PHONE_SIZE - 1);
            }
            int result = put(&t, name, phone);
            printf("  %s %s in bucket %d (hash %u %% %d = %d).\n", name,
                   result == 1 ? "added" : "now has the new number", bucket_of(name),
                   hash(name), BUCKETS, bucket_of(name));
        } else if (strcmp(line, "2") == 0) {
            ask_name(name);
            int looked;
            Entry *e = find(&t, name, &looked);
            if (e != NULL) {
                printf("  %s: %s (bucket %d, found after looking at %d entr%s)\n", e->name,
                       e->phone, bucket_of(name), looked, looked == 1 ? "y" : "ies");
            } else {
                printf("  %s is not in the phone book (bucket %d had %d entr%s to check).\n",
                       name, bucket_of(name), looked, looked == 1 ? "y" : "ies");
            }
        } else if (strcmp(line, "3") == 0) {
            ask_name(name);
            if (remove_name(&t, name)) {
                printf("  Removed %s.\n", name);
            } else {
                printf("  %s is not in the phone book.\n", name);
            }
        } else if (strcmp(line, "4") == 0) {
            show_buckets(&t);
        } else if (strcmp(line, "5") == 0) {
            break;
        } else {
            printf("  Please type a number from 1 to 5.\n");
        }
    }
    free_table(&t);
    printf("Bye!\n");
    return 0;
}
