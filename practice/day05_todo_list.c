/* Day 5: to-do list
 *
 * Add tasks, list them, and mark them done. The tasks live in memory
 * only, so the list starts empty each time the program runs.
 *
 * Shows: a struct with a flag (done = 0 or 1), an array of structs,
 *        converting a task number typed by the user (1, 2, 3...) into
 *        an array index (0, 1, 2...), and a menu with switch.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strcspn, strchr */

#define MAX_TASKS 15
#define TEXT_SIZE 40

typedef struct {
    char text[TEXT_SIZE];
    int done;                 /* 1 = finished, 0 = still to do */
} Task;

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

void add_task(Task list[], int *count)
{
    if (*count == MAX_TASKS) {
        printf("  The list is full (%d tasks). Finish some first!\n", MAX_TASKS);
        return;
    }
    char text[TEXT_SIZE];
    do {
        read_line("New task: ", text, sizeof text);
        if (text[0] == '\0') {
            printf("  Please type something.\n");
        }
    } while (text[0] == '\0');

    strcpy(list[*count].text, text);
    list[*count].done = 0;
    (*count)++;
    printf("  Added task %d.\n", *count);
}

/* Returns how many tasks are still to do. */
int list_tasks(const Task list[], int count)
{
    int todo = 0;
    if (count == 0) {
        printf("  No tasks yet.\n");
        return 0;
    }
    for (int i = 0; i < count; i++) {
        printf("  %2d. [%c] %s\n", i + 1, list[i].done ? 'x' : ' ', list[i].text);
        if (!list[i].done) {
            todo++;
        }
    }
    printf("  %d of %d still to do.\n", todo, count);
    return todo;
}

void complete_task(Task list[], int count)
{
    if (count == 0) {
        printf("  No tasks yet.\n");
        return;
    }
    list_tasks(list, count);
    int number = ask_whole("Which task is done? ", 1, count);
    Task *t = &list[number - 1];          /* number 1 is index 0 */
    if (t->done) {
        printf("  Task %d was already done.\n", number);
    } else {
        t->done = 1;
        printf("  Well done! Task %d is complete.\n", number);
    }
}

int main(void)
{
    Task list[MAX_TASKS];
    int count = 0;

    while (1) {
        printf("\n1. Add a task\n2. List tasks\n3. Mark a task as done\n4. Quit\n");
        int choice = ask_whole("Choose 1 to 4: ", 1, 4);
        if (choice == 1) {
            add_task(list, &count);
        } else if (choice == 2) {
            list_tasks(list, count);
        } else if (choice == 3) {
            complete_task(list, count);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
