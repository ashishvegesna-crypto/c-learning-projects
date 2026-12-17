/* Day 6: four patterns with nested loops
 *
 * The outer loop counts the rows. The inner loops print the spaces and
 * then the symbols of one row. The trick is to write down how many
 * spaces and symbols row number r needs:
 *   pyramid: size - r spaces, then 2 * r - 1 stars
 *
 * Shows: nested for loops, a helper function for repeating a character,
 *        and a switch menu.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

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

void repeat(char symbol, int times)
{
    for (int i = 0; i < times; i++) {
        printf("%c", symbol);
    }
}

void pyramid_row(int size, int r)
{
    repeat(' ', size - r);
    repeat('*', 2 * r - 1);
    printf("\n");
}

void diamond(int size)
{
    for (int r = 1; r <= size; r++) {
        pyramid_row(size, r);
    }
    for (int r = size - 1; r >= 1; r--) {
        pyramid_row(size, r);
    }
}

void hollow_square(int size)
{
    for (int r = 1; r <= size; r++) {
        for (int c = 1; c <= size; c++) {
            int edge = r == 1 || r == size || c == 1 || c == size;
            printf("%s", edge ? "* " : "  ");
        }
        printf("\n");
    }
}

/* Floyd's triangle: 1, then 2 3, then 4 5 6 and so on. */
void floyd(int size)
{
    int number = 1;
    for (int r = 1; r <= size; r++) {
        for (int c = 1; c <= r; c++) {
            printf("%4d", number);
            number++;
        }
        printf("\n");
    }
}

/* Row r counts up to r and back down: 1, 121, 12321... */
void number_pyramid(int size)
{
    for (int r = 1; r <= size; r++) {
        repeat(' ', size - r);
        for (int n = 1; n <= r; n++) {
            printf("%d", n);
        }
        for (int n = r - 1; n >= 1; n--) {
            printf("%d", n);
        }
        printf("\n");
    }
}

int main(void)
{
    printf("1. Diamond\n2. Hollow square\n3. Floyd's triangle\n4. Number pyramid\n");
    int choice = ask_whole("Choose 1 to 4: ", 1, 4);
    int size = ask_whole("Size (1-9): ", 1, 9);

    printf("\n");
    switch (choice) {
    case 1: diamond(size); break;
    case 2: hollow_square(size); break;
    case 3: floyd(size); break;
    default: number_pyramid(size); break;
    }
    return 0;
}
