/* Day 12: a small grep, to find lines with a word in text files
 *
 *     ./day12_mini_grep [options] word [file ...]
 *
 * prints every line of the files that has the word in it, like the grep
 * tool on Linux (findstr is a little like it on Windows). With no file
 * names it reads the lines you type (or a file sent in with <).
 *
 * Options, which can be joined (-in is the same as -i -n):
 *     -i   ignore capitals: "Main" finds main, MAIN and Main
 *     -n   put the line number in front of each line
 *     -c   only count the lines that match, for each file
 *     -v   the opposite: the lines that do NOT have the word
 *     -w   whole words only: "int" finds "int x" but not "print"
 *     -m   mark each place found with [ and ]
 *     --   the end of the options, so the word can start with -
 *
 * With more than one file, each line starts with its file name. The
 * program ends with 0 if some line matched, 1 if none did, and 2 if
 * something went wrong (a file that cannot be opened or a bad option),
 * the same as grep, so a script can test the result.
 *
 * A line can be any length: it is read with fgets in pieces into a
 * buffer that grows with realloc until the whole line is in.
 *
 * Shows: argc and argv, options as bit flags, reading lines of any
 *        length with realloc, searching with and without capitals,
 *        stderr for errors, and the value returned by main.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, realloc, free */
#include <string.h>   /* strlen, strchr, strcmp */
#include <ctype.h>    /* tolower, isalnum */

enum {
    IGNORE_CASE = 1 << 0,
    NUMBERS     = 1 << 1,
    COUNT_ONLY  = 1 << 2,
    INVERT      = 1 << 3,
    WHOLE_WORD  = 1 << 4,
    MARK        = 1 << 5
};

void usage(const char *program)
{
    fprintf(stderr,
            "Use: %s [-i] [-n] [-c] [-v] [-w] [-m] word [file ...]\n"
            "  -i ignore capitals   -n line numbers   -c count the lines\n"
            "  -v lines without it  -w whole words    -m mark it with [ ]\n"
            "With no file names, the lines are read from the keyboard.\n"
            "Example: %s -n -w int day12_mini_grep.c\n", program, program);
}

/* Read a whole line, however long, into *buffer (which grows as needed).
 * The line end is removed. Returns 0 at the end of the file, -1 if
 * there is no memory, and 1 otherwise. */
int read_any_line(FILE *in, char **buffer, size_t *size)
{
    size_t length = 0;
    if (*buffer == NULL) {
        *size = 128;
        *buffer = malloc(*size);
        if (*buffer == NULL) {
            return -1;
        }
    }
    while (fgets(*buffer + length, (int)(*size - length), in) != NULL) {
        length += strlen(*buffer + length);
        if (length > 0 && (*buffer)[length - 1] == '\n') {
            (*buffer)[--length] = '\0';
            if (length > 0 && (*buffer)[length - 1] == '\r') {
                (*buffer)[--length] = '\0';   /* a Windows line end */
            }
            return 1;
        }
        if (length + 1 < *size) {
            return 1;                         /* the last line had no line end */
        }
        char *bigger = realloc(*buffer, *size * 2);   /* the line goes on */
        if (bigger == NULL) {
            return -1;
        }
        *buffer = bigger;
        *size *= 2;
    }
    return length > 0 ? 1 : 0;
}

int is_word_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Where does word start in line at or after from? Returns -1 if it is
 * not there. */
long find_at(const char *line, long from, const char *word, size_t word_length, int flags)
{
    long length = (long)strlen(line);
    for (long i = from; i + (long)word_length <= length; i++) {
        size_t k = 0;
        while (k < word_length) {
            char a = line[i + (long)k], b = word[k];
            if (flags & IGNORE_CASE) {
                a = (char)tolower((unsigned char)a);
                b = (char)tolower((unsigned char)b);
            }
            if (a != b) {
                break;
            }
            k++;
        }
        if (k < word_length) {
            continue;
        }
        if (flags & WHOLE_WORD) {
            int before_ok = i == 0 || !is_word_char(line[i - 1]);
            int after_ok = !is_word_char(line[i + (long)word_length]);
            if (!before_ok || !after_ok) {
                continue;
            }
        }
        return i;
    }
    return -1;
}

