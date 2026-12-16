/* Day 5: expense tracker
 *
 * Add expenses (a short description and an amount in rupees), list them
 * and see the total. Amounts are kept in paise (whole numbers), because
 * float cannot store amounts like 0.10 exactly:  Rs 12.50 = 1250 paise.
 *
 * Shows: a struct, an array of structs, reading a decimal number with
 *        sscanf and turning it into whole paise, and a menu with switch.
 *        Nothing is saved to a file: the list starts empty each time.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strcspn, strchr */

#define MAX_EXPENSES 20
#define TEXT_SIZE 30
#define MAX_RUPEES 100000.0       /* one expense can be at most Rs 1,00,000 */

typedef struct {
    char what[TEXT_SIZE];
    long long paise;
} Expense;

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

int ask_choice(int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line("Choose: ", line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Ask for an amount like 250 or 12.50 and return it in paise. */
long long ask_amount(void)
{
    char line[100];
    double rupees;
    char extra;

    while (1) {
        read_line("Amount in rupees (for example 12.50): ", line, sizeof line);
        if (sscanf(line, "%lf %c", &rupees, &extra) == 1
            && rupees >= 0.01 && rupees <= MAX_RUPEES) {
            return (long long)(rupees * 100 + 0.5);     /* +0.5 rounds to the nearest paisa */
        }
        printf("  Please type an amount from 0.01 to %.0f.\n", MAX_RUPEES);
    }
}

/* Print paise as rupees, for example 1250 -> 12.50 */
void print_money(long long paise)
{
    printf("%lld.%02lld", paise / 100, paise % 100);
}

void add_expense(Expense list[], int *count)
{
    if (*count == MAX_EXPENSES) {
        printf("  The list is full (%d expenses).\n", MAX_EXPENSES);
        return;
    }
    char what[TEXT_SIZE];
    do {
        read_line("What was it for? ", what, sizeof what);
        if (what[0] == '\0') {
            printf("  Please type something.\n");
        }
    } while (what[0] == '\0');

    strcpy(list[*count].what, what);
    list[*count].paise = ask_amount();
    (*count)++;
    printf("  Added.\n");
}

void list_expenses(const Expense list[], int count)
{
    if (count == 0) {
        printf("  No expenses yet.\n");
        return;
    }
    long long total = 0;
    for (int i = 0; i < count; i++) {
        printf("  %2d. %-*s Rs ", i + 1, TEXT_SIZE, list[i].what);
        printf("%9lld.%02lld\n", list[i].paise / 100, list[i].paise % 100);
        total += list[i].paise;
    }
    printf("  Total (%d expense%s): Rs ", count, count == 1 ? "" : "s");
    print_money(total);
    printf("\n");
}

int main(void)
{
    Expense list[MAX_EXPENSES];
    int count = 0;

    while (1) {
        printf("\n1. Add an expense\n2. List expenses and total\n3. Quit\n");
        int choice = ask_choice(1, 3);
        if (choice == 1) {
            add_expense(list, &count);
        } else if (choice == 2) {
            list_expenses(list, count);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
