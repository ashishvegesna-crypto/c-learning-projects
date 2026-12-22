/* Day 11: shortest roads between towns with Dijkstra's algorithm
 *
 * A map of towns and roads is a GRAPH: the towns are the points and each
 * road joins two of them with a length. Here it is kept as an adjacency
 * matrix, a 2D array where road[a][b] is the length of the road from
 * town a to town b, and 0 means there is no road.
 *
 * Dijkstra's algorithm finds the shortest way from one town to all the
 * others:
 *
 * - Every town starts with a distance of "infinity", except the start,
 *   which is 0.
 * - Pick the town with the smallest distance that is not finished yet,
 *   and mark it finished: no shorter way to it can exist, because every
 *   other way would pass through a town that is already further away.
 * - For each road out of that town, see if going through it gives a
 *   neighbour a shorter distance. If so, write down the new distance and
 *   remember that the neighbour is reached from this town.
 * - Repeat until every town that can be reached is finished.
 *
 * Following the "reached from" towns back from the end gives the way.
 * This only works because road lengths are never negative.
 *
 * The program also works out every pair at once with Floyd-Warshall
 * (three nested loops: can the way from a to b get shorter by going
 * through town k?) and checks that both give the same distances.
 *
 * The towns are real, but the road lengths are only examples.
 *
 * Shows: a 2D array as a graph, arrays of flags and distances, following
 *        a chain of indexes backwards with recursion, and a menu.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */
#include <limits.h>   /* INT_MAX */

#define TOWNS 8
#define INF INT_MAX   /* "no way found yet" */

const char *name[TOWNS] = {
    "Amaravati", "Vijayawada", "Guntur", "Tenali",
    "Mangalagiri", "Eluru", "Machilipatnam", "Ongole"
};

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

void add_road(int road[TOWNS][TOWNS], int a, int b, int length)
{
    road[a][b] = length;
    road[b][a] = length;      /* every road goes both ways */
}

void list_towns(void)
{
    for (int i = 0; i < TOWNS; i++) {
        printf("  %d %-14s", i + 1, name[i]);
        if (i % 4 == 3) {
            printf("\n");
        }
    }
}

void show_roads(int road[TOWNS][TOWNS])
{
    int count = 0;
    printf("\n");
    for (int a = 0; a < TOWNS; a++) {
        for (int b = a + 1; b < TOWNS; b++) {
            if (road[a][b] != 0) {
                printf("  %-14s - %-14s %3d km\n", name[a], name[b], road[a][b]);
                count++;
            }
        }
    }
    printf("  %d roads.\n", count);
}

/* Dijkstra from start. Fills dist[] and from[] (-1 for the start or a
 * town that cannot be reached). Prints every step if show is 1. */
void dijkstra(int road[TOWNS][TOWNS], int start, int dist[], int from[], int show)
{
    int done[TOWNS] = {0};
    for (int i = 0; i < TOWNS; i++) {
        dist[i] = INF;
        from[i] = -1;
    }
    dist[start] = 0;

    for (int step = 0; step < TOWNS; step++) {
        /* The closest town that is not finished. */
        int u = -1;
        for (int i = 0; i < TOWNS; i++) {
            if (!done[i] && dist[i] != INF && (u < 0 || dist[i] < dist[u])) {
                u = i;
            }
        }
        if (u < 0) {
            break;            /* the rest cannot be reached */
        }
        done[u] = 1;
        if (show) {
            printf("  Finished %s at %d km.", name[u], dist[u]);
        }
        int changed = 0;
        for (int v = 0; v < TOWNS; v++) {
            if (road[u][v] != 0 && !done[v] && dist[u] + road[u][v] < dist[v]) {
                if (show) {
                    printf("%s %s ", changed ? "," : " Now", name[v]);
                    if (dist[v] == INF) {
                        printf("%d", dist[u] + road[u][v]);
                    } else {
                        printf("%d (was %d)", dist[u] + road[u][v], dist[v]);
                    }
                }
                dist[v] = dist[u] + road[u][v];
                from[v] = u;
                changed = 1;
            }
        }
        if (show) {
            printf("%s\n", changed ? "." : "");
        }
    }
}

/* Print the way to town t by going back through from[] first. */
void print_way(const int from[], int t)
{
    if (from[t] >= 0) {
        print_way(from, from[t]);
        printf(" -> ");
    }
    printf("%s", name[t]);
}

/* All pairs with Floyd-Warshall. */
void floyd(int road[TOWNS][TOWNS], int d[TOWNS][TOWNS])
{
    for (int a = 0; a < TOWNS; a++) {
        for (int b = 0; b < TOWNS; b++) {
            if (a == b) {
                d[a][b] = 0;
            } else {
                d[a][b] = road[a][b] != 0 ? road[a][b] : INF;
            }
        }
    }
    for (int k = 0; k < TOWNS; k++) {
        for (int a = 0; a < TOWNS; a++) {
            for (int b = 0; b < TOWNS; b++) {
                if (d[a][k] != INF && d[k][b] != INF && d[a][k] + d[k][b] < d[a][b]) {
                    d[a][b] = d[a][k] + d[k][b];
                }
            }
        }
    }
}

