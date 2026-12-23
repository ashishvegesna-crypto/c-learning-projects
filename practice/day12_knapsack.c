/* Day 12: packing a bag with the 0/1 knapsack problem
 *
 * Going home from the hostel, the bag can take only so many kilograms.
 * Every thing has a weight and a value (how much you need it, as points
 * from 1 to 10). Which things give the most points without going over
 * the limit? Each thing is taken whole or left behind (that is the
 * "0/1"), so you cannot take half a laptop.
 *
 * Trying every choice means 2^n sets of things: 4096 for 12 things, but
 * about a million for 20 and a billion for 30. Dynamic programming is
 * much faster. Weights are kept in whole units of 100 g, and
 *     best[i][w] = the most points from the first i things
 *                  in a bag that can hold w units.
 * For thing i (weight wt, value v) there are only two choices:
 *     leave it:  best[i-1][w]
 *     take it:   best[i-1][w - wt] + v      (only if wt <= w)
 * and best[i][w] is the bigger one. Row i only needs row i - 1, so the
 * rows are filled from the top, n x limit boxes in all. Walking back
 * from the last box shows which things were taken: if best[i][w] is
 * not the same as best[i-1][w], thing i was taken.
 *
 * The answer is checked against trying every set with a bit mask (as in
 * day10_subsets.c), and against a single row filled from the right,
 * which needs far less memory. It is also compared with a greedy choice
 * (take the things with the most points per kilogram first), which is
 * quick but can miss the best answer.
 *
 * The values are only examples: change them to fit your own bag.
 *
 * Shows: a 2D table filled from small parts to big ones, walking back
 *        through the table, an array of structs, bit masks, qsort with
 *        a compare function, and sscanf to read a line.
 */

#include <stdio.h>
#include <stdlib.h>   /* qsort, exit */
#include <string.h>   /* strlen, strchr, strcspn */

#define MAX_THINGS 20
#define MAX_LIMIT 200   /* 20 kg in units of 100 g */
#define NAME_SIZE 21

typedef struct {
    char name[NAME_SIZE];
    int weight;   /* in units of 100 g, so 15 is 1.5 kg */
    int value;    /* points from 1 to 10 */
} Thing;

typedef struct {
    Thing thing[MAX_THINGS];
    int count;
} Bag;

/* Read one line. Stops the program if the input has ended. */
void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

void add_thing(Bag *bag, const char *name, int weight, int value)
{
    Thing *t = &bag->thing[bag->count++];
    snprintf(t->name, sizeof t->name, "%s", name);
    t->weight = weight;
    t->value = value;
}

void list_things(const Bag *bag)
{
    printf("\n   #  %-20s %7s %7s\n", "Thing", "Weight", "Points");
    for (int i = 0; i < bag->count; i++) {
        const Thing *t = &bag->thing[i];
        printf("  %2d  %-20s %3d.%d kg %5d\n", i + 1, t->name,
               t->weight / 10, t->weight % 10, t->value);
    }
}

/* Fill the table and mark the things taken in take[]. Returns the
 * points. The table is static so it does not need room on the stack. */
int knapsack(const Bag *bag, int limit, int take[])
{
    static int best[MAX_THINGS + 1][MAX_LIMIT + 1];
    int n = bag->count;

    for (int w = 0; w <= limit; w++) {
        best[0][w] = 0;            /* no things, no points */
    }
    for (int i = 1; i <= n; i++) {
        const Thing *t = &bag->thing[i - 1];
        for (int w = 0; w <= limit; w++) {
            best[i][w] = best[i - 1][w];                      /* leave it */
            if (t->weight <= w && best[i - 1][w - t->weight] + t->value > best[i][w]) {
                best[i][w] = best[i - 1][w - t->weight] + t->value;   /* take it */
            }
        }
    }

    /* Walk back to find what was taken. */
    int w = limit;
    for (int i = n; i >= 1; i--) {
        take[i - 1] = best[i][w] != best[i - 1][w];
        if (take[i - 1]) {
            w -= bag->thing[i - 1].weight;
        }
    }
    return best[n][limit];
}

/* The same answer with only one row. Going from the right means
 * best[w - weight] still holds the value from the row before. */
int knapsack_one_row(const Bag *bag, int limit)
{
    int best[MAX_LIMIT + 1] = {0};
    for (int i = 0; i < bag->count; i++) {
        const Thing *t = &bag->thing[i];
        for (int w = limit; w >= t->weight; w--) {
            if (best[w - t->weight] + t->value > best[w]) {
                best[w] = best[w - t->weight] + t->value;
            }
        }
    }
    return best[limit];
}

