/* Day 13: numbers in words, the Indian way and the international way
 *
 * Type an amount such as 1234567.50 and see it as a cheque would need it:
 *
 *     Indian:        12,34,567.50
 *                    twelve lakh thirty-four thousand five hundred
 *                    sixty-seven rupees and fifty paise only
 *     International: 1,234,567.50
 *                    one million two hundred thirty-four thousand five
 *                    hundred sixty-seven
 *
 * The Indian system groups the last 3 digits, then 2 at a time:
 *     thousand = 1,000   lakh = 1,00,000   crore = 1,00,00,000
 * Above 99 crore the counting starts again in front of "crore", so
 * 1234,56,78,901 is "one thousand two hundred thirty-four crore ...".
 * The international system groups 3 at a time: thousand, million,
 * billion, trillion.
 *
 * Both are written by one recursive function that is given a table of
 * scales: for the biggest scale that fits, it writes (n / scale) in
 * words, the scale's name, and then the rest (n % scale) in words.
 *
 * To check the words, they are read back into a number and compared.
 * You can also type words yourself (choice 2), such as
 * "three crore five lakh" or "two million forty", to get the number.
 * Reading back keeps a small stack: when a scale word comes, every part
 * smaller than it is added up and multiplied by it, which is how
 * "one thousand two hundred crore" becomes 1200 crore and not
 * 1000 + 200 crore.
 *
 * Shows: recursion, tables of strings and structs, long long,
 *        building a string piece by piece with snprintf, splitting
 *        typed text into words, and careful checks on typed numbers.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, strtoll */
#include <string.h>   /* strlen, strcmp, strchr, strcspn */
#include <ctype.h>    /* isdigit, isalpha, tolower */

#define MAX_AMOUNT 999999999999999LL   /* 15 nines, about 10^15 */
#define TEXT_SIZE 1000

typedef struct {
    long long value;
    const char *name;
} Scale;

/* Biggest first, ending with {0, NULL}. */
static const Scale indian[] = {
    {10000000LL, "crore"}, {100000LL, "lakh"}, {1000LL, "thousand"}, {0, NULL}
};
static const Scale international[] = {
    {1000000000000LL, "trillion"}, {1000000000LL, "billion"},
    {1000000LL, "million"}, {1000LL, "thousand"}, {0, NULL}
};

static const char *ones[20] = {
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight",
    "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen",
    "sixteen", "seventeen", "eighteen", "nineteen"
};
static const char *tens[10] = {
    "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
    "eighty", "ninety"
};

/* Add a word to the end of text, with a space before it if needed. */
void add_word(char *text, const char *word)
{
    size_t used = strlen(text);
    snprintf(text + used, TEXT_SIZE - used, "%s%s", used > 0 ? " " : "", word);
}

/* 1 to 999 */
void under_thousand(int n, char *text)
{
    if (n >= 100) {
        add_word(text, ones[n / 100]);
        add_word(text, "hundred");
        n %= 100;
    }
    if (n >= 20) {
        char word[20];
        if (n % 10 != 0) {
            snprintf(word, sizeof word, "%s-%s", tens[n / 10], ones[n % 10]);
        } else {
            snprintf(word, sizeof word, "%s", tens[n / 10]);
        }
        add_word(text, word);
    } else if (n > 0) {
        add_word(text, ones[n]);
    }
}

/* n >= 1. The recursion: (n / scale) words, scale name, then the rest. */
void in_words(long long n, const Scale scales[], char *text)
{
    for (int i = 0; scales[i].name != NULL; i++) {
        if (n >= scales[i].value) {
            in_words(n / scales[i].value, scales, text);
            add_word(text, scales[i].name);
            if (n % scales[i].value != 0) {
                in_words(n % scales[i].value, scales, text);
            }
            return;
        }
    }
    under_thousand((int)n, text);
}

void number_to_words(long long n, const Scale scales[], char *text)
{
    text[0] = '\0';
    if (n == 0) {
        add_word(text, "zero");
    } else {
        in_words(n, scales, text);
    }
}