void shortest_way(int road[TOWNS][TOWNS])
{
    printf("\n");
    list_towns();
    int a = ask_whole("From town (Enter for 1): ", 1, TOWNS, 1) - 1;
    int b = ask_whole("To town (Enter for 8): ", 1, TOWNS, TOWNS) - 1;
    if (a == b) {
        printf("  You are already in %s: 0 km.\n", name[a]);
        return;
    }
    int dist[TOWNS], from[TOWNS];
    printf("\n");
    dijkstra(road, a, dist, from, 1);
    if (dist[b] == INF) {
        printf("\n  There is no way from %s to %s with the roads that are open.\n",
               name[a], name[b]);
        return;
    }
    printf("\n  Shortest way, %d km:\n  ", dist[b]);
    print_way(from, b);
    printf("\n");
}

void all_pairs(int road[TOWNS][TOWNS])
{
    int d[TOWNS][TOWNS];
    floyd(road, d);
    printf("\nShortest distances in km (Floyd-Warshall), - means no way:\n\n      ");
    for (int b = 0; b < TOWNS; b++) {
        printf("%6.5s", name[b]);
    }
    printf("\n");
    for (int a = 0; a < TOWNS; a++) {
        printf("%6.5s", name[a]);
        for (int b = 0; b < TOWNS; b++) {
            if (d[a][b] == INF) {
                printf("%6s", "-");
            } else {
                printf("%6d", d[a][b]);
            }
        }
        printf("\n");
    }

    /* Dijkstra from every town must agree. */
    int differ = 0;
    for (int a = 0; a < TOWNS; a++) {
        int dist[TOWNS], from[TOWNS];
        dijkstra(road, a, dist, from, 0);
        for (int b = 0; b < TOWNS; b++) {
            if (dist[b] != d[a][b]) {
                differ++;
            }
        }
    }
    if (differ == 0) {
        printf("\nDijkstra from each of the %d towns gives the same %d distances.\n",
               TOWNS, TOWNS * TOWNS);
    } else {
        printf("\n%d distances DIFFER between Dijkstra and Floyd-Warshall.\n", differ);
    }
}

/* Close a road, open it again with a new length, or build a new one. */
void change_road(int road[TOWNS][TOWNS])
{
    printf("\n");
    list_towns();
    int a = ask_whole("First town of the road (Enter for 1): ", 1, TOWNS, 1) - 1;
    int b = ask_whole("Second town of the road (Enter for 2): ", 1, TOWNS, 2) - 1;
    if (a == b) {
        printf("  A road needs two different towns.\n");
        return;
    }
    if (road[a][b] != 0) {
        printf("  The road %s - %s is %d km.\n", name[a], name[b], road[a][b]);
    } else {
        printf("  There is no road between %s and %s now.\n", name[a], name[b]);
    }
    int length = ask_whole("New length in km, 0 to close it (Enter keeps it): ",
                           0, 1000, road[a][b]);
    add_road(road, a, b, length);
    if (length == 0) {
        printf("  No road between %s and %s.\n", name[a], name[b]);
    } else {
        printf("  %s - %s is now %d km.\n", name[a], name[b], length);
    }
}

int main(void)
{
    int road[TOWNS][TOWNS] = {{0}};
    /* 0 Amaravati, 1 Vijayawada, 2 Guntur, 3 Tenali,
     * 4 Mangalagiri, 5 Eluru, 6 Machilipatnam, 7 Ongole */
    add_road(road, 0, 1, 35);
    add_road(road, 0, 2, 38);
    add_road(road, 0, 4, 22);
    add_road(road, 4, 1, 14);
    add_road(road, 4, 2, 21);
    add_road(road, 2, 3, 28);
    add_road(road, 1, 3, 40);
    add_road(road, 1, 5, 60);
    add_road(road, 1, 6, 70);
    add_road(road, 3, 6, 75);
    add_road(road, 5, 6, 85);
    add_road(road, 2, 7, 115);
    add_road(road, 3, 7, 105);

    printf("Shortest roads between %d towns (the lengths are only examples).\n", TOWNS);
    while (1) {
        printf("\n1 Show the roads\n2 Shortest way between two towns\n"
               "3 Table of all shortest distances\n4 Close, open or change a road\n0 Quit\n");
        int choice = ask_whole("Choice (Enter for 2): ", 0, 4, 2);
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1: show_roads(road); break;
        case 2: shortest_way(road); break;
        case 3: all_pairs(road); break;
        case 4: change_road(road); break;
        }
    }
    printf("Bye!\n");
    return 0;
}
