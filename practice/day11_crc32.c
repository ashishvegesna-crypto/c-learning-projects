/* Day 11: CRC-32, the check number that zip files and PNG pictures use
 *
 * When a file is copied or sent, a few bits may get changed by mistake.
 * A CRC (cyclic redundancy check) is a 32-bit number worked out from all
 * the bytes. If the file and the CRC are sent together, the other side
 * works out the CRC again: if it is different, the file was damaged.
 * Changing even one bit changes the CRC completely.
 *
 * How it works, one bit at a time:
 *   - Start with crc = 0xFFFFFFFF.
 *   - For each byte, XOR it into the low 8 bits of crc.
 *   - Then 8 times: if the lowest bit of crc is 1, shift crc right by 1
 *     and XOR it with the number 0xEDB88320; otherwise just shift right.
 *   - At the end, flip all the bits with ~.
 *
 * (This is long division of the bits by a fixed "polynomial", where
 * subtracting is done with XOR. 0xEDB88320 is that polynomial written
 * backwards, as zip files use it.)
 *
 * Doing 8 small steps for every byte is slow, so the fast way works out
 * the result of those 8 steps for all 256 possible bytes once, into a
 * table. Then each byte needs only one table lookup, one shift and one
 * XOR. The program does both and checks that they agree, and checks
 * that "123456789" gives CBF43926, the number every CRC-32 must give.
 *
 * Give file names when starting the program (./day11_crc32 notes.txt
 * day11_crc32.c) to get the CRC and size of each file, or none to type
 * lines of text.
 *
 * Shows: uint32_t, >>, ^, & and ~ on 32-bit numbers, a table worked out
 *        once with static, reading any file in "rb" mode with fread,
 *        and argc / argv.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <stdint.h>   /* uint32_t */

#define POLY 0xEDB88320u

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

/* The slow way: 8 steps for every byte. crc is the running value, so a
 * long file can be done in pieces (start with 0xFFFFFFFF). */
uint32_t crc_bits(uint32_t crc, const unsigned char *data, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int k = 0; k < 8; k++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ POLY;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/* The table of what the 8 steps do to each possible byte. */
static uint32_t table[256];
static int table_ready = 0;

void make_table(void)
{
    for (uint32_t b = 0; b < 256; b++) {
        unsigned char byte = (unsigned char)b;
        /* Starting from 0 and feeding one byte gives exactly the 8 steps. */
        table[b] = crc_bits(0, &byte, 1);
    }
    table_ready = 1;
}

/* The fast way: one lookup for every byte. */
uint32_t crc_table(uint32_t crc, const unsigned char *data, size_t len)
{
    if (!table_ready) {
        make_table();
    }
    for (size_t i = 0; i < len; i++) {
        crc = (crc >> 8) ^ table[(crc ^ data[i]) & 0xFF];
    }
    return crc;
}

uint32_t crc32_of(const char *text)
{
    return ~crc_table(0xFFFFFFFFu, (const unsigned char *)text, strlen(text));
}

/* How many of the 32 bits are 1. */
int count_ones(uint32_t x)
{
    int n = 0;
    while (x != 0) {
        x &= x - 1;     /* removes the lowest 1 bit */
        n++;
    }
    return n;
}

void print_bits(uint32_t x)
{
    for (int i = 31; i >= 0; i--) {
        putchar((x >> i) & 1 ? '1' : '0');
        if (i % 8 == 0 && i > 0) {
            putchar(' ');
        }
    }
}

/* CRC of a whole file, read 4096 bytes at a time. Returns 0 if the file
 * cannot be read. */
int crc_of_file(const char *path, uint32_t *crc_out, long long *size_out)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    unsigned char buffer[4096];
    uint32_t crc = 0xFFFFFFFFu;
    long long size = 0;
    size_t got;
    while ((got = fread(buffer, 1, sizeof buffer, f)) > 0) {
        crc = crc_table(crc, buffer, got);
        size += (long long)got;
    }
    int ok = !ferror(f);
    fclose(f);
    *crc_out = ~crc;
    *size_out = size;
    return ok;
}

/* Check both ways on the standard test text. */
int self_check(void)
{
    const char *test = "123456789";
    const unsigned char *bytes = (const unsigned char *)test;
    uint32_t slow = ~crc_bits(0xFFFFFFFFu, bytes, 9);
    uint32_t fast = ~crc_table(0xFFFFFFFFu, bytes, 9);
    printf("Check: CRC-32 of \"123456789\" is %08X bit by bit and %08X with the table",
           (unsigned)slow, (unsigned)fast);
    if (slow == 0xCBF43926u && fast == 0xCBF43926u) {
        printf(" (right).\n");
        return 1;
    }
    printf(" (WRONG, it should be CBF43926).\n");
    return 0;
}

void type_lines(void)
{
    char text[1000];
    printf("\nType a line to get its CRC-32 (Enter on an empty line to stop).\n");
    while (read_line("\nText: ", text, sizeof text) && text[0] != '\0') {
        size_t len = strlen(text);
        const unsigned char *bytes = (const unsigned char *)text;
        uint32_t slow = ~crc_bits(0xFFFFFFFFu, bytes, len);
        uint32_t fast = crc32_of(text);
        printf("  %zu byte%s, CRC-32 %08X", len, len == 1 ? "" : "s", (unsigned)fast);
        if (slow == fast) {
            printf(" (both ways agree)\n");
        } else {
            printf(" (the two ways DIFFER: %08X)\n", (unsigned)slow);
        }
        printf("  In bits:              ");
        print_bits(fast);
        printf("\n");

        /* Flip the lowest bit of the first character, like a mistake
         * in sending, and compare. */
        char changed[1000];
        strcpy(changed, text);
        changed[0] = (char)(changed[0] ^ 1);
        uint32_t other = crc32_of(changed);
        printf("  With one bit changed: ");
        print_bits(other);
        printf("\n  (\"%c\" became \"%c\": CRC-32 %08X, %d of the 32 bits are different)\n",
               text[0], changed[0], (unsigned)other, count_ones(fast ^ other));
    }
}

int main(int argc, char *argv[])
{
    if (!self_check()) {
        return 1;
    }

    if (argc < 2) {
        type_lines();
        printf("Bye!\n");
        return 0;
    }

    int failed = 0;
    printf("\n%-8s  %12s  %s\n", "CRC-32", "Bytes", "File");
    for (int i = 1; i < argc; i++) {
        uint32_t crc;
        long long size;
        if (crc_of_file(argv[i], &crc, &size)) {
            printf("%08X  %12lld  %s\n", (unsigned)crc, size, argv[i]);
        } else {
            printf("%-8s  %12s  %s (cannot be opened or read)\n", "--------", "", argv[i]);
            failed++;
        }
    }
    if (failed > 0) {
        printf("%d file%s could not be read.\n", failed, failed == 1 ? "" : "s");
        return 1;
    }
    return 0;
}
