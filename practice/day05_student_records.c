/* Day 5: student records
 *
 * Store up to 10 students (a name and a mark out of 100) in an array
 * of structs, then list them with the class average.
 *
 * Shows: a struct with a char array inside, an array of structs,
 *        fgets for names with spaces, and a menu loop with switch.
 *        Nothing is saved to a file: the list starts empty each time.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strcspn */

#define MAX_STUDENTS 10
#define NAME_SIZE 30

typedef struct {
    char name[NAME_SIZE];
    int mark;                 /* 0 to 100 */
} Student;

/* Ask for a whole number between min and max, again and again until it is valid. */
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

/* Read a name (spaces allowed). It must not be empty. */
void ask_name(char *name, int size)
{
    while (1) {
        printf("Name: ");
        if (fgets(name, size, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (strchr(name, '\n') == NULL) {
            /* The name was too long: throw away the rest of the line. */
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
        name[strcspn(name, "\n")] = '\0';        /* remove the newline */
        if (name[0] != '\0') {
            return;
        }
        printf("  The name cannot be empty.\n");
    }
}

/* Add one student to the end of the list. count is a pointer so that
 * this function can change the caller's count. */
void add_student(Student list[], int *count)
{
    if (*count == MAX_STUDENTS) {
        printf("  The list is full (%d students).\n", MAX_STUDENTS);
        return;
    }
    Student *s = &list[*count];
    ask_name(s->name, NAME_SIZE);
    s->mark = ask_whole("Mark (0 to 100): ", 0, 100);
    (*count)++;
    printf("  Added %s.\n", s->name);
}

void list_students(const Student list[], int count)
{
    if (count == 0) {
        printf("  No students yet.\n");
        return;
    }
    int total = 0;
    printf("\n  No.  %-*s  Mark\n", NAME_SIZE - 1, "Name");
    for (int i = 0; i < count; i++) {
        printf("  %2d   %-*s  %4d\n", i + 1, NAME_SIZE - 1, list[i].name, list[i].mark);
        total += list[i].mark;
    }
    printf("  %d student%s, average mark %.1f\n", count, count == 1 ? "" : "s",
           (double)total / count);
}

int main(void)
{
    Student list[MAX_STUDENTS];
    int count = 0;

    while (1) {
        printf("\n1. Add a student\n2. List students\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);
        if (choice == 1) {
            add_student(list, &count);
        } else if (choice == 2) {
            list_students(list, count);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
