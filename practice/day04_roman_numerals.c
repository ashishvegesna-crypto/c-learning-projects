/* Day 4: Roman numerals
 *
 * Turns a number from 1 to 3999 into Roman numerals, and a Roman
 * numeral back into a number.
 *
 * Idea (number -> Roman): keep a table of values from biggest to
 * smallest, including the "subtractive" ones like 900 (CM) and 4 (IV).
 * For each value, write its symbol as many times as it fits.
 *     1994 = 1000 (M) + 900 (CM) + 90 (XC) + 4 (IV) = MCMXCIV
 *
 * Shows: two parallel arrays, a while loop inside a for loop, and a
 *        round trip check (convert back and compare).
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen, strcmp, strcspn */
#include <ctype.h>    /* toupper */

#define VALUE_COUNT 13

const int values[VALUE_COUNT] =
    { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
const char *symbols[VALUE_COUNT] =
    { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };

/* Ask for a whole number between min and max. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Write number (1-3999) as Roman numerals into out. 15 characters is
 * enough for the longest one, MMMDCCCLXXXVIII, plus the end mark. */
void to_roman(int number, char out[16])
{
    out[0] = '\0';
    for (int i = 0; i < VALUE_COUNT; i++) {
        while (number >= values[i]) {
            strcat(out, symbols[i]);
            number -= values[i];
        }
    }
}

/* Value of one Roman letter, or 0 if it is not a Roman letter. */
int letter_value(char ch)
{
    switch (ch) {
    case 'I': return 1;
    case 'V': return 5;
    case 'X': return 10;
    case 'L': return 50;
    case 'C': return 100;
    case 'D': return 500;
    case 'M': return 1000;
    default:  return 0;
    }
}

/* Roman numeral -> number. Returns 0 if the text is not a valid
 * numeral. A small letter before a bigger one is subtracted (IV = 4).
 * To be sure the text is written correctly, we convert the answer
 * back and compare it with the text (so "IIII" or "VX" are refused). */
int from_roman(const char *text)
{
    int total = 0;
    int len = (int)strlen(text);

    for (int i = 0; i < len; i++) {
        int v = letter_value(text[i]);
        if (v == 0) {
            return 0;
        }
        if (i + 1 < len && letter_value(text[i + 1]) > v) {
            total -= v;
        } else {
            total += v;
        }
    }
    if (total < 1 || total > 3999) {
        return 0;
    }
    char again[16];
    to_roman(total, again);
    return strcmp(again, text) == 0 ? total : 0;
}

int main(void)
{
    int mode = ask_whole("1 = number to Roman, 2 = Roman to number: ", 1, 2);

    if (mode == 1) {
        int number = ask_whole("Number (1-3999): ", 1, 3999);
        char roman[16];
        to_roman(number, roman);
        printf("%d = %s\n", number, roman);
    } else {
        char line[100];
        printf("Roman numeral (for example MCMXCIV): ");
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            return 1;
        }
        line[strcspn(line, "\r\n")] = '\0';
        for (int i = 0; line[i] != '\0'; i++) {
            line[i] = (char)toupper((unsigned char)line[i]);
        }
        int number = from_roman(line);
        if (number == 0) {
            printf("\"%s\" is not a correct Roman numeral from I to MMMCMXCIX.\n", line);
            return 1;
        }
        printf("%s = %d\n", line, number);
    }
    return 0;
}
