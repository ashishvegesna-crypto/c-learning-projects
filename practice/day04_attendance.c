/* Day 4: attendance percentage and classes needed to reach 75%
 *
 * Many colleges need 75% attendance. This program shows:
 *   - your attendance percentage, and
 *   - if you are below 75%, how many classes in a row you must attend,
 *   - if you are above 75%, how many classes you can still miss.
 *
 * The maths uses whole numbers only, so there are no rounding errors.
 * Attending x more classes gives (attended + x) / (held + x) >= 75/100,
 * which is the same as 4 * (attended + x) >= 3 * (held + x),
 * so  x >= 3 * held - 4 * attended.
 * Missing s more classes needs 4 * attended >= 3 * (held + s),
 * so  s <= (4 * attended - 3 * held) / 3  (whole-number division).
 *
 * Shows: int arithmetic, if / else, and a function that asks again
 *        on bad input.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define REQUIRED 75   /* the percentage needed (an example, check your college) */

/* Ask for a whole number between min and max. Asks again on bad input. */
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
    int held = ask_whole("Classes held so far (1-1000): ", 1, 1000);
    int attended = ask_whole("Classes you attended: ", 0, held);

    double percent = attended * 100.0 / held;
    printf("\nAttendance: %d of %d classes = %.2f%%\n", attended, held, percent);

    if (attended * 100 >= REQUIRED * held) {
        int can_miss = (4 * attended - 3 * held) / 3;
        printf("You are at or above %d%%.\n", REQUIRED);
        printf("You can still miss %d more class%s and stay at %d%% or more.\n",
               can_miss, can_miss == 1 ? "" : "es", REQUIRED);
    } else {
        int needed = 3 * held - 4 * attended;
        printf("You are below %d%%.\n", REQUIRED);
        printf("Attend the next %d class%s in a row to reach %d%%.\n",
               needed, needed == 1 ? "" : "es", REQUIRED);
        printf("Check: %d of %d = %.2f%%\n", attended + needed, held + needed,
               (attended + needed) * 100.0 / (held + needed));
    }
    return 0;
}
