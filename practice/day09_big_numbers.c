/* Day 9: numbers too big for long long, kept as arrays of digits
 *
 * unsigned long long stops at about 18 digits, which is why
 * day03_factorial.c stops at 20!. Here a number is an array of digits,
 * one digit in each int, and we add and multiply them the way it is done
 * on paper.
 *
 * The digits are stored backwards: digit[0] is the ones, digit[1] the
 * tens, and so on. Then digit[i] is always worth 10^i, the carry moves to
 * a bigger index, and a number can grow at the end of the array without
 * moving the others.
 *
 * Shows: arrays of digits inside a struct, carries in a loop, the paper
 *        method for long multiplication, turning text into digits with
 *        ch - '0', and checking results against long long.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* isdigit */

#define MAX_DIGITS 3000   /* 1000! has 2568 digits */
#define MAX_FACTORIAL 1000
#define MAX_TYPED 100

typedef struct {
    int digit[MAX_DIGITS];   /* digit[0] is the ones */
    int length;              /* how many digits are used, at least 1 */
} Big;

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

void big_from_int(Big *b, int value)
{
    b->length = 0;
    do {
        b->digit[b->length++] = value % 10;
        value /= 10;
    } while (value > 0);
}

/* Drop zeros at the front (the end of the array), but keep at least one digit. */
void trim(Big *b)
{
    while (b->length > 1 && b->digit[b->length - 1] == 0) {
        b->length--;
    }
}

/* Turn text such as "000123" into a Big. Returns 0 if it has anything but digits. */
int big_from_text(Big *b, const char *text)
{
    int n = (int)strlen(text);
    if (n == 0 || n > MAX_TYPED) {
        return 0;
    }
    for (int i = 0; i < n; i++) {
        if (!isdigit((unsigned char)text[i])) {
            return 0;
        }
        b->digit[n - 1 - i] = text[i] - '0';   /* the last character is the ones */
    }
    b->length = n;
    trim(b);
    return 1;
}

void big_print(const Big *b)
{
    for (int i = b->length - 1; i >= 0; i--) {
        putchar('0' + b->digit[i]);
        int left = i;                           /* digits still to come */
        if (left > 0 && left % 3 == 0) {
            putchar(',');                       /* 1,234,567 is easier to read */
        }
    }
}

/* sum = a + b. Returns 0 if the answer would not fit. */
int big_add(const Big *a, const Big *b, Big *sum)
{
    int longest = a->length > b->length ? a->length : b->length;
    int carry = 0;
    for (int i = 0; i < longest; i++) {
        int total = carry;
        if (i < a->length) {
            total += a->digit[i];
        }
        if (i < b->length) {
            total += b->digit[i];
        }
        sum->digit[i] = total % 10;
        carry = total / 10;
    }
    sum->length = longest;
    if (carry > 0) {
        if (longest == MAX_DIGITS) {
            return 0;
        }
        sum->digit[sum->length++] = carry;
    }
    return 1;
}

/* product = a x b, the paper way: every digit of a times every digit of b,
 * added into place i + j. Returns 0 if the answer would not fit. */
int big_multiply(const Big *a, const Big *b, Big *product)
{
    if (a->length + b->length > MAX_DIGITS) {
        return 0;
    }
    int length = a->length + b->length;        /* the answer has at most this many digits */
    for (int i = 0; i < length; i++) {
        product->digit[i] = 0;
    }
    for (int i = 0; i < a->length; i++) {
        int carry = 0;
        for (int j = 0; j < b->length; j++) {
            int total = product->digit[i + j] + a->digit[i] * b->digit[j] + carry;
            product->digit[i + j] = total % 10;
            carry = total / 10;
        }
        product->digit[i + b->length] += carry;
    }
    product->length = length;
    trim(product);
    return 1;
}

/* b = b x small, for a small whole number (up to a few thousand). */
int big_times_small(Big *b, int small)
{
    int carry = 0;
    for (int i = 0; i < b->length; i++) {
        int total = b->digit[i] * small + carry;
        b->digit[i] = total % 10;
        carry = total / 10;
    }
    while (carry > 0) {
        if (b->length == MAX_DIGITS) {
            return 0;
        }
        b->digit[b->length++] = carry % 10;
        carry /= 10;
    }
    return 1;
}

int digit_sum(const Big *b)
{
    int sum = 0;
    for (int i = 0; i < b->length; i++) {
        sum += b->digit[i];
    }
    return sum;
}

void ask_big(const char *question, Big *b)
{
    char line[MAX_TYPED + 20];
    while (1) {
        read_line(question, line, sizeof line);
        if (big_from_text(b, line)) {
            return;
        }
        printf("  Please type only the digits 0 to 9 (1 to %d of them, no spaces or signs).\n",
               MAX_TYPED);
    }
}

/* Check 1 x 2 x ... up to 20 against unsigned long long. */
int check_small_factorials(void)
{
    Big b;
    unsigned long long expected = 1;
    char text[40];
    big_from_int(&b, 1);
    for (int n = 2; n <= 20; n++) {
        expected *= (unsigned long long)n;
        big_times_small(&b, n);
        snprintf(text, sizeof text, "%llu", expected);
        int len = (int)strlen(text);
        if (len != b.length) {
            return 0;
        }
        for (int i = 0; i < len; i++) {
            if (text[len - 1 - i] - '0' != b.digit[i]) {
                return 0;
            }
        }
    }
    return 1;
}

int main(void)
{
    static Big a, b, answer;   /* static: three 12 KB arrays are better off the stack */

    printf("Big numbers as arrays of digits\n");
    printf("Check: 2! to 20! match unsigned long long: %s\n",
           check_small_factorials() ? "yes" : "NO");
    while (1) {
        printf("\n1. Add two big numbers\n2. Multiply two big numbers\n"
               "3. Factorial (up to %d!)\n4. A power of 2 (up to 2^9000)\n0. Quit\n",
               MAX_FACTORIAL);
        int choice = ask_whole("Choice: ", 0, 4);
        if (choice == 0) {
            break;
        }
        if (choice == 1 || choice == 2) {
            ask_big("First number: ", &a);
            ask_big("Second number: ", &b);
            int ok = choice == 1 ? big_add(&a, &b, &answer) : big_multiply(&a, &b, &answer);
            if (!ok) {
                printf("  The answer has more than %d digits.\n", MAX_DIGITS);
                continue;
            }
            printf("  ");
            big_print(&a);
            printf(choice == 1 ? "\n+ " : "\nx ");
            big_print(&b);
            printf("\n= ");
        } else if (choice == 3) {
            int n = ask_whole("n (0 to 1000): ", 0, MAX_FACTORIAL);
            big_from_int(&answer, 1);
            for (int i = 2; i <= n; i++) {
                big_times_small(&answer, i);
            }
            printf("  %d! = ", n);
        } else {
            int n = ask_whole("2 to the power (0 to 9000): ", 0, 9000);
            big_from_int(&answer, 1);
            for (int i = 0; i < n; i++) {
                big_times_small(&answer, 2);
            }
            printf("  2^%d = ", n);
        }
        big_print(&answer);
        printf("\n  (%d digit%s, and the digits add up to %d)\n", answer.length,
               answer.length == 1 ? "" : "s", digit_sum(&answer));
    }
    printf("Bye!\n");
    return 0;
}
