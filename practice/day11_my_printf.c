/* Day 11: my own printf, functions that take any number of arguments
 *
 * printf("%d + %d = %d\n", a, b, a + b) takes 4 arguments, but
 * printf("Hi\n") takes only 1. A function like that is "variadic": its
 * last parameter is written as ... and <stdarg.h> reads the extra
 * arguments one at a time:
 *
 *     va_list args;            a pointer into the extra arguments
 *     va_start(args, format);  start just after the last named one
 *     va_arg(args, int);       take the next one, as an int
 *     va_end(args);            finish
 *
 * The function cannot find out how many extra arguments there are, or
 * what types they have. It must be told. printf is told by the format
 * string (each % is one argument), sum_of() below by a count first, and
 * max_of() by a -1 at the end. If the format and the arguments do not
 * match, va_arg just reads whatever is in memory, which is why gcc
 * -Wall warns about printf("%d", "text").
 *
 * The extra arguments are "promoted": a char or short arrives as an
 * int, and a float as a double, so va_arg(args, char) is wrong and
 * va_arg(args, int) is right for %c.
 *
 * my_format() understands %d, %u, %x, %c, %s, %% and %b (binary, which
 * the real printf does not have in C17), with an optional width such as
 * %5d or %-8s. It is checked against snprintf on many cases. A va_list
 * can also be passed on to another function: log_line() hands its
 * arguments to my_vformat(), the same way printf hands them to vprintf.
 *
 * Shows: <stdarg.h>, va_list, va_start, va_arg, va_end, a function
 *        that takes a va_list, a buffer that is never written past its
 *        end, and putting digits in an array backwards.
 */

#include <stdio.h>
#include <stdarg.h>   /* va_list, va_start, va_arg, va_end */
#include <stdlib.h>   /* strtol */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <limits.h>   /* INT_MIN, INT_MAX, UINT_MAX */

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

/* Adds up count numbers. The count says how many follow. */
int sum_of(int count, ...)
{
    va_list args;
    va_start(args, count);
    int total = 0;
    for (int i = 0; i < count; i++) {
        total += va_arg(args, int);
    }
    va_end(args);
    return total;
}

/* The biggest of some numbers that are 0 or more. A -1 marks the end. */
int max_of(int first, ...)
{
    va_list args;
    va_start(args, first);
    int best = first;
    int next;
    while ((next = va_arg(args, int)) != -1) {
        if (next > best) {
            best = next;
        }
    }
    va_end(args);
    return best;
}

/* A place to write that never goes past its end. len counts every
 * character, even the ones that did not fit, like snprintf does. */
typedef struct {
    char *out;
    size_t size;
    size_t len;
} Buffer;

void put(Buffer *b, char ch)
{
    if (b->len + 1 < b->size) {
        b->out[b->len] = ch;
    }
    b->len++;
}

/* Write text padded with spaces to the given width (on the left, or on
 * the right when left is 1). */
void put_padded(Buffer *b, const char *text, size_t text_len, int width, int left)
{
    int spaces = width > (int)text_len ? width - (int)text_len : 0;
    if (!left) {
        for (int i = 0; i < spaces; i++) {
            put(b, ' ');
        }
    }
    for (size_t i = 0; i < text_len; i++) {
        put(b, text[i]);
    }
    if (left) {
        for (int i = 0; i < spaces; i++) {
            put(b, ' ');
        }
    }
}

/* Turn a number into digits in the given base (2, 10 or 16). The digits
 * come out backwards, so they are put at the end of the array first. */
size_t unsigned_text(unsigned value, unsigned base, char *digits, size_t size)
{
    const char *symbols = "0123456789abcdef";
    size_t i = size;
    do {
        digits[--i] = symbols[value % base];
        value /= base;
    } while (value > 0);
    size_t len = size - i;
    memmove(digits, digits + i, len);
    return len;
}

/* The heart of it: read the format and take one argument for each %. */
int my_vformat(char *out, size_t size, const char *format, va_list args)
{
    Buffer b = {out, size, 0};
    for (const char *p = format; *p != '\0'; p++) {
        if (*p != '%') {
            put(&b, *p);
            continue;
        }
        p++;
        int left = 0;
        if (*p == '-') {
            left = 1;
            p++;
        }
        int width = 0;
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            p++;
        }

        char digits[40];
        size_t len;
        switch (*p) {
        case 'd': {
            int value = va_arg(args, int);
            /* Work with unsigned so INT_MIN does not overflow when made
             * positive. */
            unsigned magnitude = value < 0 ? 0u - (unsigned)value : (unsigned)value;
            digits[0] = '-';
            len = unsigned_text(magnitude, 10, digits + (value < 0), sizeof digits - 1);
            put_padded(&b, digits, len + (value < 0), width, left);
            break;
        }
        case 'u':
            len = unsigned_text(va_arg(args, unsigned), 10, digits, sizeof digits);
            put_padded(&b, digits, len, width, left);
            break;
        case 'x':
            len = unsigned_text(va_arg(args, unsigned), 16, digits, sizeof digits);
            put_padded(&b, digits, len, width, left);
            break;
        case 'b':
            len = unsigned_text(va_arg(args, unsigned), 2, digits, sizeof digits);
            put_padded(&b, digits, len, width, left);
            break;
        case 'c': {
            char ch = (char)va_arg(args, int);   /* a char arrives as an int */
            put_padded(&b, &ch, 1, width, left);
            break;
        }
        case 's': {
            const char *s = va_arg(args, const char *);
            if (s == NULL) {
                s = "(null)";
            }
            put_padded(&b, s, strlen(s), width, left);
            break;
        }
        case '%':
            put(&b, '%');
            break;
        case '\0':
            p--;          /* a % at the very end: stop at the \0 */
            put(&b, '%');
            break;
        default:
            /* Not something we know: print it as it was. */
            put(&b, '%');
            put(&b, *p);
            break;
        }
    }
    if (size > 0) {
        out[b.len < size ? b.len : size - 1] = '\0';
    }
    return (int)b.len;
}