/* Try every set of things. Returns the most points. */
int every_set(const Bag *bag, int limit, long *sets)
{
    int most = 0;
    *sets = 0;
    for (long mask = 0; mask < (1L << bag->count); mask++) {
        int weight = 0, value = 0;
        for (int i = 0; i < bag->count; i++) {
            if ((mask >> i) & 1) {
                weight += bag->thing[i].weight;
                value += bag->thing[i].value;
            }
        }
        (*sets)++;
        if (weight <= limit && value > most) {
            most = value;
        }
    }
    return most;
}

/* Most points per kilogram first: compare v1 / w1 with v2 / w2 as
 * v1 * w2 with v2 * w1, so no fractions are needed. */
int by_points_per_kg(const void *a, const void *b)
{
    const Thing *x = *(const Thing *const *)a;
    const Thing *y = *(const Thing *const *)b;
    int left = y->value * x->weight, right = x->value * y->weight;
    return (left > right) - (left < right);
}

int greedy(const Bag *bag, int limit)
{
    const Thing *order[MAX_THINGS];
    for (int i = 0; i < bag->count; i++) {
        order[i] = &bag->thing[i];
    }
    qsort(order, (size_t)bag->count, sizeof order[0], by_points_per_kg);
    int weight = 0, value = 0, column = 4;
    printf("  Greedy, most points per kg first:\n   ");
    for (int i = 0; i < bag->count; i++) {
        if (weight + order[i]->weight <= limit) {
            weight += order[i]->weight;
            value += order[i]->value;
            int width = (int)strlen(order[i]->name) + 2;
            if (column + width > 76) {
                printf("\n   ");      /* start a new line before it gets too long */
                column = 4;
            }
            printf(" %s,", order[i]->name);
            column += width;
        }
    }
    printf(" %d.%d kg, %d points.\n", weight / 10, weight % 10, value);
    return value;
}

void pack(const Bag *bag)
{
    if (bag->count == 0) {
        printf("  There is nothing to pack. Add a thing first.\n");
        return;
    }
    int kg = ask_whole("\nWhat can the bag hold, in kg (1 to 20, Enter for 10)? ", 1, 20, 10);
    int limit = kg * 10;
    int take[MAX_THINGS];

    int points = knapsack(bag, limit, take);
    int weight = 0, total = 0;
    printf("\n  Best packing for %d kg:\n", kg);
    for (int i = 0; i < bag->count; i++) {
        total += bag->thing[i].value;
        if (take[i]) {
            weight += bag->thing[i].weight;
            printf("    %-20s %3d.%d kg %3d points\n", bag->thing[i].name,
                   bag->thing[i].weight / 10, bag->thing[i].weight % 10, bag->thing[i].value);
        }
    }
    printf("  Total: %d.%d kg and %d of the %d points, using %d x %d boxes of the table.\n",
           weight / 10, weight % 10, points, total, bag->count + 1, limit + 1);

    int row = knapsack_one_row(bag, limit);
    long sets;
    int all = every_set(bag, limit, &sets);
    printf("  One row filled from the right: %d points (%s).\n", row,
           row == points ? "the same" : "DIFFERENT");
    printf("  Trying all %ld sets of things: %d points (%s).\n", sets, all,
           all == points ? "the same" : "DIFFERENT");

    int g = greedy(bag, limit);
    if (g < points) {
        printf("  Greedy misses %d point%s here.\n", points - g, points - g == 1 ? "" : "s");
    } else {
        printf("  Here greedy finds the best too, but not for every limit.\n");
    }
}

/* A small bag with the whole table drawn. All its weights are whole
 * kilograms, so only every tenth column (each whole kg) is printed. */
