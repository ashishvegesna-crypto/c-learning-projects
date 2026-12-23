/* Day 12: the cheapest network between buildings (minimum spanning tree)
 *
 * The college wants to join its 9 buildings with network cables. Some
 * pairs of buildings can be joined, each for a cost in metres of cable.
 * Every building must be reachable from every other one, through other
 * buildings if needed, with as little cable as possible. Such a set of
 * cables has no circles (a circle would have one cable too many) and is
 * called a MINIMUM SPANNING TREE. With 9 buildings it always has 8
 * cables.
 *
 * Kruskal's way: sort all the possible cables from short to long, and
 * take each one unless it joins two buildings that are already joined
 * (that would make a circle).
 *
 * "Already joined?" is answered with UNION-FIND. Every building points
 * to a parent building in parent[], and the building at the top of the
 * chain (whose parent is itself) names its group:
 * - find(x) follows the parents up to the top. On the way back it points
 *   every building it passed straight at the top ("path compression"),
 *   so the next find is quick.
 * - join(a, b) puts the top of the smaller group under the top of the
 *   bigger group ("union by size"), so chains stay short.
 * Two buildings are joined when find gives the same top for both.
 *
 * Prim's way grows one tree from building 1: again and again it takes
 * the shortest cable from a building in the tree to one outside it.
 * Both must give the same total length, and the program checks that.
 *
 * The buildings are made up and the lengths are only examples.
 *
 * Shows: an array of structs sorted with qsort, an array used as a
 *        forest of parent links, recursion, an adjacency matrix, and a
 *        menu.
 */

#include <stdio.h>
#include <stdlib.h>   /* qsort, exit */
#include <string.h>   /* strchr, strcspn */
#include <limits.h>   /* INT_MAX */

#define PLACES 9
#define MAX_CABLES (PLACES * (PLACES - 1) / 2)

const char *name[PLACES] = {
    "Admin block", "Library", "CSE block", "ECE block", "Canteen",
    "Boys hostel", "Girls hostel", "Sports hall", "Auditorium"
};

typedef struct {
    int a, b;      /* the two buildings */
    int length;    /* metres of cable */
} Cable;

/* ---------- union-find ---------- */

typedef struct {
    int parent[PLACES];
    int size[PLACES];   /* only right for the top of each group */
    int steps;          /* parent links followed, to compare */
} Groups;

void groups_start(Groups *g)
{
    for (int i = 0; i < PLACES; i++) {
        g->parent[i] = i;   /* everyone is alone at first */
        g->size[i] = 1;
    }
    g->steps = 0;
}

int find(Groups *g, int x)
{
    if (g->parent[x] == x) {
        return x;
    }
    g->steps++;
    int top = find(g, g->parent[x]);
    g->parent[x] = top;   /* path compression */
    return top;
}

/* Returns 0 if a and b were already in the same group. */
int join(Groups *g, int a, int b)
{
    int ta = find(g, a), tb = find(g, b);
    if (ta == tb) {
        return 0;
    }
    if (g->size[ta] < g->size[tb]) {
        int t = ta;
        ta = tb;
        tb = t;
    }
    g->parent[tb] = ta;          /* the smaller group goes under */
    g->size[ta] += g->size[tb];
    return 1;
}

void print_parents(const Groups *g)
{
    printf("      parent[]:");
    for (int i = 0; i < PLACES; i++) {
        printf(" %d", g->parent[i] + 1);
    }
    printf("\n");
}

/* ---------- input ---------- */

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

/* ---------- the two ways ---------- */

/* The lengths are kept in a matrix, 0 meaning "cannot be joined". */
int make_list(int cost[PLACES][PLACES], Cable list[])
{
    int count = 0;
    for (int a = 0; a < PLACES; a++) {
        for (int b = a + 1; b < PLACES; b++) {
            if (cost[a][b] != 0) {
                list[count].a = a;
                list[count].b = b;
                list[count].length = cost[a][b];
                count++;
            }
        }
    }
    return count;
}