/* 1234567 -> "12,34,567" (Indian) or "1,234,567" (international) */
void with_commas(long long n, int indian_style, char *out, int size)
{
    char digits[30];
    snprintf(digits, sizeof digits, "%lld", n);
    int len = (int)strlen(digits);
    int pos = 0;
    for (int i = 0; i < len && pos < size - 1; i++) {
        int left = len - i;     /* digits from here to the end */
        int comma;
        if (indian_style) {
            comma = left == 3 || (left > 3 && (left - 3) % 2 == 0);
        } else {
            comma = left % 3 == 0;
        }
        if (comma && i > 0 && pos < size - 2) {
            out[pos++] = ',';
        }
        out[pos++] = digits[i];
    }
    out[pos] = '\0';
}

/* ---------- reading words back ---------- */

long long word_value(const char *w)
{
    for (int i = 0; i < 20; i++) {
        if (strcmp(w, ones[i]) == 0) {
            return i;
        }
    }
    for (int i = 2; i < 10; i++) {
        if (strcmp(w, tens[i]) == 0) {
            return i * 10;
        }
    }
    return -1;
}

long long scale_value(const char *w)
{
    for (int i = 0; indian[i].name != NULL; i++) {
        if (strcmp(w, indian[i].name) == 0) {
            return indian[i].value;
        }
    }
    for (int i = 0; international[i].name != NULL; i++) {
        if (strcmp(w, international[i].name) == 0) {
            return international[i].value;
        }
    }
    if (strcmp(w, "lac") == 0 || strcmp(w, "lakhs") == 0) {
        return 100000LL;
    }
    if (strcmp(w, "crores") == 0) {
        return 10000000LL;
    }
    return -1;
}

/* Turns words into a number. Returns -1 and writes a reason when the
 * words are not a number this program understands. */
