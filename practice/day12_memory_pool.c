/* Day 12: my own malloc and free on an array of 1024 bytes
 *
 * malloc hands out pieces of a big area of memory, and free takes them
 * back. This program does the same on a plain array, so the pieces and
 * the gaps between them can be drawn.
 *
 * The array is split into BLOCKS, one after another. Every block starts
 * with a small header (a struct) that says how many bytes follow it and
 * whether they are in use:
 *
 *     | header | data ...... | header | data .. | header | data ..... |
 *
 * so the next block always starts at
 *     this block + sizeof(Header) + its size.
 *
 * - my_malloc(n) rounds n up to a multiple of 8 (so every block stays
 *   lined up for any type), walks the blocks from the start and takes
 *   the FIRST free block that is big enough ("first fit"). If that block
 *   is much bigger, it is SPLIT in two and the rest stays free. It
 *   returns the address just after the header.
 * - my_free(p) steps back from p to the header and marks the block free.
 *   Then it MERGES the block with a free neighbour on either side, so two
 *   small gaps become one big one.
 *
 * Real free() trusts you completely: freeing the same block twice, or an
 * address in the middle of a block, breaks memory in ways that are hard
 * to find. my_free() walks the blocks to check that p is the start of a
 * block in use, and says so when it is not.
 *
 * After many blocks are taken and given back in a mixed order, the free
 * bytes can be split into many small gaps, so a big request fails even
 * though enough bytes are free in total. That is FRAGMENTATION, and the
 * program shows it.
 *
 * Shows: a struct header inside an array of bytes, pointer arithmetic,
 *        a union to line the array up (max_align_t), size_t, memset,
 *        and walking a list of blocks that is stored in the memory itself.
 */

#include <stdio.h>
#include <stdlib.h>   /* strtol */
#include <string.h>   /* memset, strchr, strcspn */
#include <stddef.h>   /* size_t, max_align_t */
#include <ctype.h>    /* toupper, isalpha */

#define POOL_SIZE 1024
#define ALIGN 8               /* every block size is a multiple of this */
#define UNIT 8                /* bytes shown by one character of the map */
#define HANDLES 26            /* blocks are named A to Z */

typedef struct {
    unsigned int size;        /* bytes of data after the header */
    unsigned int used;        /* 1 if handed out, 0 if free */
} Header;

/* The union makes the array start at an address that suits any type. */
static union {
    unsigned char bytes[POOL_SIZE];
    max_align_t align;
} pool;

#define HEADER_SIZE sizeof(Header)

Header *header_at(size_t offset)
{
    return (Header *)(pool.bytes + offset);
}

size_t next_offset(size_t offset)
{
    return offset + HEADER_SIZE + header_at(offset)->size;
}

void pool_start(void)
{
    Header *h = header_at(0);
    h->size = (unsigned int)(POOL_SIZE - HEADER_SIZE);   /* one big free block */
    h->used = 0;
}

size_t round_up(size_t n)
{
    return (n + ALIGN - 1) / ALIGN * ALIGN;
}

void *my_malloc(size_t n)
{
    if (n == 0 || n > POOL_SIZE) {
        return NULL;
    }
    n = round_up(n);
    for (size_t off = 0; off < POOL_SIZE; off = next_offset(off)) {
        Header *h = header_at(off);
        if (h->used || h->size < n) {
            continue;
        }
        /* Split if the rest can hold a header and at least ALIGN bytes. */
        if (h->size >= n + HEADER_SIZE + ALIGN) {
            Header *rest = header_at(off + HEADER_SIZE + n);
            rest->size = (unsigned int)(h->size - n - HEADER_SIZE);
            rest->used = 0;
            h->size = (unsigned int)n;
        }
        h->used = 1;
        return pool.bytes + off + HEADER_SIZE;
    }
    return NULL;   /* no free block is big enough */
}

