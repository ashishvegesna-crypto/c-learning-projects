/* Day 5: a stack built on an array
 *
 * A stack is like a pile of plates: the last one you put on (push) is
 * the first one you take off (pop). The numbers are kept in an array,
 * and a variable called top says how many are in use.
 *
 * Shows: a struct holding an array and a count, passing a pointer to
 *        the struct, and checking for "full" and "empty" before using it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define STACK_SIZE 8

typedef struct {
    int items[STACK_SIZE];
    int top;                  /* how many items are on the stack */
} Stack;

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

/* Returns 1 if the number was added, 0 if the stack is full. */
int push(Stack *s, int value)
{
    if (s->top == STACK_SIZE) {
        return 0;
    }
    s->items[s->top] = value;
    s->top++;
    return 1;
}

/* Returns 1 and stores the number in *value, or 0 if the stack is empty. */
int pop(Stack *s, int *value)
{
    if (s->top == 0) {
        return 0;
    }
    s->top--;
    *value = s->items[s->top];
    return 1;
}

void show(const Stack *s)
{
    if (s->top == 0) {
        printf("  The stack is empty.\n");
        return;
    }
    printf("  Stack (%d of %d used), top first:\n", s->top, STACK_SIZE);
    for (int i = s->top - 1; i >= 0; i--) {
        printf("    | %6d |%s\n", s->items[i], i == s->top - 1 ? "  <- top" : "");
    }
    printf("    +--------+\n");
}

int main(void)
{
    Stack stack;
    stack.top = 0;

    while (1) {
        printf("\n1. Push a number\n2. Pop a number\n3. Show the stack\n4. Quit\n");
        int choice = ask_whole("Choose 1 to 4: ", 1, 4);

        if (choice == 1) {
            int value = ask_whole("Number to push (-99999 to 99999): ", -99999, 99999);
            if (push(&stack, value)) {
                printf("  Pushed %d.\n", value);
            } else {
                printf("  The stack is full (%d items). Pop something first.\n", STACK_SIZE);
            }
        } else if (choice == 2) {
            int value;
            if (pop(&stack, &value)) {
                printf("  Popped %d.\n", value);
            } else {
                printf("  The stack is empty: nothing to pop.\n");
            }
        } else if (choice == 3) {
            show(&stack);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