void small_example(void)
{
    Bag small = {.count = 0};
    add_thing(&small, "book", 40, 5);
    add_thing(&small, "shoes", 30, 4);
    add_thing(&small, "laptop", 50, 7);
    add_thing(&small, "snacks", 20, 3);
    int limit = 90;   /* 9 kg */
    list_things(&small);

    static int best[MAX_THINGS + 1][MAX_LIMIT + 1];
    for (int w = 0; w <= limit; w++) {
        best[0][w] = 0;
    }
    for (int i = 1; i <= small.count; i++) {
        const Thing *t = &small.thing[i - 1];
        for (int w = 0; w <= limit; w++) {
            best[i][w] = best[i - 1][w];
            if (t->weight <= w && best[i - 1][w - t->weight] + t->value > best[i][w]) {
                best[i][w] = best[i - 1][w - t->weight] + t->value;
            }
        }
    }
    printf("\n  best[i][w] for a bag of 9 kg:\n\n  %-15s", "     w in kg =");
    for (int w = 0; w <= limit; w += 10) {
        printf("%3d", w / 10);
    }
    printf("\n");
    for (int i = 0; i <= small.count; i++) {
        printf("  i=%d %-11s", i, i == 0 ? "(nothing)" : small.thing[i - 1].name);
        for (int w = 0; w <= limit; w += 10) {
            printf("%3d", best[i][w]);
        }
        printf("\n");
    }
    int take[MAX_THINGS];
    int points = knapsack(&small, limit, take);
    printf("\n  Bottom right: %d points, by taking", points);
    for (int i = 0; i < small.count; i++) {
        if (take[i]) {
            printf(" %s", small.thing[i].name);
        }
    }
    printf(".\n  Greedy takes the snacks (1.5 points per kg) and the laptop (1.4) first,\n"
           "  and then nothing else fits in the 2 kg that are left.\n");
    greedy(&small, limit);
}

void add_own(Bag *bag)
{
    if (bag->count == MAX_THINGS) {
        printf("  The list is full (%d things). Remove one first.\n", MAX_THINGS);
        return;
    }
    char line[100];
    while (1) {
        read_line("Name, weight in kg and points, such as \"tiffin 0.7 6\" (Enter to stop): ",
                  line, sizeof line);
        if (line[0] == '\0') {
            return;
        }
        char name[NAME_SIZE];
        double kg;
        int value;
        char extra;
        if (sscanf(line, "%20s %lf %d %c", name, &kg, &value, &extra) != 3) {
            printf("  Please type a name with no spaces, a weight and the points.\n");
            continue;
        }
        if (kg < 0.1 || kg > 20.0) {
            printf("  The weight must be from 0.1 to 20 kg.\n");
            continue;
        }
        if (value < 1 || value > 10) {
            printf("  The points must be from 1 to 10.\n");
            continue;
        }
        int weight = (int)(kg * 10 + 0.5);   /* round to 100 g */
        add_thing(bag, name, weight, value);
        printf("  Added %s, %d.%d kg, %d points.\n", name, weight / 10, weight % 10, value);
        return;
    }
}

void remove_thing(Bag *bag)
{
    if (bag->count == 0) {
        printf("  The list is empty.\n");
        return;
    }
    list_things(bag);
    int n = ask_whole("Number to remove (Enter for none): ", 0, bag->count, 0);
    if (n == 0) {
        return;
    }
    printf("  Removed %s.\n", bag->thing[n - 1].name);
    for (int i = n - 1; i < bag->count - 1; i++) {
        bag->thing[i] = bag->thing[i + 1];   /* a struct copies whole */
    }
    bag->count--;
}

int main(void)
{
    Bag bag = {.count = 0};
    add_thing(&bag, "laptop", 20, 10);
    add_thing(&bag, "charger", 3, 8);
    add_thing(&bag, "clothes", 30, 6);
    add_thing(&bag, "textbooks", 25, 7);
    add_thing(&bag, "snacks for home", 15, 5);
    add_thing(&bag, "water bottle", 8, 3);
    add_thing(&bag, "shoes", 12, 4);
    add_thing(&bag, "class notes", 5, 6);
    add_thing(&bag, "umbrella", 6, 2);
    add_thing(&bag, "gift", 10, 5);
    add_thing(&bag, "power bank", 4, 4);
    add_thing(&bag, "headphones", 3, 3);

    printf("Packing a bag: the most points without going over the weight.\n");
    printf("(The weights and points are only examples.)\n");
    while (1) {
        printf("\n1 Pack the bag\n2 List the things\n3 Add a thing\n4 Remove a thing\n"
               "5 A small example with the whole table\n0 Quit\n");
        int choice = ask_whole("Choice (Enter for 1): ", 0, 5, 1);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1: pack(&bag); break;
        case 2: list_things(&bag); break;
        case 3: add_own(&bag); break;
        case 4: remove_thing(&bag); break;
        case 5: small_example(); break;
        }
    }
    printf("Bye!\n");
    return 0;
}
