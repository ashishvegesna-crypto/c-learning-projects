/* Day 11: Base64, bytes written with 64 safe characters
 *
 * Email and web pages were made for plain text, so a picture or any
 * other bytes are often sent as Base64: text made only of A-Z, a-z,
 * 0-9, + and /. It is not a secret code, just another way to write the
 * same bytes (anyone can decode it).
 *
 * 64 characters means each one carries 6 bits (2^6 = 64). 3 bytes are
 * 24 bits, which is exactly 4 groups of 6, so every 3 bytes become 4
 * characters:
 *
 *     bytes:    M        a        n
 *     bits:     01001101 01100001 01101110
 *     groups:   010011 010110 000101 101110
 *     numbers:  19     22     5      46
 *     Base64:   T      W      F      u
 *
 * If the last group has only 1 or 2 bytes, the missing bits are 0 and
 * the text ends with == or = so its length is always a multiple of 4.
 *
 * To decode, a table of 256 numbers gives the value of each character
 * (or -1 when it is not a Base64 character), and the 4 values are
 * joined back into 24 bits with << and | and cut into 3 bytes with >>
 * and &.
 *
 * Give a file name when starting the program (./day11_base64 notes.txt)
 * to print that file in Base64, in lines of 76 characters as email
 * does. With no file name, a menu encodes and decodes typed lines.
 *
 * Shows: <<, >>, | and & on bytes, a lookup table built once, unsigned
 *        char, checking every character of the input, and reading a
 *        file in "rb" mode.
 */

#include <stdio.h>
#include <string.h>   /* strchr, strcspn, strlen, strcmp */

#define LINE_SIZE 600
#define LINE_WIDTH 76

static const char ALPHABET[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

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

/* Turn 1 to 3 bytes into 4 characters (with = for missing bytes). */
void encode_group(const unsigned char *in, int len, char out[4])
{
    unsigned long bits = (unsigned long)in[0] << 16;
    if (len > 1) {
        bits |= (unsigned long)in[1] << 8;
    }
    if (len > 2) {
        bits |= in[2];
    }
    out[0] = ALPHABET[(bits >> 18) & 63];
    out[1] = ALPHABET[(bits >> 12) & 63];
    out[2] = len > 1 ? ALPHABET[(bits >> 6) & 63] : '=';
    out[3] = len > 2 ? ALPHABET[bits & 63] : '=';
}

/* Encode len bytes into out, which needs room for 4 * ((len + 2) / 3) + 1
 * characters. */
void encode(const unsigned char *in, size_t len, char *out)
{
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        int group = (len - i >= 3) ? 3 : (int)(len - i);
        encode_group(in + i, group, out + o);
        o += 4;
    }
    out[o] = '\0';
}

/* value_of[c] is the number 0 to 63 for a Base64 character, or -1. */
static int value_of[256];

void make_table(void)
{
    for (int i = 0; i < 256; i++) {
        value_of[i] = -1;
    }
    for (int i = 0; i < 64; i++) {
        value_of[(unsigned char)ALPHABET[i]] = i;
    }
}

/* Decode text into out (it needs room for 3 * strlen(text) / 4 bytes).
 * Returns the number of bytes, or -1 with a message in error. */
long decode(const char *text, unsigned char *out, char *error, size_t error_size)
{
    size_t len = strlen(text);
    if (len % 4 != 0) {
        snprintf(error, error_size,
                 "the length is %zu, but Base64 always comes in groups of 4 characters", len);
        return -1;
    }
    long o = 0;
    for (size_t i = 0; i < len; i += 4) {
        int v[4];
        int pad = 0;
        for (int k = 0; k < 4; k++) {
            unsigned char ch = (unsigned char)text[i + k];
            int last_group = (i + 4 == len);
            if (ch == '=' && last_group && k >= 2) {
                v[k] = 0;
                pad++;
                continue;
            }
            if (pad > 0 || value_of[ch] < 0) {
                if (ch == '=') {
                    snprintf(error, error_size,
                             "'=' at place %zu, but only the last 2 characters may be '='", i + k + 1);
                } else if (pad > 0) {
                    snprintf(error, error_size,
                             "'%c' at place %zu comes after '=' (only '=' may follow it)",
                             ch, i + k + 1);
                } else {
                    snprintf(error, error_size,
                             "'%c' at place %zu is not a Base64 character", ch, i + k + 1);
                }
                return -1;
            }
            v[k] = value_of[ch];
        }
        unsigned long bits = ((unsigned long)v[0] << 18) | ((unsigned long)v[1] << 12) |
                             ((unsigned long)v[2] << 6) | (unsigned long)v[3];
        out[o++] = (unsigned char)((bits >> 16) & 0xFF);
        if (pad < 2) {
            out[o++] = (unsigned char)((bits >> 8) & 0xFF);
        }
        if (pad < 1) {
            out[o++] = (unsigned char)(bits & 0xFF);
        }
    }
    return o;
}