int shortest_first(const void *x, const void *y)
{
    const Cable *p = x, *q = y;
    if (p->length != q->length) {
        return (p->length > q->length) - (p->length < q->length);
    }
    /* Same length: by building number, so the order is always the same. */
    if (p->a != q->a) {
        return p->a - q->a;
    }
    return p->b - q->b;
}

/* Returns the total length, or -1 if some building cannot be reached. */
int kruskal(int cost[PLACES][PLACES], int show)
{
    Cable list[MAX_CABLES];
    int count = make_list(cost, list);
    qsort(list, (size_t)count, sizeof list[0], shortest_first);

    Groups g;
    groups_start(&g);
    int taken = 0, total = 0;
    for (int i = 0; i < count && taken < PLACES - 1; i++) {
        Cable *c = &list[i];
        int ok = join(&g, c->a, c->b);
        if (show) {
            printf("  %3d m  %-12s - %-12s  %s\n", c->length, name[c->a], name[c->b],
                   ok ? "take it" : "skip: already joined");
            if (ok) {
                print_parents(&g);
            }
        }
        if (ok) {
            taken++;
            total += c->length;
        }
    }
    if (show) {
        printf("  %d parent links were followed by find().\n", g.steps);
    }
    return taken == PLACES - 1 ? total : -1;
}

int prim(int cost[PLACES][PLACES], int show)
{
    int in_tree[PLACES] = {0};
    int best[PLACES];    /* the shortest cable from the tree to each building */
    int from[PLACES];
    for (int i = 0; i < PLACES; i++) {
        best[i] = INT_MAX;
        from[i] = -1;
    }
    best[0] = 0;
    int total = 0;

    for (int step = 0; step < PLACES; step++) {
        int u = -1;
        for (int i = 0; i < PLACES; i++) {
            if (!in_tree[i] && best[i] != INT_MAX && (u < 0 || best[i] < best[u])) {
                u = i;
            }
        }
        if (u < 0) {
            return -1;   /* the rest cannot be reached */
        }
        in_tree[u] = 1;
        total += best[u];
        if (show) {
            if (from[u] < 0) {
                printf("  Start at %s.\n", name[u]);
            } else {
                printf("  %3d m  %-12s - %-12s\n", best[u], name[from[u]], name[u]);
            }
        }
        for (int v = 0; v < PLACES; v++) {
            if (!in_tree[v] && cost[u][v] != 0 && cost[u][v] < best[v]) {
                best[v] = cost[u][v];
                from[v] = u;
            }
        }
    }
    return total;
}

/* ---------- menu choices ---------- */

void list_places(void)
{
    for (int i = 0; i < PLACES; i++) {
        printf("  %d %-14s", i + 1, name[i]);
        if (i % 3 == 2) {
            printf("\n");
        }
    }
}

void show_cables(int cost[PLACES][PLACES])
{
    Cable list[MAX_CABLES];
    int count = make_list(cost, list);
    int sum = 0;
    printf("\n");
    for (int i = 0; i < count; i++) {
        printf("  %-12s - %-12s %4d m\n", name[list[i].a], name[list[i].b], list[i].length);
        sum += list[i].length;
    }
    printf("  %d cables could be laid, %d m in all.\n", count, sum);
}

void run_kruskal(int cost[PLACES][PLACES])
{
    printf("\nKruskal: every cable from short to long, with parent[] after each join\n"
           "(buildings are numbered 1 to %d, and a building whose parent is itself\n"
           "is the top of its group):\n\n", PLACES);
    int total = kruskal(cost, 1);
    if (total < 0) {
        printf("\n  Some buildings cannot be reached with these cables.\n");
    } else {
        printf("\n  Total: %d m of cable for %d cables.\n", total, PLACES - 1);
    }
}

void run_prim(int cost[PLACES][PLACES])
{
    printf("\nPrim: grow the tree from %s, taking the shortest cable out of it:\n\n", name[0]);
    int total = prim(cost, 1);
    int k = kruskal(cost, 0);
    if (total < 0) {
        printf("\n  Some buildings cannot be reached with these cables.\n");
    } else {
        printf("\n  Total: %d m. Kruskal gives %d m: %s.\n", total, k,
               total == k ? "the same" : "DIFFERENT");
    }
}

