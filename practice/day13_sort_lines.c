/* Day 13: a small sort, to put the lines of text files in order
 *
 *     ./day13_sort_lines [options] [file ...]
 *
 * reads every line of the files (or the lines you type, or a file sent
 * in with <, when no file is named) and prints them in order, like the
 * sort tool on Linux and Windows.
 *
 * Options, which can be joined (-rn is the same as -r -n):
 *     -r     reverse: biggest first
 *     -n     numbers: compare the number at the start of the line, so
 *            9 comes before 10 (as text "10" comes first, because "1"
 *            is smaller than "9")
 *     -f     fold capitals: "apple" and "Apple" count as the same
 *     -u     unique: print lines that compare the same only once
 *     -k N   sort by the N-th word of each line instead of the start
 *            (words are split by spaces or tabs, the first word is 1)
 *     -c     only check: say whether the input is already in order
 *
 * The lines are kept in an array of structs that grows with realloc
 * (doubling its size when it is full), and each line is read one
 * character at a time into its own buffer that also doubles, so a line
 * and a file can be any length. Then qsort sorts the array, with one
 * compare function that looks at the options.
 *
 * qsort does not promise to keep equal lines in their first order, so
 * every line remembers its place in the input and that place decides
 * between lines that compare the same. Then the output is the same on
 * every computer.
 *
 * The program ends with 0 when all is well, 1 when -c finds lines out
 * of order and 2 when something went wrong, like the real sort.
 *
 * Shows: argc and argv, options as bit flags, an array of structs and
 *        strings that grow with realloc, qsort with a compare function
 *        that uses the options, strtod, and freeing every line.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, realloc, free, qsort, strtod, strtol */
#include <string.h>   /* strcmp, strlen */
#include <ctype.h>    /* tolower, isspace */

enum {
    REVERSE = 1 << 0,
    NUMERIC = 1 << 1,
    FOLD    = 1 << 2,
    UNIQUE  = 1 << 3,
    CHECK   = 1 << 4
};

typedef struct {
    char *text;
    long place;      /* its place in the input, from 0 */
} Line;

static int options = 0;
static int key_word = 0;    /* 0 means the whole line */

/* ---------- reading ---------- */

/* Reads one line of any length without the end of line. Returns NULL
 * at the end of the input (or if memory runs out, with *failed set). */
char *read_any_line(FILE *in, int *failed)
{
    size_t size = 16, len = 0;
    char *buf = malloc(size);
    if (buf == NULL) {
        *failed = 1;
        return NULL;
    }
    int ch;
    while ((ch = getc(in)) != EOF && ch != '\n') {
        if (len + 1 == size) {
            char *bigger = realloc(buf, size * 2);
            if (bigger == NULL) {
                free(buf);
                *failed = 1;
                return NULL;
            }
            buf = bigger;
            size *= 2;
        }
        buf[len++] = (char)ch;
    }
    if (ch == EOF && len == 0) {
        free(buf);
        return NULL;
    }
    if (len > 0 && buf[len - 1] == '\r') {     /* a file from Windows */
        len--;
    }
    buf[len] = '\0';
    return buf;
}

/* Adds every line of in to the array. Returns 0 if memory ran out. */
int read_lines(FILE *in, Line **lines, long *count, long *capacity)
{
    int failed = 0;
    char *text;
    while ((text = read_any_line(in, &failed)) != NULL) {
        if (*count == *capacity) {
            long bigger_size = *capacity == 0 ? 64 : *capacity * 2;
            Line *bigger = realloc(*lines, sizeof(Line) * (size_t)bigger_size);
            if (bigger == NULL) {
                free(text);
                return 0;
            }
            *lines = bigger;
            *capacity = bigger_size;
        }
        (*lines)[*count].text = text;
        (*lines)[*count].place = *count;
        (*count)++;
    }
    return !failed;
}

/* ---------- comparing ---------- */

/* Where the n-th word starts (n from 1), or the end of the line if
 * there are fewer words. */
const char *start_of_word(const char *s, int n)
{
    while (isspace((unsigned char)*s)) {
        s++;
    }
    for (int w = 1; w < n && *s != '\0'; w++) {
        while (*s != '\0' && !isspace((unsigned char)*s)) {
            s++;
        }
        while (isspace((unsigned char)*s)) {
            s++;
        }
    }
    return s;
}

/* Compare only up to the end of the word when -k is used. */
int compare_text(const char *a, const char *b)
{
    while (1) {
        int end_a = *a == '\0' || (key_word > 0 && isspace((unsigned char)*a));
        int end_b = *b == '\0' || (key_word > 0 && isspace((unsigned char)*b));
        if (end_a || end_b) {
            return end_b - end_a;     /* the shorter one comes first */
        }
        int ca = (unsigned char)*a;
        int cb = (unsigned char)*b;
        if (options & FOLD) {
            ca = tolower(ca);
            cb = tolower(cb);
        }
        if (ca != cb) {
            return ca < cb ? -1 : 1;
        }
        a++;
        b++;
    }
}

