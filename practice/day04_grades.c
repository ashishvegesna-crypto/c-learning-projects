/* Day 4: marks in several subjects, stored in an array
 *
 * Ask for the number of subjects, then the name and marks of each one.
 * Show a table with a letter grade for every subject, then the average,
 * the highest mark and the lowest mark.
 *
 * Shows: arrays (one for the names, one for the marks), a loop that
 *        finds the biggest and smallest value, and a helper function.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strcspn */

#define MAX_SUBJECTS 10
#define NAME_SIZE 20

/* Ask for a decimal number between min and max. Asks again if the
 * input is not a number, has extra text, or is out of range.      */
double ask_number(const char *question, double min, double max)
{
    char line[100];
    double value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

/* Ask for some text (a subject name). An empty answer is not allowed. */
void ask_name(const char *question, char *name, int size)
{
    while (1) {
        printf("%s", question);
        if (fgets(name, size, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (strchr(name, '\n') == NULL) {
            /* The line was too long for the array: throw the rest away. */
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
        }
        name[strcspn(name, "\r\n")] = '\0';     /* cut off the newline */
        if (name[0] != '\0') {
            return;
        }
        printf("  Please type a name.\n");
    }
}

/* These grade limits are only an example: every college has its own. */
char grade_for(double marks)
{
    if (marks >= 90) return 'A';
    if (marks >= 75) return 'B';
    if (marks >= 60) return 'C';
    if (marks >= 40) return 'D';
    return 'F';
}

/* Ask for a whole number between min and max (same idea as above). */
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

int main(void)
{
    char names[MAX_SUBJECTS][NAME_SIZE];   /* a 2D array: one name per row */
    double marks[MAX_SUBJECTS];

    int count = ask_whole("How many subjects (1-10): ", 1, MAX_SUBJECTS);

    for (int i = 0; i < count; i++) {
        char question[40];
        snprintf(question, sizeof question, "Name of subject %d: ", i + 1);
        ask_name(question, names[i], NAME_SIZE);

        snprintf(question, sizeof question, "Marks in %.12s (0-100): ", names[i]);
        marks[i] = ask_number(question, 0, 100);
    }

    /* One pass over the array: add everything up and remember the
     * position (index) of the highest and the lowest mark.        */
    double total = 0;
    int best = 0;
    int worst = 0;
    for (int i = 0; i < count; i++) {
        total += marks[i];
        if (marks[i] > marks[best])  best = i;
        if (marks[i] < marks[worst]) worst = i;
    }
    double average = total / count;

    printf("\n%-20s %7s  Grade\n", "Subject", "Marks");
    for (int i = 0; i < count; i++) {
        printf("%-20s %7.1f  %c\n", names[i], marks[i], grade_for(marks[i]));
    }

    printf("\nAverage: %.2f  (grade %c)\n", average, grade_for(average));
    printf("Highest: %.1f in %s\n", marks[best], names[best]);
    printf("Lowest:  %.1f in %s\n", marks[worst], names[worst]);
    printf("(Example limits: A 90+, B 75+, C 60+, D 40+)\n");
    return 0;
}