long long words_to_number(const char *words, char *problem, int size)
{
    long long parts[20];
    int count = 0;
    long long current = 0;
    int seen_word = 0;
    int last_was_number = 0;   /* to refuse "twenty twenty" or "five seven" */
    long long last_small = 0;
    char word[40];
    int i = 0;

    problem[0] = '\0';
    while (1) {
        /* take the next word: letters only, "-" and "," split words */
        while (words[i] != '\0' && !isalpha((unsigned char)words[i])) {
            if (!isspace((unsigned char)words[i]) && words[i] != '-' && words[i] != ',') {
                snprintf(problem, size, "\"%c\" is not part of a number in words", words[i]);
                return -1;
            }
            i++;
        }
        if (words[i] == '\0') {
            break;
        }
        int len = 0;
        while (isalpha((unsigned char)words[i])) {
            if (len < (int)sizeof word - 1) {
                word[len++] = (char)tolower((unsigned char)words[i]);
            }
            i++;
        }
        word[len] = '\0';
        if (strcmp(word, "and") == 0) {
            continue;
        }

        long long v = word_value(word);
        long long s = scale_value(word);
        if (v >= 0) {
            /* a number word can follow a tens word ("forty two") only
             * when it is 1 to 9 */
            if (last_was_number && !(last_small >= 20 && last_small % 10 == 0 && v >= 1 && v <= 9)) {
                snprintf(problem, size, "\"%s\" cannot come straight after another number word", word);
                return -1;
            }
            if (v == 0 && seen_word) {
                snprintf(problem, size, "\"zero\" can only be used on its own");
                return -1;
            }
            current += v;
            last_small = v;
            last_was_number = 1;
        } else if (strcmp(word, "hundred") == 0) {
            if (current < 1 || current > 9 || (current == 0 && !seen_word)) {
                snprintf(problem, size, "\"hundred\" needs one to nine in front of it");
                return -1;
            }
            current *= 100;
            last_was_number = 0;
        } else if (s > 0) {
            /* "crore" and "trillion" are the biggest words, so they take
             * every part before them ("one crore crore" is 10^14) */
            int biggest = s == indian[0].value || s == international[0].value;
            long long sum = current;
            while (count > 0 && (parts[count - 1] < s || biggest)) {
                sum += parts[--count];
            }
            if (sum == 0) {
                snprintf(problem, size, "\"%s\" needs a number in front of it", word);
                return -1;
            }
            if (sum > MAX_AMOUNT / s) {
                snprintf(problem, size, "the number is too big (the limit is 15 digits)");
                return -1;
            }
            if (count >= 20) {
                snprintf(problem, size, "too many parts");
                return -1;
            }
            parts[count++] = sum * s;
            current = 0;
            last_was_number = 0;
        } else {
            snprintf(problem, size, "I do not know the word \"%s\"", word);
            return -1;
        }
        seen_word = 1;
    }
    if (!seen_word) {
        snprintf(problem, size, "there are no words");
        return -1;
    }
    long long total = current;
    for (int k = 0; k < count; k++) {
        total += parts[k];
    }
    if (total > MAX_AMOUNT) {
        snprintf(problem, size, "the number is too big (the limit is 15 digits)");
        return -1;
    }
    return total;
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

/* Reads "1234", "1234.5", "1234.50" or "12,34,567.50" into whole
 * rupees and paise. Returns 0 and says why when it is not an amount. */
int parse_amount(const char *line, long long *rupees, int *paise)
{
    char digits[40];
    int len = 0;
    int i = 0;
    while (line[i] == ' ') {
        i++;
    }
    if (line[i] == '-') {
        printf("  Please type an amount that is not negative.\n");
        return 0;
    }
    for (; isdigit((unsigned char)line[i]) || line[i] == ','; i++) {
        if (line[i] != ',' && len < (int)sizeof digits - 1) {
            digits[len++] = line[i];
        }
    }
    digits[len] = '\0';
    *paise = 0;
    if (line[i] == '.') {
        i++;
        if (!isdigit((unsigned char)line[i])) {
            printf("  Please put 1 or 2 digits after the point, such as 12.50.\n");
            return 0;
        }
        *paise = (line[i] - '0') * 10;
        i++;
        if (isdigit((unsigned char)line[i])) {
            *paise += line[i] - '0';
            i++;
        }
        if (isdigit((unsigned char)line[i])) {
            printf("  Paise have at most 2 digits after the point.\n");
            return 0;
        }
    }
    while (line[i] == ' ') {
        i++;
    }
    if (len == 0 || line[i] != '\0') {
        printf("  Please type an amount such as 1234567 or 1234.50.\n");
        return 0;
    }
    if (len > 15) {
        printf("  That is too big: up to 15 digits before the point, please.\n");
        return 0;
    }
    *rupees = strtoll(digits, NULL, 10);
    return 1;
}

/* ---------- the two choices ---------- */

void show_amount(long long rupees, int paise)
{
    char text[TEXT_SIZE], commas[40], problem[100];

    with_commas(rupees, 1, commas, sizeof commas);
    printf("\n  Indian:        %s.%02d\n", commas, paise);
    number_to_words(rupees, indian, text);
    printf("                 %s\n", text);
    long long back = words_to_number(text, problem, sizeof problem);

    char cheque[TEXT_SIZE + 200];
    if (paise > 0) {
        char paise_words[100];
        number_to_words(paise, indian, paise_words);
        snprintf(cheque, sizeof cheque, "Rupees %s and %s paise only", text, paise_words);
    } else {
        snprintf(cheque, sizeof cheque, "Rupees %s only", text);
    }
    printf("  On a cheque:   %s\n", cheque);

    with_commas(rupees, 0, commas, sizeof commas);
    printf("  International: %s.%02d\n", commas, paise);
    number_to_words(rupees, international, text);
    printf("                 %s\n", text);
    long long back2 = words_to_number(text, problem, sizeof problem);

    if (back == rupees && back2 == rupees) {
        printf("  Check: both sets of words read back as %lld.\n", rupees);
    } else {
        printf("  Check FAILED: the words read back as %lld and %lld.\n", back, back2);
    }
}

void number_choice(void)
{
    char line[200];
    while (1) {
        read_line("\nAmount (Enter for 1234567.50, q for the menu): ", line, sizeof line);
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            return;
        }
        long long rupees = 1234567;
        int paise = 50;
        if (line[0] != '\0' && !parse_amount(line, &rupees, &paise)) {
            continue;
        }
        show_amount(rupees, paise);
    }
}

