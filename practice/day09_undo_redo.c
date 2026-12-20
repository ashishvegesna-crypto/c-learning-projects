/* Day 9: a tiny line editor with undo and redo, using two stacks
 *
 * Every change you make (add, insert, change or delete a line) is saved
 * as an "action" that remembers enough to take it back: which line, the
 * text before and the text after.
 *
 *   undo: pop the newest action off the undo stack, reverse it, and push
 *         it onto the redo stack.
 *   redo: pop it off the redo stack, do it again, and push it back onto
 *         the undo stack.
 *   A new change empties the redo stack, because the things you undid
 *   no longer fit after it.
 *
 * day05_stack.c built a stack on an array of fixed size. These stacks
 * are linked lists instead (each node points to the one below it), so
 * they can grow as long as there is memory, and push and pop only touch
 * the top.
 *
 * Shows: a stack as a linked list, a struct that describes a change, an
 *        enum for the kind of change, freeing a whole stack, and reading
 *        commands such as "c 2 new text" with sscanf and %n.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free */
#include <string.h>   /* strchr, strcspn, strcpy, memmove */

#define MAX_LINES 20
#define LINE_SIZE 61   /* up to 60 characters in a line */

typedef enum { ADD, DELETE, CHANGE } Kind;

typedef struct Action {
    Kind kind;
    int line;                     /* counting from 0 */
    char before[LINE_SIZE];       /* the text that was there (DELETE, CHANGE) */
    char after[LINE_SIZE];        /* the text put there (ADD, CHANGE) */
    struct Action *below;         /* the next action down the stack */
} Action;

typedef struct {
    char text[MAX_LINES][LINE_SIZE];
    int count;
    Action *undo_top;             /* NULL when the stack is empty */
    Action *redo_top;
} Editor;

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

void push(Action **top, Action *a)
{
    a->below = *top;
    *top = a;
}

Action *pop(Action **top)
{
    Action *a = *top;
    if (a != NULL) {
        *top = a->below;
    }
    return a;
}

void free_stack(Action **top)
{
    while (*top != NULL) {
        free(pop(top));
    }
}

int stack_size(const Action *top)
{
    int n = 0;
    for (; top != NULL; top = top->below) {
        n++;
    }
    return n;
}

/* Put text in as line number at, moving the lines below it down. */
void insert_text(Editor *e, int at, const char *text)
{
    memmove(e->text[at + 1], e->text[at], (size_t)(e->count - at) * LINE_SIZE);
    strcpy(e->text[at], text);
    e->count++;
}

/* Take line number at out, moving the lines below it up. */
void remove_text(Editor *e, int at)
{
    memmove(e->text[at], e->text[at + 1], (size_t)(e->count - at - 1) * LINE_SIZE);
    e->count--;
}

/* Do an action (forwards = 1) or take it back (forwards = 0). */
void apply(Editor *e, const Action *a, int forwards)
{
    if (a->kind == CHANGE) {
        strcpy(e->text[a->line], forwards ? a->after : a->before);
    } else if ((a->kind == ADD) == forwards) {
        /* doing an ADD, or undoing a DELETE: the line comes back */
        insert_text(e, a->line, a->kind == ADD ? a->after : a->before);
    } else {
        remove_text(e, a->line);
    }
}

const char *describe(const Action *a)
{
    static char text[LINE_SIZE + 40];
    switch (a->kind) {
    case ADD:
        snprintf(text, sizeof text, "add line %d \"%s\"", a->line + 1, a->after);
        break;
    case DELETE:
        snprintf(text, sizeof text, "delete line %d \"%s\"", a->line + 1, a->before);
        break;
    default:
        snprintf(text, sizeof text, "change line %d to \"%s\"", a->line + 1, a->after);
        break;
    }
    return text;
}

/* Make a new action, do it, and put it on the undo stack. */
void do_new(Editor *e, Kind kind, int line, const char *before, const char *after)
{
    Action *a = malloc(sizeof *a);
    if (a == NULL) {
        printf("  Out of memory: the change was not made.\n");
        return;
    }
    a->kind = kind;
    a->line = line;
    snprintf(a->before, LINE_SIZE, "%s", before);
    snprintf(a->after, LINE_SIZE, "%s", after);
    apply(e, a, 1);
    push(&e->undo_top, a);
    free_stack(&e->redo_top);     /* a new change: nothing to redo any more */
    printf("  Done: %s\n", describe(a));
}