/* Returns 1 if p was given back, or 0 with a message if p is wrong. */
int my_free(void *p)
{
    unsigned char *bp = p;
    if (bp < pool.bytes + HEADER_SIZE || bp >= pool.bytes + POOL_SIZE) {
        printf("  my_free: that address is not in the pool.\n");
        return 0;
    }
    size_t target = (size_t)(bp - pool.bytes) - HEADER_SIZE;
    size_t before = POOL_SIZE;   /* the block in front, if any */
    size_t off;
    for (off = 0; off < POOL_SIZE && off < target; off = next_offset(off)) {
        before = off;
    }
    if (off != target) {
        printf("  my_free: that address is in the middle of a block, not at its start.\n");
        return 0;
    }
    Header *h = header_at(off);
    if (!h->used) {
        printf("  my_free: that block is already free (a double free).\n");
        return 0;
    }
    h->used = 0;

    /* Merge with the next block if it is free. */
    size_t next = next_offset(off);
    if (next < POOL_SIZE && !header_at(next)->used) {
        h->size += (unsigned int)(HEADER_SIZE + header_at(next)->size);
    }
    /* Merge with the block in front if it is free. */
    if (before < POOL_SIZE && !header_at(before)->used) {
        header_at(before)->size += (unsigned int)(HEADER_SIZE + h->size);
    }
    return 1;
}

/* ---------- looking at the pool ---------- */

void *handle[HANDLES];   /* handle[0] is block A, and so on */
size_t asked[HANDLES];   /* bytes asked for, before rounding */

/* Which handle points at the data of the block at this offset? */
int handle_of(size_t offset)
{
    for (int i = 0; i < HANDLES; i++) {
        if (handle[i] == pool.bytes + offset + HEADER_SIZE) {
            return i;
        }
    }
    return -1;
}

/* One character for every UNIT bytes: | for a header, the block's
 * letter for data in use, and . for free bytes. */
void draw(void)
{
    char map[POOL_SIZE / UNIT + 1];
    int at = 0;
    size_t free_bytes = 0, biggest = 0;
    int blocks = 0, gaps = 0;

    for (size_t off = 0; off < POOL_SIZE; off = next_offset(off)) {
        Header *h = header_at(off);
        int who = handle_of(off);
        map[at++] = '|';
        for (unsigned int k = 0; k < h->size / UNIT; k++) {
            map[at++] = h->used ? (char)(who >= 0 ? 'A' + who : '?') : '.';
        }
        blocks++;
        if (!h->used) {
            gaps++;
            free_bytes += h->size;
            if (h->size > biggest) {
                biggest = h->size;
            }
        }
    }
    map[at] = '\0';
    printf("\n  Memory (one character is %d bytes, | is a header of %zu bytes):\n", UNIT,
           HEADER_SIZE);
    for (int i = 0; i < at; i += 64) {
        printf("  %4d  %.64s\n", i * UNIT, map + i);
    }
    printf("  %d block%s. %zu bytes free in %d gap%s, the biggest gap is %zu bytes.\n",
           blocks, blocks == 1 ? "" : "s", free_bytes, gaps, gaps == 1 ? "" : "s", biggest);
}

/* Every block in use still holds its own letter, so no two blocks share
 * a byte, and the sizes add up to the whole pool. */
