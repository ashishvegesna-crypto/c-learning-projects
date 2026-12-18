/* Day 7: every order of the letters in a word, with recursion
 *
 * To list every order (permutation) of "abc": put each letter first in
 * turn, then list every order of the letters that are left. The letters
 * left are a shorter word, so the function calls itself, and a word of
 * one letter has only one order. Swapping a letter to the front and
 * swapping it back afterwards ("backtracking") lets us use one array.
 *
 * A word with repeated letters such as "aab" would print the same order
 * twice, so at each place a letter is only tried once.
 *
 * Shows: recursion with a changing start index, swapping through
 *        pointers, and counting the answers with n! / (repeats!).
 */

#include <ctype.h>    /* isalpha, tolower */
#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

#define MAX_LETTERS 7          /* 7! = 5040 orders, enough to print */

int printed;                   /* how many orders have been printed */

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

void swap(char *a, char *b)
{
    char temp = *a;
    *a = *b;
    *b = temp;
}

/* Print every order of word, keeping word[0] .. word[start - 1] fixed. */
void permute(char word[], int start, int length)
{
    if (start == length) {
        /* 8 words on each line, with two spaces between them */
        if (printed % 8 != 0) {
            printf("  ");
        }
        printf("%s", word);
        printed++;
        if (printed % 8 == 0) {
            printf("\n");
        }
        return;
    }

    for (int i = start; i < length; i++) {
        /* Has this letter already been tried at this place? */
        int seen = 0;
        for (int j = start; j < i; j++) {
            if (word[j] == word[i]) {
                seen = 1;
                break;
            }
        }
        if (seen) {
            continue;
        }

        swap(&word[start], &word[i]);      /* choose word[i] for this place */
        permute(word, start + 1, length);  /* order the rest */
        swap(&word[start], &word[i]);      /* put it back (backtrack) */
    }
}

long long factorial(int n)
{
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

/* n! divided by (count of each repeated letter)! */
long long expected_orders(const char *word)
{
    int counts[26] = {0};
    for (int i = 0; word[i] != '\0'; i++) {
        counts[word[i] - 'a']++;
    }
    long long result = factorial((int)strlen(word));
    for (int letter = 0; letter < 26; letter++) {
        result /= factorial(counts[letter]);
    }
    return result;
}

int main(void)
{
    char word[100];

    while (1) {
        read_line("Word of 1 to 7 letters (Enter for \"abc\"): ", word, sizeof word);
        if (word[0] == '\0') {
            strcpy(word, "abc");
        }

        int length = (int)strlen(word);
        int ok = length <= MAX_LETTERS;
        for (int i = 0; ok && i < length; i++) {
            if (!isalpha((unsigned char)word[i])) {
                ok = 0;
            }
            word[i] = (char)tolower((unsigned char)word[i]);
        }
        if (ok) {
            break;
        }
        printf("  Please type 1 to %d letters from a to z, with no spaces.\n", MAX_LETTERS);
    }

    printf("\nEvery order of \"%s\":\n", word);
    printed = 0;
    permute(word, 0, (int)strlen(word));
    if (printed % 8 != 0) {
        printf("\n");
    }

    long long expected = expected_orders(word);
    printf("\n%d order%s printed. ", printed, printed == 1 ? "" : "s");
    printf("Expected %d! / (repeats!) = %lld: %s\n",
           (int)strlen(word), expected, printed == expected ? "correct" : "WRONG");
    return 0;
}