/* The examples every Base64 program must get right (from RFC 4648). */
int self_check(void)
{
    const char *plain[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    const char *coded[] = {"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
    int ok = 1;
    for (int i = 0; i < 7; i++) {
        char out[20];
        unsigned char back[20];
        char error[100];
        size_t len = strlen(plain[i]);
        encode((const unsigned char *)plain[i], len, out);
        long n = decode(coded[i], back, error, sizeof error);
        if (strcmp(out, coded[i]) != 0 || n != (long)len || memcmp(back, plain[i], len) != 0) {
            printf("Self check FAILED for \"%s\" (got \"%s\")\n", plain[i], out);
            ok = 0;
        }
    }
    if (ok) {
        printf("Self check: the 7 standard examples encode and decode correctly.\n");
    }
    return ok;
}

void print_bits(unsigned value, int count)
{
    for (int b = count - 1; b >= 0; b--) {
        putchar((value >> b) & 1 ? '1' : '0');
    }
}

/* Show how the first 3 bytes of the text are cut into 4 groups. */
void show_first_group(const unsigned char *in, size_t len)
{
    int group = len >= 3 ? 3 : (int)len;
    char out[4];
    encode_group(in, group, out);

    printf("  The first %d byte%s, bit by bit:\n    bytes: ", group, group == 1 ? "" : "s");
    for (int k = 0; k < group; k++) {
        printf(" %-8c", in[k] >= 32 && in[k] < 127 ? in[k] : '?');
    }
    printf("\n    bits:  ");
    for (int k = 0; k < group; k++) {
        putchar(' ');
        print_bits(in[k], 8);
    }
    unsigned long bits = 0;
    for (int k = 0; k < 3; k++) {
        bits = (bits << 8) | (k < group ? in[k] : 0);
    }
    printf("\n    groups:");
    for (int k = 0; k < 4; k++) {
        printf(" ");
        if (out[k] == '=') {
            printf("(none)");
        } else {
            print_bits((unsigned)((bits >> (18 - 6 * k)) & 63), 6);
        }
    }
    printf("\n    chars: ");
    for (int k = 0; k < 4; k++) {
        printf(" %-6c", out[k]);
    }
    printf("\n");
}

/* Print decoded bytes, with \xNN for anything that is not plain text. */
void print_bytes(const unsigned char *b, long n)
{
    for (long i = 0; i < n; i++) {
        if (b[i] >= 32 && b[i] < 127) {
            putchar(b[i]);
        } else {
            printf("\\x%02X", b[i]);
        }
    }
}

int encode_file(const char *name)
{
    FILE *f = fopen(name, "rb");
    if (f == NULL) {
        printf("Cannot open %s\n", name);
        return 0;
    }
    unsigned char in[3];
    size_t got;
    int column = 0;
    long total = 0;
    while ((got = fread(in, 1, 3, f)) > 0) {
        char out[4];
        encode_group(in, (int)got, out);
        for (int k = 0; k < 4; k++) {
            putchar(out[k]);
            if (++column == LINE_WIDTH) {
                putchar('\n');
                column = 0;
            }
        }
        total += (long)got;
        if (got < 3) {
            break;
        }
    }
    if (column > 0) {
        putchar('\n');
    }
    int ok = !ferror(f);
    fclose(f);
    fprintf(stderr, "%s: %ld bytes became %ld Base64 characters.\n",
            name, total, 4 * ((total + 2) / 3));
    return ok;
}

int main(int argc, char *argv[])
{
    make_table();
    if (argc > 1) {
        int ok = 1;
        for (int i = 1; i < argc; i++) {
            ok = encode_file(argv[i]) && ok;
        }
        return ok ? 0 : 1;
    }
    if (!self_check()) {
        return 1;
    }

    char line[LINE_SIZE];
    while (1) {
        printf("\n1. Encode text into Base64\n2. Decode Base64 back into text\n");
        if (!read_line("Choice (Enter to stop): ", line, sizeof line) || line[0] == '\0') {
            break;
        }
        if (strcmp(line, "1") == 0) {
            if (!read_line("Text: ", line, sizeof line)) {
                break;
            }
            size_t len = strlen(line);
            char out[4 * ((LINE_SIZE + 2) / 3) + 1];
            encode((const unsigned char *)line, len, out);
            if (len > 0) {
                show_first_group((const unsigned char *)line, len);
            }
            printf("  Base64: %s\n", out);
            printf("  %zu byte%s became %zu characters.\n", len, len == 1 ? "" : "s", strlen(out));
        } else if (strcmp(line, "2") == 0) {
            if (!read_line("Base64: ", line, sizeof line)) {
                break;
            }
            unsigned char out[LINE_SIZE];
            char error[120];
            long n = decode(line, out, error, sizeof error);
            if (n < 0) {
                printf("  Cannot decode: %s.\n", error);
            } else {
                printf("  Text: ");
                print_bytes(out, n);
                printf("\n  %zu characters became %ld byte%s.\n", strlen(line), n, n == 1 ? "" : "s");
            }
        } else {
            printf("  Please type 1 or 2.\n");
        }
    }
    printf("Bye!\n");
    return 0;
}