void change_cable(int cost[PLACES][PLACES])
{
    printf("\n");
    list_places();
    int a = ask_whole("First building (Enter for 1): ", 1, PLACES, 1) - 1;
    int b = ask_whole("Second building (Enter for 2): ", 1, PLACES, 2) - 1;
    if (a == b) {
        printf("  A cable needs two different buildings.\n");
        return;
    }
    if (cost[a][b] != 0) {
        printf("  %s - %s is %d m now.\n", name[a], name[b], cost[a][b]);
    } else {
        printf("  %s and %s cannot be joined now.\n", name[a], name[b]);
    }
    int length = ask_whole("New length in m, 0 if it cannot be laid (Enter keeps it): ",
                           0, 5000, cost[a][b]);
    cost[a][b] = cost[b][a] = length;
}

/* Why both tricks matter: join 1-2, 2-3, ... in the worst order, then
 * find every building, 1000 times over. */
void chain_demo(void)
{
    printf("\nJoining buildings one by one in a chain, then finding every building\n"
           "1000 times over:\n");
    for (int tricks = 0; tricks < 2; tricks++) {
        Groups g;
        groups_start(&g);
        for (int i = 1; i < PLACES; i++) {
            if (tricks) {
                join(&g, i - 1, i);
            } else {
                /* Without the tricks: always put the old group under the
                 * new building, so a long chain grows. */
                g.parent[find(&g, i - 1)] = i;
            }
        }
        if (!tricks) {
            g.steps = 0;
            /* Plain finds with no compression: walk up every time. */
            for (int k = 0; k < 1000; k++) {
                for (int i = 0; i < PLACES; i++) {
                    int x = i;
                    while (g.parent[x] != x) {
                        x = g.parent[x];
                        g.steps++;
                    }
                }
            }
            printf("  Plain parents, no tricks:           %6d links followed\n", g.steps);
        } else {
            g.steps = 0;
            for (int k = 0; k < 1000; k++) {
                for (int i = 0; i < PLACES; i++) {
                    find(&g, i);
                }
            }
            printf("  Union by size and path compression: %6d links followed\n", g.steps);
        }
    }
    printf("  With %d buildings it is a small gain, but for a million it is huge.\n", PLACES);
}

int main(void)
{
    int cost[PLACES][PLACES] = {{0}};
    /* 0 Admin, 1 Library, 2 CSE, 3 ECE, 4 Canteen, 5 Boys hostel,
     * 6 Girls hostel, 7 Sports hall, 8 Auditorium */
    int start[][3] = {
        {0, 1, 120}, {0, 2, 200}, {0, 8, 90}, {1, 2, 110}, {1, 3, 160},
        {2, 3, 70}, {2, 4, 150}, {3, 4, 130}, {4, 5, 180}, {4, 6, 170},
        {5, 6, 140}, {5, 7, 100}, {6, 7, 210}, {7, 8, 400}, {1, 8, 150},
        {3, 6, 260}
    };
    for (size_t i = 0; i < sizeof start / sizeof start[0]; i++) {
        cost[start[i][0]][start[i][1]] = start[i][2];
        cost[start[i][1]][start[i][0]] = start[i][2];
    }

    printf("The least cable to join %d buildings (the lengths are only examples).\n", PLACES);
    while (1) {
        printf("\n1 Show the cables that could be laid\n2 Kruskal's way with union-find\n"
               "3 Prim's way\n4 Change a cable\n5 Why union-find needs its two tricks\n0 Quit\n");
        int choice = ask_whole("Choice (Enter for 2): ", 0, 5, 2);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1: show_cables(cost); break;
        case 2: run_kruskal(cost); break;
        case 3: run_prim(cost); break;
        case 4: change_cable(cost); break;
        case 5: chain_demo(); break;
        }
    }
    printf("Bye!\n");
    return 0;
}
