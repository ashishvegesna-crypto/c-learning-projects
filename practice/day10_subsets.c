/* Day 10: every subset of a list with a bit mask, and subset sums
 *
 * A list of n numbers has 2^n subsets (groups you can pick from it,
 * including picking none and picking all). Instead of recursion, we can
 * count from 0 to 2^n - 1 and let the bits of the counter choose: if bit
 * i is 1, number i is in the subset. With 3 numbers {4, 7, 9}:
 *
 *     mask 000 -> { }        mask 011 -> {4, 7}
 *     mask 001 -> {4}        ...
 *     mask 010 -> {7}        mask 111 -> {4, 7, 9}
 *
 * Bit i of mask is tested with (mask >> i) & 1, and 1u << n is 2^n.
 *
 * The program uses this to find every subset that adds up to a target
 * (the "subset sum" problem). It counts the numbers in a subset with a
 * trick: mask & (mask - 1) clears the lowest 1 bit, so the number of
 * times we can do it before reaching 0 is the number of 1 bits.
 *
 * Last, it walks the subsets in Gray code order, mask ^ (mask >> 1),
 * where each subset differs from the one before by exactly one number
 * going in or out.
 *
 * Shows: <<, >>, & and ^ on unsigned numbers, a loop over 2^n masks,
 *        reading a list of numbers from one line with strtol.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, strtol */
#include <string.h>   /* strchr, strcspn */
#include <errno.h>    /* errno, ERANGE */

#define MAX_NUMBERS 16    /* 2^16 = 65536 subsets */
#define MAX_SHOWN 20      /* print at most this many matching subsets */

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* Read up to MAX_NUMBERS numbers from 1 to 1000 typed on one line.
 * Enter gives a sample list. Returns how many there are. */
int ask_numbers(int numbers[])
{
    const int sample[] = {3, 34, 4, 12, 5, 2};
    char line[300];

    while (1) {
        read_line("Numbers from 1 to 1000 on one line (Enter for 3 34 4 12 5 2): ",
                  line, sizeof line);
        if (line[0] == '\0') {
            int n = (int)(sizeof sample / sizeof sample[0]);
            for (int i = 0; i < n; i++) {
                numbers[i] = sample[i];
            }
            return n;
        }

        int n = 0, ok = 1;
        char *p = line;
        while (ok) {
            char *end;
            errno = 0;
            long value = strtol(p, &end, 10);
            if (end == p) {
                /* No number here: fine if only spaces are left. */
                while (*end == ' ' || *end == ',') {
                    end++;
                }
                if (*end != '\0') {
                    printf("  \"%s\" is not a number.\n", end);
                    ok = 0;
                }
                break;
            }
            if (errno == ERANGE || value < 1 || value > 1000) {
                printf("  %.*s is not from 1 to 1000.\n", (int)(end - p), p);
                ok = 0;
            } else if (n == MAX_NUMBERS) {
                printf("  At most %d numbers, please.\n", MAX_NUMBERS);
                ok = 0;
            } else {
                numbers[n++] = (int)value;
            }
            p = end;
            while (*p == ',') {
                p++;      /* allow 3, 34, 4 as well as 3 34 4 */
            }
        }
        if (ok && n > 0) {
            return n;
        }
        if (ok) {
            printf("  Please type at least one number.\n");
        }
    }
}

/* Number of 1 bits: each mask & (mask - 1) clears the lowest one. */
int count_bits(unsigned mask)
{
    int count = 0;
    while (mask != 0) {
        mask &= mask - 1;
        count++;
    }
    return count;
}

/* The lowest n bits of mask, the highest first, like 0101. */
void print_bits(unsigned mask, int n)
{
    for (int i = n - 1; i >= 0; i--) {
        putchar((mask >> i) & 1 ? '1' : '0');
    }
}

void print_subset(const int numbers[], int n, unsigned mask)
{
    int first = 1;
    printf("{");
    for (int i = 0; i < n; i++) {
        if ((mask >> i) & 1) {
            printf(first ? "%d" : ", %d", numbers[i]);
            first = 0;
        }
    }
    printf("}");
}

int subset_sum(const int numbers[], int n, unsigned mask)
{
    int sum = 0;
    for (int i = 0; i < n; i++) {
        if ((mask >> i) & 1) {
            sum += numbers[i];
        }
    }
    return sum;
}

void list_all(const int numbers[], int n)
{
    unsigned total = 1u << n;
    printf("\nAll %u subsets (bit i is 1 when number i is in):\n", total);
    for (unsigned mask = 0; mask < total; mask++) {
        printf("  ");
        print_bits(mask, n);
        printf("  sum %4d  ", subset_sum(numbers, n, mask));
        print_subset(numbers, n, mask);
        printf("\n");
    }
}

void find_target(const int numbers[], int n, int target)
{
    unsigned total = 1u << n;
    unsigned best = 0;
    int found = 0, best_size = n + 1;

    printf("\nSubsets that add up to %d:\n", target);
    for (unsigned mask = 1; mask < total; mask++) {   /* 1: skip the empty subset */
        if (subset_sum(numbers, n, mask) != target) {
            continue;
        }
        found++;
        if (found <= MAX_SHOWN) {
            printf("  ");
            print_bits(mask, n);
            printf("  ");
            print_subset(numbers, n, mask);
            printf("\n");
        }
        int size = count_bits(mask);
        if (size < best_size) {
            best_size = size;
            best = mask;
        }
    }
    if (found == 0) {
        printf("  None of the %u subsets adds up to %d.\n", total - 1, target);
        return;
    }
    if (found > MAX_SHOWN) {
        printf("  ... and %d more.\n", found - MAX_SHOWN);
    }
    printf("  %d subset%s out of %u. The one with the fewest numbers (%d) is ",
           found, found == 1 ? "" : "s", total - 1, best_size);
    print_subset(numbers, n, best);
    printf(".\n");
}

/* Gray code: gray = mask ^ (mask >> 1). Two neighbours differ in one bit,
 * so each step adds or removes exactly one number. */
void gray_walk(const int numbers[], int n)
{
    unsigned total = 1u << n;
    unsigned before = 0;
    printf("\nGray code order, one number in or out at each step:\n");
    for (unsigned mask = 0; mask < total; mask++) {
        unsigned gray = mask ^ (mask >> 1);
        printf("  ");
        print_bits(gray, n);
        printf("  ");
        if (mask > 0) {
            unsigned changed = gray ^ before;   /* only one bit is set */
            int i = 0;
            while ((changed >> i) != 1) {
                i++;
            }
            printf("%s %4d   ", gray & changed ? "add   " : "remove", numbers[i]);
        } else {
            printf("start         ");
        }
        print_subset(numbers, n, gray);
        printf("\n");
        before = gray;
    }
}

int main(void)
{
    int numbers[MAX_NUMBERS];

    printf("Subsets with a bit mask\n");
    while (1) {
        printf("\n");
        int n = ask_numbers(numbers);
        if (n <= 5) {
            list_all(numbers, n);
        } else {
            printf("  %d numbers have %u subsets, too many to list them all.\n", n, 1u << n);
        }

        int target = ask_whole("Target sum (1 to 16000, Enter for 9): ", 1, 16000, 9);
        find_target(numbers, n, target);

        if (n <= 4) {
            gray_walk(numbers, n);
        }

        if (ask_whole("\nAgain? (1 = yes, Enter for no): ", 0, 1, 0) != 1) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
