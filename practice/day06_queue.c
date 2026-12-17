/* Day 6: a circular queue
 *
 * A queue is like a line at a shop: first in, first out. The numbers
 * are kept in an array. When the end of the array is reached, the
 * queue wraps around to the start with %, so freed places are reused.
 * (day05_stack.c is the opposite: last in, first out.)
 *
 * Shows: wrapping an index with %, and a struct passed by pointer.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define QUEUE_SIZE 5

typedef struct {
    int items[QUEUE_SIZE];
    int front;                /* index of the first item in the line */
    int count;                /* how many items are waiting */
} Queue;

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

/* Join the back of the line. Returns 0 if the queue is full. */
int enqueue(Queue *q, int value)
{
    if (q->count == QUEUE_SIZE) {
        return 0;
    }
    int back = (q->front + q->count) % QUEUE_SIZE;
    q->items[back] = value;
    q->count++;
    return 1;
}

/* Leave from the front of the line. Returns 0 if the queue is empty. */
int dequeue(Queue *q, int *value)
{
    if (q->count == 0) {
        return 0;
    }
    *value = q->items[q->front];
    q->front = (q->front + 1) % QUEUE_SIZE;
    q->count--;
    return 1;
}

void show(const Queue *q)
{
    printf("  Front to back:");
    for (int i = 0; i < q->count; i++) {
        int index = (q->front + i) % QUEUE_SIZE;
        printf(" %d[%d]", q->items[index], index);
    }
    printf("%s\n", q->count == 0 ? " (empty)" : "   (array index in brackets)");
}

int main(void)
{
    Queue queue;
    queue.front = 0;
    queue.count = 0;

    while (1) {
        printf("\n1. Add to the queue\n2. Serve the next one\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 1) {
            int value = ask_whole("Token number (1 to 999): ", 1, 999);
            if (!enqueue(&queue, value)) {
                printf("  The queue is full (%d places).\n", QUEUE_SIZE);
            }
        } else if (choice == 2) {
            int value;
            if (dequeue(&queue, &value)) {
                printf("  Serving token %d.\n", value);
            } else {
                printf("  Nobody is waiting.\n");
            }
        } else {
            printf("Goodbye!\n");
            return 0;
        }
        show(&queue);
    }
}