/* Print the line with [ ] round every place the word is found. */
void print_marked(const char *line, const char *word, size_t word_length, int flags)
{
    long at = 0, found;
    while ((found = find_at(line, at, word, word_length, flags)) >= 0) {
        printf("%.*s[%.*s]", (int)(found - at), line + at, (int)word_length, line + found);
        at = found + (long)word_length;
    }
    printf("%s\n", line + at);
}

/* Search one open file. Returns how many lines matched, or -1 if there
 * was no memory. */
long search(FILE *in, const char *file_name, const char *word, int flags)
{
    char *line = NULL;
    size_t size = 0;
    long number = 0, matched = 0;
    size_t word_length = strlen(word);
    int result;

    while ((result = read_any_line(in, &line, &size)) == 1) {
        number++;
        int has = find_at(line, 0, word, word_length, flags) >= 0;
        if (has == !(flags & INVERT)) {
            matched++;
            if (flags & COUNT_ONLY) {
                continue;
            }
            if (file_name != NULL) {
                printf("%s:", file_name);
            }
            if (flags & NUMBERS) {
                printf("%ld:", number);
            }
            if ((flags & MARK) && !(flags & INVERT)) {
                print_marked(line, word, word_length, flags);
            } else {
                printf("%s\n", line);
            }
        }
    }
    free(line);
    if (result < 0) {
        fprintf(stderr, "Not enough memory for a line.\n");
        return -1;
    }
    if (flags & COUNT_ONLY) {
        if (file_name != NULL) {
            printf("%s:", file_name);
        }
        printf("%ld\n", matched);
    }
    return matched;
}

int main(int argc, char *argv[])
{
    int flags = 0;
    int i = 1;

    /* The options come first, each starting with -. */
    for (; i < argc && argv[i][0] == '-' && argv[i][1] != '\0'; i++) {
        if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        }
        for (const char *p = argv[i] + 1; *p != '\0'; p++) {
            switch (*p) {
            case 'i': flags |= IGNORE_CASE; break;
            case 'n': flags |= NUMBERS; break;
            case 'c': flags |= COUNT_ONLY; break;
            case 'v': flags |= INVERT; break;
            case 'w': flags |= WHOLE_WORD; break;
            case 'm': flags |= MARK; break;
            case 'h':
                usage(argv[0]);
                return 0;
            default:
                fprintf(stderr, "Unknown option -%c.\n", *p);
                usage(argv[0]);
                return 2;
            }
        }
    }

    if (i >= argc) {
        fprintf(stderr, "Give the word to look for.\n");
        usage(argv[0]);
        return 2;
    }
    const char *word = argv[i++];
    if (word[0] == '\0') {
        fprintf(stderr, "The word to look for cannot be empty.\n");
        return 2;
    }

    long total = 0;
    int trouble = 0;
    int files = argc - i;

    if (files == 0) {
        fprintf(stderr, "Type lines to search (Ctrl+D on Linux, Ctrl+Z then Enter on Windows ends):\n");
        long m = search(stdin, NULL, word, flags);
        if (m < 0) {
            return 2;
        }
        total += m;
    }
    for (; i < argc; i++) {
        FILE *in = fopen(argv[i], "r");
        if (in == NULL) {
            fprintf(stderr, "Cannot open %s.\n", argv[i]);
            trouble = 1;
            continue;
        }
        long m = search(in, files > 1 ? argv[i] : NULL, word, flags);
        fclose(in);
        if (m < 0) {
            return 2;
        }
        total += m;
    }

    if (trouble) {
        return 2;
    }
    return total > 0 ? 0 : 1;
}