int check_pool(void)
{
    size_t total = 0;
    for (size_t off = 0; off < POOL_SIZE; off = next_offset(off)) {
        Header *h = header_at(off);
        total += HEADER_SIZE + h->size;
        int who = handle_of(off);
        if (h->used && who >= 0) {
            unsigned char *data = pool.bytes + off + HEADER_SIZE;
            for (size_t k = 0; k < asked[who]; k++) {
                if (data[k] != 'A' + who) {
                    return 0;
                }
            }
        }
    }
    return total == POOL_SIZE;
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

/* Take memory for the first free letter. Returns the letter's number or
 * -1 (with a message). */
int take(size_t n, int quiet)
{
    int who = -1;
    for (int i = 0; i < HANDLES; i++) {
        if (handle[i] == NULL) {
            who = i;
            break;
        }
    }
    if (who < 0) {
        printf("  All 26 letters are in use. Give a block back first.\n");
        return -1;
    }
    void *p = my_malloc(n);
    if (p == NULL) {
        printf("  my_malloc(%zu) gives NULL: no free block has %zu bytes.\n", n, round_up(n));
        return -1;
    }
    handle[who] = p;
    asked[who] = n;
    memset(p, 'A' + who, n);   /* fill it, to check later that nothing overlaps */
    if (!quiet) {
        printf("  Block %c: %zu byte%s asked, %zu given, at byte %td of the pool.\n",
               'A' + who, n, n == 1 ? "" : "s", round_up(n), (unsigned char *)p - pool.bytes);
    }
    return who;
}

void give_back(int who, int quiet)
{
    if (handle[who] == NULL) {
        printf("  There is no block %c.\n", 'A' + who);
        return;
    }
    if (my_free(handle[who])) {
        handle[who] = NULL;
        if (!quiet) {
            printf("  Block %c is free again.\n", 'A' + who);
        }
    }
}

void reset(void)
{
    for (int i = 0; i < HANDLES; i++) {
        handle[i] = NULL;
    }
    pool_start();
}

void fragmentation_demo(void)
{
    reset();
    printf("\nTake 14 blocks of 56 bytes, then give back every second one:\n");
    for (int i = 0; i < 14; i++) {
        take(56, 1);
    }
    for (int i = 0; i < 14; i += 2) {
        give_back(i, 1);
    }
    draw();
    printf("\n  Now ask for 200 bytes:\n");
    take(200, 0);
    printf("  More than 200 bytes are free, but no single gap is big enough.\n");

    printf("\nGive back B, D and F. Each one merges with the free gaps on both sides:\n");
    give_back(1, 1);
    give_back(3, 1);
    give_back(5, 1);
    draw();
    printf("\n  Ask for 200 bytes again:\n");
    take(200, 0);
    draw();

    printf("\nWrong frees that real free() would not notice, on a new pool with\n"
           "blocks A, B and C of 40 bytes:\n");
    reset();
    take(40, 1);
    take(40, 1);
    take(40, 1);
    void *b = handle[1];
    give_back(1, 1);
    printf("  Giving back block B a second time:\n");
    my_free(b);
    printf("  Giving back the address 16 bytes into block A:\n");
    my_free((unsigned char *)handle[0] + 16);
    draw();
    printf("  If B's neighbours had been free, B would have been merged with them,\n"
           "  and its header would be gone, so a second free would point into the\n"
           "  middle of a bigger free block.\n");
    printf("  Pool still in order? %s\n", check_pool() ? "yes" : "NO");
    reset();
    printf("\n  (The pool is empty again.)\n");
}

int main(void)
{
    char line[100];
    reset();
    printf("My own malloc and free on an array of %d bytes.\n", POOL_SIZE);
    draw();

    while (1) {
        printf("\n1 Ask for memory\n2 Give a block back\n3 Draw the memory\n"
               "4 Fragmentation and wrong frees\n5 Start again\n0 Quit\n");
        if (!read_line("Choice (Enter for 3): ", line, sizeof line)) {
            break;
        }
        if (line[0] == '\0') {
            strcpy(line, "3");
        }
        if (strcmp(line, "0") == 0) {
            break;
        } else if (strcmp(line, "1") == 0) {
            if (!read_line("How many bytes (1 to 1000, Enter for 100)? ", line, sizeof line)) {
                break;
            }
            long n = 100;
            if (line[0] != '\0') {
                char *end;
                n = strtol(line, &end, 10);
                if (end == line || *end != '\0' || n < 1 || n > 1000) {
                    printf("  Please type a whole number from 1 to 1000.\n");
                    continue;
                }
            }
            take((size_t)n, 0);
        } else if (strcmp(line, "2") == 0) {
            if (!read_line("Which block (a letter)? ", line, sizeof line)) {
                break;
            }
            if (strlen(line) != 1 || !isalpha((unsigned char)line[0])) {
                printf("  Please type one letter, such as A.\n");
                continue;
            }
            give_back(toupper((unsigned char)line[0]) - 'A', 0);
        } else if (strcmp(line, "3") == 0) {
            draw();
        } else if (strcmp(line, "4") == 0) {
            fragmentation_demo();
            continue;
        } else if (strcmp(line, "5") == 0) {
            reset();
            printf("  The pool is one free block again.\n");
        } else {
            printf("  Please type a number from 0 to 5.\n");
            continue;
        }
        if (!check_pool()) {
            printf("  The pool is BROKEN: blocks overlap or the sizes do not add up.\n");
        }
    }
    printf("Bye!\n");
    return 0;
}
