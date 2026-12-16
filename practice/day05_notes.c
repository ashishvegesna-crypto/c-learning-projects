/* Day 5: short notes saved in a text file
 *
 * Add a short note (one line) to the file notes.txt, or read all the
 * saved notes back. The file stays on disk, so the notes are still
 * there the next time you run the program. The program creates
 * notes.txt in the folder you run it from.
 *
 * Shows: fopen with "a" (append) and "r" (read), fputs, fgets,
 *        checking that fopen worked, and fclose.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define FILE_NAME "notes.txt"
#define NOTE_SIZE 80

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

void add_note(void)
{
    char note[NOTE_SIZE];

    read_line("Note (up to 79 characters): ", note, sizeof note);
    if (note[0] == '\0') {
        printf("  Nothing typed, so nothing was saved.\n");
        return;
    }
    FILE *file = fopen(FILE_NAME, "a");
    if (file == NULL) {
        printf("  Could not open %s for writing.\n", FILE_NAME);
        return;
    }
    fputs(note, file);
    fputc('\n', file);
    fclose(file);
    printf("  Saved.\n");
}

void show_notes(void)
{
    FILE *file = fopen(FILE_NAME, "r");
    if (file == NULL) {
        printf("  No notes yet (%s does not exist).\n", FILE_NAME);
        return;
    }

    char line[NOTE_SIZE + 2];
    int count = 0;
    while (fgets(line, sizeof line, file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;                   /* skip empty lines */
        }
        count++;
        printf("  %2d. %s\n", count, line);
    }
    fclose(file);

    if (count == 0) {
        printf("  The file is empty.\n");
    }
}

int main(void)
{
    while (1) {
        printf("\n1. Add a note\n2. Show all notes\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);
        if (choice == 1) {
            add_note();
        } else if (choice == 2) {
            show_notes();
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