int my_format(char *out, size_t size, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int len = my_vformat(out, size, format, args);
    va_end(args);
    return len;
}

/* Passes its arguments on, with a label in front. */
void log_line(const char *label, const char *format, ...)
{
    char text[200];
    va_list args;
    va_start(args, format);
    my_vformat(text, sizeof text, format, args);
    va_end(args);
    printf("  [%s] %s\n", label, text);
}

static int checks = 0;
static int failed = 0;

void compare(const char *mine, int mine_len, const char *real, int real_len)
{
    checks++;
    if (strcmp(mine, real) != 0 || mine_len != real_len) {
        failed++;
        printf("  DIFFERENT: mine \"%s\" (%d), snprintf \"%s\" (%d)\n",
               mine, mine_len, real, real_len);
    }
}

/* Run the same format through my_format and snprintf. */
#define SAME(...)                                                         \
    do {                                                                  \
        char mine[100], real[100];                                        \
        int a = my_format(mine, sizeof mine, __VA_ARGS__);                \
        int b = snprintf(real, sizeof real, __VA_ARGS__);                 \
        compare(mine, a, real, b);                                        \
    } while (0)

/* Write text into a buffer of only size characters, both ways. */
void check_cut(const char *text, size_t size)
{
    char mine[100], real[100];
    int a = my_format(mine, size, "%s", text);
    int b = snprintf(real, size, "%s", text);
    compare(mine, a, real, b);
}

void self_check(void)
{
    SAME("plain text");
    SAME("%d", 0);
    SAME("%d and %d", 42, -42);
    SAME("%d", INT_MAX);
    SAME("%d", INT_MIN);
    SAME("%u", UINT_MAX);
    SAME("%x", 255u);
    SAME("%x", 0xC0FFEEu);
    SAME("[%5d]", 42);
    SAME("[%-5d]", 42);
    SAME("[%3d]", -12345);
    SAME("%c%c%c", 'C', '1', '7');
    SAME("[%8s]", "right");
    SAME("[%-8s]|", "left");
    SAME("100%%");
    SAME("%s is %d years old", "Asha", 19);

    /* A buffer that is too small must be cut, but the length still
     * counts everything, like snprintf. */
    check_cut("Hello, world", 6);
    check_cut("Hi", 6);
    check_cut("anything", 1);

    /* %b is our own, so it is checked by hand. */
    char bits[40];
    my_format(bits, sizeof bits, "%b %b %8b", 5u, 0u, 10u);
    compare(bits, (int)strlen(bits), "101 0     1010", 14);

    checks++;
    if (sum_of(4, 10, 20, 30, 40) != 100 || sum_of(0) != 0) {
        failed++;
        printf("  sum_of is wrong\n");
    }
    checks++;
    if (max_of(3, 9, 2, -1) != 9 || max_of(7, -1) != 7) {
        failed++;
        printf("  max_of is wrong\n");
    }
    printf("Checked my_format against snprintf: %d checks, %d failed.\n", checks, failed);
}

int main(void)
{
    printf("My own printf with <stdarg.h>\n\n");
    self_check();

    printf("\nThe same function with different numbers of arguments:\n");
    printf("  sum_of(2, 5, 7)          = %d\n", sum_of(2, 5, 7));
    printf("  sum_of(5, 1, 2, 3, 4, 5) = %d\n", sum_of(5, 1, 2, 3, 4, 5));
    printf("  max_of(4, 17, 8, -1)     = %d   (the -1 marks the end)\n", max_of(4, 17, 8, -1));

    printf("\nlog_line() passes its arguments on through a va_list:\n");
    log_line("info", "%d students, %d passed", 60, 57);
    log_line("warn", "%s has only %d%% attendance", "Ravi", 68);

    char line[100];
    printf("\nType a number to see it through my_format (Enter to stop).\n");
    while (read_line("\nNumber: ", line, sizeof line) && line[0] != '\0') {
        char *end;
        long value = strtol(line, &end, 10);
        if (end == line || *end != '\0' || value < INT_MIN || value > INT_MAX) {
            printf("  Please type a whole number from %d to %d.\n", INT_MIN, INT_MAX);
            continue;
        }
        int n = (int)value;
        char text[150];
        my_format(text, sizeof text, "%%d [%d]  %%x [%x]  %%b [%b]", n, (unsigned)n, (unsigned)n);
        printf("  %s\n", text);
        if (n >= 32 && n < 127) {
            my_format(text, sizeof text, "As a character, %%c gives '%c'.", n);
            printf("  %s\n", text);
        }
        if (n < 0) {
            printf("  (%%x and %%b show the bits of a negative int as an unsigned number,\n"
                   "  in two's complement)\n");
        }
    }
    printf("Bye!\n");
    return 0;
}
