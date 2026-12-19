/* Day 8: look at the bytes inside any file (a small "hex dump")
 *
 * Every file is only a row of bytes, numbers from 0 to 255. A text file
 * holds the codes of its letters, and a program or picture holds bytes
 * that are not letters at all. This program opens a file in binary mode
 * ("rb") and shows 16 bytes on each line:
 *
 *   00000000  48 65 6C 6C 6F 0A                                 |Hello.|
 *   ^ offset  ^ each byte in hexadecimal                         ^ as text
 *
 * The offset is the position of the first byte on the line (also in hex,
 * so 00000010 is byte 16). On the right, a byte that is a printable
 * character is shown as itself and any other byte as a dot.
 *
 * Try it on a text file saved on Windows and on Linux: a Windows line ends
 * with the two bytes 0D 0A (\r\n), a Linux line with just 0A (\n).
 *
 * Run it as   ./day08_hex_dump file.txt        (the whole file)
 *        or   ./day08_hex_dump file.txt 64     (only the first 64 bytes)
 * With no file name it asks for one.
 *
 * Shows: fopen with "rb", fread into a buffer of unsigned char, %02X and
 *        %08lX in printf, isprint, argc / argv, and strtol to check a number.
 */

#include <stdio.h>
#include <stdlib.h>   /* strtol, exit */
#include <string.h>   /* strchr, strcspn */
#include <ctype.h>    /* isprint */
#include <errno.h>    /* errno, ERANGE */

#define PER_LINE 16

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

/* Turn text into a byte limit of 1 or more. Returns 0 if it is not one. */
long parse_limit(const char *text)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value < 1) {
        return 0;
    }
    return value;
}

/* Print one line of the dump: offset, up to 16 bytes in hex, then as text. */
void print_line(unsigned long offset, const unsigned char bytes[], int count)
{
    printf("%08lX  ", offset);
    for (int i = 0; i < PER_LINE; i++) {
        if (i < count) {
            printf("%02X ", bytes[i]);
        } else {
            printf("   ");                 /* keep the text column in line */
        }
        if (i == 7) {
            printf(" ");                   /* a gap after 8 bytes is easier to read */
        }
    }
    printf(" |");
    for (int i = 0; i < count; i++) {
        printf("%c", isprint(bytes[i]) ? bytes[i] : '.');
    }
    printf("|\n");
}

int main(int argc, char *argv[])
{
    char name[260];
    long limit = 0;                        /* 0 means the whole file */

    if (argc > 3) {
        printf("Usage: %s [file] [how many bytes]\n", argv[0]);
        return 1;
    }
    if (argc >= 2) {
        snprintf(name, sizeof name, "%s", argv[1]);
    } else {
        read_line("File to look at (Enter for day08_hex_dump.c): ", name, sizeof name);
        if (name[0] == '\0') {
            snprintf(name, sizeof name, "day08_hex_dump.c");
        }
    }
    if (argc == 3) {
        limit = parse_limit(argv[2]);
        if (limit == 0) {
            printf("\"%s\" is not a number of bytes. Use a whole number from 1 up.\n", argv[2]);
            return 1;
        }
    }

    FILE *file = fopen(name, "rb");        /* "b": take the bytes exactly as they are */
    if (file == NULL) {
        printf("Could not open \"%s\". Check the name and the folder.\n", name);
        return 1;
    }

    unsigned char bytes[PER_LINE];
    unsigned long offset = 0;
    unsigned long printable = 0, line_feeds = 0, returns = 0, zeros = 0;
    unsigned long high = 0, others = 0;
    size_t got;

    while (limit == 0 || (long)offset < limit) {
        size_t want = PER_LINE;
        if (limit != 0 && limit - (long)offset < PER_LINE) {
            want = (size_t)(limit - (long)offset);
        }
        got = fread(bytes, 1, want, file);  /* how many bytes really came back */
        if (got == 0) {
            break;
        }
        print_line(offset, bytes, (int)got);
        for (size_t i = 0; i < got; i++) {
            if (bytes[i] == '\n') {
                line_feeds++;
            } else if (bytes[i] == '\r') {
                returns++;
            } else if (bytes[i] == 0) {
                zeros++;
            } else if (isprint(bytes[i]) || bytes[i] == '\t') {
                printable++;
            } else if (bytes[i] >= 128) {
                high++;                    /* part of a UTF-8 letter such as é, or binary data */
            } else {
                others++;                  /* a control code such as 01 or 1B */
            }
        }
        offset += got;
    }
    int failed = ferror(file);
    fclose(file);

    if (failed) {
        printf("Something went wrong while reading \"%s\".\n", name);
        return 1;
    }
    if (offset == 0) {
        printf("\"%s\" is empty: it has no bytes.\n", name);
        return 0;
    }

    printf("\n%lu byte%s shown", offset, offset == 1 ? "" : "s");
    if (limit != 0 && (long)offset == limit) {
        printf(" (the first %ld)", limit);
    }
    printf(".\n");
    printf("  printable characters and tabs: %lu\n", printable);
    printf("  line feeds (0A, \\n):           %lu\n", line_feeds);
    printf("  returns (0D, \\r):              %lu\n", returns);
    printf("  zero bytes (00):               %lu\n", zeros);
    printf("  bytes above 127 (80 to FF):    %lu\n", high);
    printf("  other control codes:           %lu\n", others);
    if (zeros > 0 || others > 0) {
        printf("It has zero bytes or control codes, so it is probably not a text file.\n");
    } else if (returns > 0 && returns == line_feeds) {
        printf("Every line ends with 0D 0A: this text was saved with Windows line ends.\n");
    } else if (returns == 0 && line_feeds > 0) {
        printf("Lines end with 0A only: this text uses Linux line ends.\n");
    }
    return 0;
}