/* A line with no number at its start counts as 0, as in sort -n. */
double leading_number(const char *s)
{
    char *end;
    double value = strtod(s, &end);
    return end == s ? 0.0 : value;
}

/* The order of two lines, ignoring -r and their places. */
int compare_keys(const Line *x, const Line *y)
{
    const char *a = key_word > 0 ? start_of_word(x->text, key_word) : x->text;
    const char *b = key_word > 0 ? start_of_word(y->text, key_word) : y->text;
    if (options & NUMERIC) {
        double na = leading_number(a);
        double nb = leading_number(b);
        if (na != nb) {
            return na < nb ? -1 : 1;
        }
        return 0;
    }
    return compare_text(a, b);
}

int compare_lines(const void *p, const void *q)
{
    const Line *x = p;
    const Line *y = q;
    int order = compare_keys(x, y);
    if (options & REVERSE) {
        order = -order;
    }
    if (order != 0) {
        return order;
    }
    return x->place < y->place ? -1 : (x->place > y->place);   /* keep the first order */
}

/* ---------- main ---------- */

void usage(const char *program)
{
    fprintf(stderr, "Usage: %s [-r] [-n] [-f] [-u] [-c] [-k N] [file ...]\n", program);
    fprintf(stderr, "  -r reverse   -n by number   -f ignore capitals   -u no repeats\n");
    fprintf(stderr, "  -k N by the N-th word   -c only check the order\n");
}

/* Reads a whole number from 1 to 100 for -k. Returns 0 if it is not one. */
int read_key(const char *s)
{
    char *end;
    long n = strtol(s, &end, 10);
    if (end == s || *end != '\0' || n < 1 || n > 100) {
        return 0;
    }
    return (int)n;
}

int main(int argc, char *argv[])
{
    int i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1] != '\0'; i++) {
        if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        }
        int took_number = 0;
        for (const char *p = argv[i] + 1; *p != '\0' && !took_number; p++) {
            switch (*p) {
            case 'r': options |= REVERSE; break;
            case 'n': options |= NUMERIC; break;
            case 'f': options |= FOLD;    break;
            case 'u': options |= UNIQUE;  break;
            case 'c': options |= CHECK;   break;
            case 'k':
                /* the number is the rest of this word (-k2) or the next one */
                if (p[1] != '\0') {
                    key_word = read_key(p + 1);
                } else if (i + 1 < argc) {
                    key_word = read_key(argv[++i]);
                } else {
                    key_word = 0;
                }
                if (key_word == 0) {
                    fprintf(stderr, "-k needs a word number from 1 to 100, such as -k 2.\n");
                    usage(argv[0]);
                    return 2;
                }
                took_number = 1;   /* the rest of this word was the number */
                break;
            default:
                fprintf(stderr, "Unknown option -%c.\n", *p);
                usage(argv[0]);
                return 2;
            }
        }
    }

    Line *lines = NULL;
    long count = 0, capacity = 0;
    int status = 0;

    if (i == argc) {
        if (!read_lines(stdin, &lines, &count, &capacity)) {
            fprintf(stderr, "Out of memory.\n");
            status = 2;
        }
    }
    for (; i < argc && status == 0; i++) {
        FILE *in = fopen(argv[i], "r");
        if (in == NULL) {
            fprintf(stderr, "Cannot open %s.\n", argv[i]);
            status = 2;
            break;
        }
        if (!read_lines(in, &lines, &count, &capacity)) {
            fprintf(stderr, "Out of memory.\n");
            status = 2;
        }
        fclose(in);
    }

    if (status == 0 && (options & CHECK)) {
        for (long k = 1; k < count; k++) {
            int order = compare_keys(&lines[k - 1], &lines[k]);
            if (options & REVERSE) {
                order = -order;
            }
            if (order > 0 || ((options & UNIQUE) && order == 0)) {
                printf("Not in order: line %ld \"%s\" comes after \"%s\".\n",
                       k + 1, lines[k].text, lines[k - 1].text);
                status = 1;
                break;
            }
        }
        if (status == 0) {
            printf("In order (%ld line%s).\n", count, count == 1 ? "" : "s");
        }
    } else if (status == 0) {
        qsort(lines, (size_t)count, sizeof(Line), compare_lines);
        for (long k = 0; k < count; k++) {
            /* with -u, skip a line that compares the same as the one before */
            if ((options & UNIQUE) && k > 0 && compare_keys(&lines[k - 1], &lines[k]) == 0) {
                continue;
            }
            printf("%s\n", lines[k].text);
        }
    }

    for (long k = 0; k < count; k++) {
        free(lines[k].text);
    }
    free(lines);
    return status;
}
