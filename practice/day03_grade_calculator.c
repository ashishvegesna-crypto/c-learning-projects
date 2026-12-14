/* Day 3: average marks and grade
 *
 * Ask for the marks (out of 100) in a few subjects, work out the
 * average and show a letter grade.
 *
 * Shows: a for loop that adds things up, double division,
 *        and an if / else if chain for the grade.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define SUBJECTS 5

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

/* These grade limits are only an example: every college has its own. */
char grade_for(double average)
{
    if (average >= 90) return 'A';
    if (average >= 75) return 'B';
    if (average >= 60) return 'C';
    if (average >= 40) return 'D';
    return 'F';
}

int main(void)
{
    double total = 0;

    for (int i = 1; i <= SUBJECTS; i++) {
        char question[40];
        snprintf(question, sizeof question, "Marks in subject %d (0-100): ", i);
        total += ask_number(question, 0, 100);
    }

    double average = total / SUBJECTS;   /* total is a double, so no cut-off */

    printf("\nTotal:   %.1f out of %d\n", total, SUBJECTS * 100);
    printf("Average: %.2f\n", average);
    printf("Grade:   %c  (example limits: A 90+, B 75+, C 60+, D 40+)\n",
           grade_for(average));
    return 0;
}