void words_choice(void)
{
    char line[TEXT_SIZE], problem[100];
    while (1) {
        read_line("\nWords (Enter for \"three crore five lakh twenty\", q for the menu): ",
                  line, sizeof line);
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            return;
        }
        if (line[0] == '\0') {
            snprintf(line, sizeof line, "three crore five lakh twenty");
        }
        long long n = words_to_number(line, problem, sizeof problem);
        if (n < 0) {
            printf("  Sorry, %s.\n", problem);
            continue;
        }
        char commas[40], text[TEXT_SIZE];
        with_commas(n, 1, commas, sizeof commas);
        printf("  = %s (Indian commas)\n", commas);
        with_commas(n, 0, commas, sizeof commas);
        printf("  = %s (international commas)\n", commas);
        number_to_words(n, indian, text);
        printf("  Written the Indian way:        %s\n", text);
        number_to_words(n, international, text);
        printf("  Written the international way: %s\n", text);
    }
}

/* Every number from 0 to 200000, and some big ones, must read back. */
void self_check(void)
{
    static const long long big[] = {
        999999, 1000000, 9999999, 10000000, 10000001, 100000000, 999999999,
        1000000000, 1234567890123LL, 100000000000000LL, MAX_AMOUNT
    };
    char text[TEXT_SIZE], problem[100];
    int checked = 0, failed = 0;
    for (int pass = 0; pass < 2; pass++) {
        const Scale *scales = pass == 0 ? indian : international;
        for (long long n = 0; n <= 200000; n++) {
            number_to_words(n, scales, text);
            checked++;
            if (words_to_number(text, problem, sizeof problem) != n) {
                if (failed < 5) {
                    printf("  %lld -> \"%s\" does not read back\n", n, text);
                }
                failed++;
            }
        }
        for (int k = 0; k < (int)(sizeof big / sizeof big[0]); k++) {
            number_to_words(big[k], scales, text);
            checked++;
            if (words_to_number(text, problem, sizeof problem) != big[k]) {
                printf("  %lld -> \"%s\" does not read back\n", big[k], text);
                failed++;
            }
        }
    }
    static const struct {
        long long n;
        const char *indian, *international;
    } commas[] = {
        {100, "100", "100"}, {1000, "1,000", "1,000"}, {100000, "1,00,000", "100,000"},
        {1234567, "12,34,567", "1,234,567"}, {10000000, "1,00,00,000", "10,000,000"}
    };
    for (int k = 0; k < (int)(sizeof commas / sizeof commas[0]); k++) {
        char a[40], b[40];
        with_commas(commas[k].n, 1, a, sizeof a);
        with_commas(commas[k].n, 0, b, sizeof b);
        checked++;
        if (strcmp(a, commas[k].indian) != 0 || strcmp(b, commas[k].international) != 0) {
            printf("  %lld is written %s and %s with commas\n", commas[k].n, a, b);
            failed++;
        }
    }
    printf("\n  %d numbers written and read back both ways (and a few with commas),"
           " %d failed.\n", checked, failed);
    number_to_words(MAX_AMOUNT, indian, text);
    printf("  The biggest one, %lld, the Indian way:\n    %s\n", MAX_AMOUNT, text);
}

int main(void)
{
    char line[100];
    printf("Numbers in words, the Indian way and the international way\n");
    while (1) {
        printf("\n1. Amount to words (and a cheque line)\n");
        printf("2. Words to a number\n");
        printf("3. Check every number from 0 to 200000 both ways\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            number_choice();
        } else if (strcmp(line, "2") == 0) {
            words_choice();
        } else if (strcmp(line, "3") == 0) {
            self_check();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