void print_text(const Editor *e)
{
    if (e->count == 0) {
        printf("  (no lines yet)\n");
    }
    for (int i = 0; i < e->count; i++) {
        printf("  %2d | %s\n", i + 1, e->text[i]);
    }
    printf("  %d line%s, %d change%s to undo, %d to redo\n", e->count, e->count == 1 ? "" : "s",
           stack_size(e->undo_top), stack_size(e->undo_top) == 1 ? "" : "s",
           stack_size(e->redo_top));
}

void print_help(void)
{
    printf("Commands:\n"
           "  a text      add a line at the end\n"
           "  i 2 text    insert a line so it becomes line 2\n"
           "  c 2 text    change line 2\n"
           "  d 2         delete line 2\n"
           "  u           undo the last change\n"
           "  r           redo what was undone\n"
           "  h           show the undo stack, newest first\n"
           "  p           print the lines\n"
           "  ?           this help\n"
           "  q           quit\n");
}

/* Read a line number (1 to max) and the text after it. Returns the
 * number counting from 0, or -1 if the command is not right. */
int read_number_and_text(const char *args, int max, const char **text)
{
    int number, used = 0;
    if (sscanf(args, "%d%n", &number, &used) != 1 || number < 1 || number > max) {
        return -1;
    }
    *text = args + used;
    while (**text == ' ') {
        (*text)++;
    }
    return number - 1;
}

int main(void)
{
    static Editor e;              /* static: every line starts empty and stacks NULL */
    char line[100];

    printf("A tiny line editor with undo and redo (up to %d lines of %d characters)\n",
           MAX_LINES, LINE_SIZE - 1);
    print_help();
    while (1) {
        read_line("\n> ", line, sizeof line);
        char command = line[0];
        if (command != '\0' && line[1] != '\0' && line[1] != ' ') {
            command = '!';                /* a word such as "apple" is not a command */
        }
        const char *args = line[0] != '\0' ? line + 1 : line;
        while (*args == ' ') {
            args++;
        }
        const char *text;
        int n;

        if (command == 'q') {
            break;
        } else if (command == 'a' || command == 'i') {
            if (e.count == MAX_LINES) {
                printf("  The editor is full (%d lines).\n", MAX_LINES);
                continue;
            }
            if (command == 'a') {
                n = e.count;
                text = args;
            } else {
                n = read_number_and_text(args, e.count + 1, &text);
                if (n < 0) {
                    printf("  Type i, a line number from 1 to %d, and the text.\n", e.count + 1);
                    continue;
                }
            }
            if ((int)strlen(text) >= LINE_SIZE) {
                printf("  A line can have up to %d characters.\n", LINE_SIZE - 1);
                continue;
            }
            do_new(&e, ADD, n, "", text);
        } else if (command == 'c' || command == 'd') {
            n = read_number_and_text(args, e.count, &text);
            if (n < 0) {
                if (e.count == 0) {
                    printf("  There are no lines yet.\n");
                } else {
                    printf("  Type %c and a line number from 1 to %d%s.\n", command, e.count,
                           command == 'c' ? ", then the new text" : "");
                }
                continue;
            }
            if (command == 'd' && *text != '\0') {
                printf("  Type only d and the line number.\n");
                continue;
            }
            if ((int)strlen(text) >= LINE_SIZE) {
                printf("  A line can have up to %d characters.\n", LINE_SIZE - 1);
                continue;
            }
            if (command == 'c' && strcmp(text, e.text[n]) == 0) {
                printf("  Line %d already says that.\n", n + 1);
                continue;
            }
            do_new(&e, command == 'c' ? CHANGE : DELETE, n, e.text[n], text);
        } else if (command == 'u' || command == 'r') {
            Action **from = command == 'u' ? &e.undo_top : &e.redo_top;
            Action **to = command == 'u' ? &e.redo_top : &e.undo_top;
            Action *a = pop(from);
            if (a == NULL) {
                printf("  Nothing to %s.\n", command == 'u' ? "undo" : "redo");
                continue;
            }
            apply(&e, a, command == 'r');    /* undo runs it backwards */
            printf("  %s: %s\n", command == 'u' ? "Undone" : "Redone", describe(a));
            push(to, a);
        } else if (command == 'h') {
            if (e.undo_top == NULL) {
                printf("  The undo stack is empty.\n");
            }
            for (const Action *a = e.undo_top; a != NULL; a = a->below) {
                printf("  %s\n", describe(a));
            }
        } else if (command == 'p') {
            print_text(&e);
        } else if (command == '?') {
            print_help();
        } else {
            printf("  Unknown command. Type ? for help.\n");
        }
    }
    free_stack(&e.undo_top);
    free_stack(&e.redo_top);
    printf("Bye!\n");
    return 0;
}
