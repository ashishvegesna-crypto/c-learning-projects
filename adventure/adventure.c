/*
 * Adventure: a small text adventure in the terminal.
 *
 * It is the morning of your first C exam, and you are in your hostel
 * room. Walk around the college with commands such as "go north" (or
 * just "n"), "look" and "help", pick things up with "take" and get into
 * the exam hall with your hall ticket, ID card and a pen before 9:00.
 *
 * The college is an array of rooms. Each room is a struct with a name,
 * a description and 4 exits, one for each direction in an enum. An exit
 * holds the number of the room it leads to, or NO_EXIT, so moving is
 * just room = ROOM[room].exit[direction].
 *
 * Each item has a place too: item_at[item] is the room it is in, or
 * CARRIED when the player has it. Taking and dropping only change that
 * number, so nothing is ever copied or moved in memory.
 *
 * "save" writes the game to a text file (adventure_save.txt unless
 * another name is given) and "load" reads it back. Everything about the
 * game is in one struct, so loading fills a spare Game first and copies
 * it over the real one only if the whole file was right.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra adventure.c -o adventure
 *     ./adventure               (Windows PowerShell: .\adventure.exe)
 */

#include <stdio.h>
#include <stdlib.h>   /* strtol */
#include <string.h>   /* strchr, strcspn, strcmp, strlen, strncmp */
#include <ctype.h>    /* tolower, isspace */

#define LINE_SIZE 200
#define WORD_SIZE 40
#define SAVE_FILE "adventure_save.txt"
#define NO_EXIT (-1)
#define CARRIED (-2)             /* item_at[] of an item the player has */
#define MAX_CARRY 3
#define START_TIME (8 * 60 + 30) /* 8:30, in minutes after midnight */
#define EXAM_TIME (9 * 60)       /* 9:00 */

typedef enum { NORTH, EAST, SOUTH, WEST, DIRECTIONS } Direction;

static const char *DIRECTION_NAME[DIRECTIONS] = {"north", "east", "south", "west"};

enum { HOSTEL, CORRIDOR, CANTEEN, STAIRS, LIBRARY, LAB, EXAM_HALL, ROOMS };

typedef struct {
    const char *name;
    const char *description;
    int exit[DIRECTIONS];        /* north, east, south, west */
} Room;

/*
 *                Library ---- Computer lab
 *                   |
 *   Canteen ---- Corridor ---- Staircase
 *                   |              |
 *              Hostel room     Exam hall (up the stairs, to the north)
 */
static const Room ROOM[ROOMS] = {
    [HOSTEL] = {"Your hostel room",
                "A small room with two beds, a desk and a clock that says 8:30.\n"
                "Your exam starts at 9:00. The door is to the north.",
                {CORRIDOR, NO_EXIT, NO_EXIT, NO_EXIT}},
    [CORRIDOR] = {"The main corridor",
                  "A long corridor with notice boards. The library is to the north,\n"
                  "the canteen to the west and the staircase to the east.",
                  {LIBRARY, STAIRS, HOSTEL, CANTEEN}},
    [CANTEEN] = {"The canteen",
                 "It smells of dosa and filter coffee. Students are revising\n"
                 "over breakfast. The corridor is back to the east.",
                 {NO_EXIT, CORRIDOR, NO_EXIT, NO_EXIT}},
    [STAIRS] = {"The staircase",
                "Stairs go up to the exam hall to the north. A sign says\n"
                "\"Silence: exams in progress\". The corridor is to the west.",
                {EXAM_HALL, NO_EXIT, NO_EXIT, CORRIDOR}},
    [LIBRARY] = {"The library",
                 "Rows of books and a few sleepy students. A door to the east\n"
                 "says COMPUTER LAB. The corridor is to the south.",
                 {NO_EXIT, LAB, CORRIDOR, NO_EXIT}},
    [LAB] = {"The computer lab",
             "Forty computers hum quietly. The printer in the corner is still\n"
             "warm. The library is to the west.",
             {NO_EXIT, NO_EXIT, NO_EXIT, LIBRARY}},
    [EXAM_HALL] = {"The exam hall",
                   "Desks in straight rows, and an invigilator at the front.\n"
                   "The stairs go back down to the south.",
                   {NO_EXIT, NO_EXIT, STAIRS, NO_EXIT}},
};

enum { ID_CARD, LAB_KEY, PEN, HALL_TICKET, COFFEE, ITEMS };

typedef struct {
    const char *name;            /* as it is printed: "lab key" */
    const char *word;            /* a short name to type: "key" */
    const char *description;
    int start;                   /* the room it starts in */
} Item;

static const Item ITEM[ITEMS] = {
    [ID_CARD] = {"ID card", "card",
                 "Your college ID card, with a photo you would rather not talk about.",
                 HOSTEL},
    [LAB_KEY] = {"lab key", "key",
                 "A key on a ring with a tag that says LAB. The lab assistant\n"
                 "must have left it here at breakfast.",
                 CANTEEN},
    [PEN] = {"blue pen", "pen", "A blue pen. It writes, which is the main thing.", LIBRARY},
    [HALL_TICKET] = {"hall ticket", "ticket",
                     "Your hall ticket, printed last night and forgotten in the printer.\n"
                     "No hall ticket, no exam.",
                     LAB},
    [COFFEE] = {"cup of coffee", "coffee",
                "Hot filter coffee. Very tempting, but it will not help you get in.",
                CANTEEN},
};

typedef enum { PLAYING, WON, LATE } State;

typedef struct {
    int room;                    /* where the player is */
    int moves;                   /* how many times the player has moved */
    int visited[ROOMS];          /* 1 once a room has been seen */
    int item_at[ITEMS];          /* a room number, or CARRIED */
    int lab_open;                /* 1 once the lab door is unlocked */
    int clock;                   /* the time, in minutes after midnight */
    State state;
} Game;

typedef enum {
    CMD_EMPTY, CMD_GO, CMD_LOOK, CMD_TAKE, CMD_DROP, CMD_EXAMINE,
    CMD_INVENTORY, CMD_SAVE, CMD_LOAD, CMD_HELP, CMD_QUIT, CMD_UNKNOWN
} Verb;

typedef struct {
    Verb verb;
    char word[WORD_SIZE];        /* the first word as typed (small letters) */
    char noun[WORD_SIZE];        /* the rest of the line, such as "north" */
    char typed[WORD_SIZE];       /* the rest with its capitals kept (a file name) */
} Command;

/* Read one line. Returns 0 if the input has ended. */
int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
    line[strcspn(line, "\r")] = '\0';
    return 1;
}

/* "n" or "north" gives NORTH, and so on. Returns -1 for anything else. */
int direction_from_word(const char *word)
{
    for (int d = 0; d < DIRECTIONS; d++) {
        if (strcmp(word, DIRECTION_NAME[d]) == 0 ||
            (word[0] == DIRECTION_NAME[d][0] && word[1] == '\0')) {
            return d;
        }
    }
    return -1;
}

/* Split a line into the first word and the rest, in small letters, with
 * extra spaces removed: "  Go   NORTH " gives "go" and "north". typed
 * gets the rest too, but with its capitals kept. */
void split_words(const char *line, char *first, char *rest, char *typed)
{
    int f = 0, r = 0;
    int word = 0;                /* which word we are in: 0 none yet, 1, 2... */
    int in_word = 0;
    for (const char *p = line; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            in_word = 0;
            continue;
        }
        if (!in_word) {
            word++;
            in_word = 1;
            if (word > 2 && r < WORD_SIZE - 1) {
                typed[r] = ' ';
                rest[r++] = ' ';     /* one space between words of the rest */
            }
        }
        char ch = (char)tolower((unsigned char)*p);
        if (word == 1 && f < WORD_SIZE - 1) {
            first[f++] = ch;
        } else if (word > 1 && r < WORD_SIZE - 1) {
            typed[r] = *p;
            rest[r++] = ch;
        }
    }
    first[f] = '\0';
    rest[r] = '\0';
    typed[r] = '\0';
}

/* Turn a typed line into a command. */
void parse_command(const char *line, Command *cmd)
{
    split_words(line, cmd->word, cmd->noun, cmd->typed);
    const char *w = cmd->word;

    if (w[0] == '\0') {
        cmd->verb = CMD_EMPTY;
    } else if (strcmp(w, "go") == 0 || strcmp(w, "walk") == 0) {
        cmd->verb = CMD_GO;
    } else if (direction_from_word(w) >= 0 && cmd->noun[0] == '\0') {
        /* Just "north" or "n" means "go north". */
        cmd->verb = CMD_GO;
        strcpy(cmd->noun, w);
    } else if (strcmp(w, "look") == 0 || strcmp(w, "l") == 0) {
        cmd->verb = CMD_LOOK;
    } else if (strcmp(w, "take") == 0 || strcmp(w, "get") == 0) {
        cmd->verb = CMD_TAKE;
    } else if (strcmp(w, "drop") == 0) {
        cmd->verb = CMD_DROP;
    } else if (strcmp(w, "examine") == 0 || strcmp(w, "x") == 0) {
        cmd->verb = CMD_EXAMINE;
    } else if (strcmp(w, "inventory") == 0 || strcmp(w, "i") == 0) {
        cmd->verb = CMD_INVENTORY;
    } else if (strcmp(w, "save") == 0) {
        cmd->verb = CMD_SAVE;
    } else if (strcmp(w, "load") == 0) {
        cmd->verb = CMD_LOAD;
    } else if (strcmp(w, "help") == 0 || strcmp(w, "?") == 0) {
        cmd->verb = CMD_HELP;
    } else if (strcmp(w, "quit") == 0 || strcmp(w, "q") == 0) {
        cmd->verb = CMD_QUIT;
    } else {
        cmd->verb = CMD_UNKNOWN;
    }
}

void start_game(Game *g)
{
    g->room = HOSTEL;
    g->moves = 0;
    for (int r = 0; r < ROOMS; r++) {
        g->visited[r] = 0;
    }
    g->visited[HOSTEL] = 1;
    for (int i = 0; i < ITEMS; i++) {
        g->item_at[i] = ITEM[i].start;
    }
    g->lab_open = 0;
    g->clock = START_TIME;
    g->state = PLAYING;
}

/* "the lab key" is the same as "lab key". */
const char *skip_the(const char *noun)
{
    return strncmp(noun, "the ", 4) == 0 ? noun + 4 : noun;
}

/* Find an item by its full name or its short word ("lab key" or "key"),
 * ignoring "the" in front. Returns -1 if there is no such item. */
int find_item(const char *noun)
{
    noun = skip_the(noun);
    for (int i = 0; i < ITEMS; i++) {
        char name[WORD_SIZE];
        int k = 0;
        for (const char *p = ITEM[i].name; *p != '\0' && k < WORD_SIZE - 1; p++) {
            name[k++] = (char)tolower((unsigned char)*p);
        }
        name[k] = '\0';
        if (strcmp(noun, name) == 0 || strcmp(noun, ITEM[i].word) == 0) {
            return i;
        }
    }
    return -1;
}

int carried_count(const Game *g)
{
    int count = 0;
    for (int i = 0; i < ITEMS; i++) {
        if (g->item_at[i] == CARRIED) {
            count++;
        }
    }
    return count;
}

int has(const Game *g, int item)
{
    return g->item_at[item] == CARRIED;
}

/* One minute passes. At 9:00 the exam starts, with or without you. */
void tick(Game *g)
{
    g->clock++;
    if (g->state != PLAYING) {
        return;
    }
    if (g->clock >= EXAM_TIME) {
        g->state = LATE;
        printf("\nThe bell rings. It is 9:00 and the exam has started without you.\n");
    } else if (g->clock == EXAM_TIME - 10) {
        printf("(Your watch says 8:50. Ten minutes left!)\n");
    }
}

/* Print the room, with its exits. */
void describe_room(const Game *g)
{
    const Room *room = &ROOM[g->room];
    printf("\n%s\n%s\n", room->name, room->description);
    printf("Exits:");
    for (int d = 0; d < DIRECTIONS; d++) {
        if (room->exit[d] != NO_EXIT) {
            printf(" %s", DIRECTION_NAME[d]);
        }
    }
    printf("\n");

    int shown = 0;
    for (int i = 0; i < ITEMS; i++) {
        if (g->item_at[i] == g->room) {
            printf("%s %s", shown == 0 ? "You see:" : ",", ITEM[i].name);
            shown++;
        }
    }
    if (shown > 0) {
        printf("\n");
    }
}

/* The doors that need something. Returns 1 if the player may go through,
 * and says why not otherwise. */
int may_pass(Game *g, int from, int to)
{
    if (from == LIBRARY && to == LAB && !g->lab_open) {
        if (!has(g, LAB_KEY)) {
            printf("The lab door is locked.\n");
            return 0;
        }
        printf("You unlock the lab door with the lab key.\n");
        g->lab_open = 1;
    }
    if (to == EXAM_HALL) {
        const int needed[] = {HALL_TICKET, ID_CARD, PEN};
        int missing = 0;
        for (int k = 0; k < 3; k++) {
            if (!has(g, needed[k])) {
                printf("%s %s", missing == 0 ? "The invigilator stops you at the door. No" : " and no",
                       ITEM[needed[k]].name);
                missing++;
            }
        }
        if (missing > 0) {
            printf(", no exam.\n");
            return 0;
        }
    }
    return 1;
}

/* Try to move one way. Returns 1 if the player moved. */
int go(Game *g, int direction)
{
    if (direction < 0) {
        printf("Go where? Try north, east, south or west (or n, e, s, w).\n");
        return 0;
    }
    int next = ROOM[g->room].exit[direction];
    if (next == NO_EXIT) {
        printf("You cannot go %s from here.\n", DIRECTION_NAME[direction]);
        return 0;
    }
    if (!may_pass(g, g->room, next)) {
        return 0;
    }
    g->room = next;
    g->moves++;
    if (g->visited[next]) {
        /* Seen before: the name is enough. Type "look" for the rest. */
        printf("\n%s\n", ROOM[next].name);
    } else {
        g->visited[next] = 1;
        describe_room(g);
    }
    if (next == EXAM_HALL) {
        g->state = WON;
        printf("\nThe invigilator checks your hall ticket and ID card and points to a\n"
               "desk. You sit down, click your pen and turn over the paper. You made it!\n");
    }
    tick(g);
    return 1;
}

/* Returns 1 if the item was taken. */
int take(Game *g, const char *noun)
{
    if (noun[0] == '\0') {
        printf("Take what?\n");
        return 0;
    }
    int item = find_item(noun);
    if (item < 0 || g->item_at[item] != g->room) {
        if (item >= 0 && has(g, item)) {
            printf("You already have the %s.\n", ITEM[item].name);
        } else {
            printf("There is no %s here.\n", skip_the(noun));
        }
        return 0;
    }
    if (carried_count(g) >= MAX_CARRY) {
        printf("Your hands are full: you can carry only %d things. Drop something first.\n",
               MAX_CARRY);
        return 0;
    }
    g->item_at[item] = CARRIED;
    printf("You take the %s.\n", ITEM[item].name);
    tick(g);
    return 1;
}

/* Returns 1 if the item was dropped. */
int drop(Game *g, const char *noun)
{
    if (noun[0] == '\0') {
        printf("Drop what?\n");
        return 0;
    }
    int item = find_item(noun);
    if (item < 0 || !has(g, item)) {
        printf("You do not have %s %s.\n", item < 0 ? "any" : "the", item < 0 ? skip_the(noun) : ITEM[item].name);
        return 0;
    }
    g->item_at[item] = g->room;
    printf("You put down the %s.\n", ITEM[item].name);
    tick(g);
    return 1;
}

void examine(const Game *g, const char *noun)
{
    int item = find_item(noun);
    if (noun[0] == '\0') {
        printf("Examine what?\n");
    } else if (item < 0 || (!has(g, item) && g->item_at[item] != g->room)) {
        printf("You see no %s here.\n", skip_the(noun));
    } else {
        printf("%s\n", ITEM[item].description);
    }
}

void show_inventory(const Game *g)
{
    int count = carried_count(g);
    if (count == 0) {
        printf("You are not carrying anything.\n");
        return;
    }
    printf("You are carrying (%d of %d):\n", count, MAX_CARRY);
    for (int i = 0; i < ITEMS; i++) {
        if (has(g, i)) {
            printf("  %s\n", ITEM[i].name);
        }
    }
}

/* Write the game to a text file, one value per line:
 *     room 4
 *     clock 517
 *     moves 6
 *     lab_open 1
 *     visited 1100100     (one 0 or 1 for each room)
 *     items -2 2 4 5 2    (a room number for each item, -2 if carried)
 * Returns 1 if it worked. */
int save_game(const Game *g, const char *file_name)
{
    FILE *f = fopen(file_name, "w");
    if (f == NULL) {
        return 0;
    }
    fprintf(f, "# Adventure: a saved game\n");
    fprintf(f, "room %d\n", g->room);
    fprintf(f, "clock %d\n", g->clock);
    fprintf(f, "moves %d\n", g->moves);
    fprintf(f, "lab_open %d\n", g->lab_open);
    fprintf(f, "visited ");
    for (int r = 0; r < ROOMS; r++) {
        fputc(g->visited[r] ? '1' : '0', f);
    }
    fprintf(f, "\nitems");
    for (int i = 0; i < ITEMS; i++) {
        fprintf(f, " %d", g->item_at[i]);
    }
    fprintf(f, "\n");
    return fclose(f) == 0;
}

/* Read a whole number from text and move past it. Returns 0 if there
 * is no number there or it is outside low..high. */
int read_number(const char **text, int low, int high, int *value)
{
    char *end;
    long v = strtol(*text, &end, 10);
    if (end == *text || v < low || v > high) {
        return 0;
    }
    *value = (int)v;
    *text = end;
    return 1;
}

/* Is there nothing but spaces left? */
int only_spaces(const char *text)
{
    while (*text == ' ' || *text == '\t') {
        text++;
    }
    return *text == '\0';
}

/* Read one "name value" line into the game. Returns 1 if it was right,
 * and sets which bit of *found it filled. */
int load_line(const char *line, Game *g, int *found, char *error, size_t size)
{
    enum { F_ROOM = 1, F_CLOCK = 2, F_MOVES = 4, F_LAB = 8, F_VISITED = 16, F_ITEMS = 32 };
    const char *p;
    int ok = 1;

    if (strncmp(line, "room ", 5) == 0) {
        p = line + 5;
        ok = read_number(&p, 0, ROOMS - 1, &g->room);
        *found |= F_ROOM;
    } else if (strncmp(line, "clock ", 6) == 0) {
        p = line + 6;
        ok = read_number(&p, START_TIME, EXAM_TIME - 1, &g->clock);
        *found |= F_CLOCK;
    } else if (strncmp(line, "moves ", 6) == 0) {
        p = line + 6;
        ok = read_number(&p, 0, EXAM_TIME - START_TIME, &g->moves);
        *found |= F_MOVES;
    } else if (strncmp(line, "lab_open ", 9) == 0) {
        p = line + 9;
        ok = read_number(&p, 0, 1, &g->lab_open);
        *found |= F_LAB;
    } else if (strncmp(line, "visited ", 8) == 0) {
        p = line + 8;
        for (int r = 0; r < ROOMS && ok; r++) {
            if (p[r] != '0' && p[r] != '1') {
                ok = 0;
            } else {
                g->visited[r] = p[r] - '0';
            }
        }
        if (ok) {
            p += ROOMS;
        }
        *found |= F_VISITED;
    } else if (strncmp(line, "items ", 6) == 0) {
        p = line + 6;
        for (int i = 0; i < ITEMS && ok; i++) {
            ok = read_number(&p, CARRIED, ROOMS - 1, &g->item_at[i]) &&
                 g->item_at[i] != NO_EXIT;
        }
        *found |= F_ITEMS;
    } else {
        snprintf(error, size, "\"%s\" is not something a saved game has", line);
        return 0;
    }
    if (!ok || !only_spaces(p)) {
        snprintf(error, size, "\"%s\" has a wrong or missing value", line);
        return 0;
    }
    return 1;
}

/* Read a saved game. The game is changed only if the whole file is
 * right; otherwise error says what is wrong and 0 is returned. */
int load_game(Game *g, const char *file_name, char *error, size_t size)
{
    FILE *f = fopen(file_name, "r");
    if (f == NULL) {
        snprintf(error, size, "there is no file called %s", file_name);
        return 0;
    }
    Game loaded;
    start_game(&loaded);
    int found = 0;
    char line[LINE_SIZE];
    int number = 0;
    int ok = 1;
    while (ok && fgets(line, sizeof line, f) != NULL) {
        number++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '#' || line[0] == '\0') {
            continue;
        }
        char why[LINE_SIZE + 60];
        if (!load_line(line, &loaded, &found, why, sizeof why)) {
            snprintf(error, size, "line %d: %s", number, why);
            ok = 0;
        }
    }
    fclose(f);
    if (!ok) {
        return 0;
    }
    if (found != 63) {
        snprintf(error, size, "the file is not a whole saved game (a line is missing)");
        return 0;
    }
    if (carried_count(&loaded) > MAX_CARRY) {
        snprintf(error, size, "it says you carry more than %d things", MAX_CARRY);
        return 0;
    }
    if (loaded.room == EXAM_HALL) {
        snprintf(error, size, "a game in the exam hall is already over");
        return 0;
    }
    loaded.visited[loaded.room] = 1;
    loaded.state = PLAYING;
    *g = loaded;                 /* copy the whole struct at once */
    return 1;
}

void show_help(void)
{
    printf("Commands:\n"
           "  go north (or north, or n), and the same for east, south and west\n"
           "  look (or l)    describe the room again\n"
           "  take key, drop key, examine key (or x key): use the name or its last word\n"
           "  inventory (or i)   what you are carrying\n"
           "  save, load     keep the game in " SAVE_FILE " (or give a file name)\n"
           "  help (or ?)    show this list\n"
           "  quit (or q)    stop playing\n"
           "Capitals and extra spaces do not matter.\n");
}

int count_visited(const Game *g)
{
    int count = 0;
    for (int r = 0; r < ROOMS; r++) {
        count += g->visited[r];
    }
    return count;
}

int main(void)
{
    Game game;
    start_game(&game);

    printf("ADVENTURE: the morning of the exam\n");
    printf("Type help for the commands.\n");
    describe_room(&game);

    char line[LINE_SIZE];
    while (game.state == PLAYING) {
        char prompt[20];
        snprintf(prompt, sizeof prompt, "\n[%d:%02d] > ", game.clock / 60, game.clock % 60);
        if (!read_line(prompt, line, sizeof line)) {
            break;
        }
        Command cmd;
        parse_command(line, &cmd);
        if (cmd.verb == CMD_QUIT) {
            break;
        }
        switch (cmd.verb) {
        case CMD_EMPTY:
            break;
        case CMD_GO:
            go(&game, direction_from_word(cmd.noun));
            break;
        case CMD_LOOK:
            describe_room(&game);
            break;
        case CMD_TAKE:
            take(&game, cmd.noun);
            break;
        case CMD_DROP:
            drop(&game, cmd.noun);
            break;
        case CMD_EXAMINE:
            examine(&game, cmd.noun);
            break;
        case CMD_INVENTORY:
            show_inventory(&game);
            break;
        case CMD_SAVE: {
            const char *name = cmd.typed[0] != '\0' ? cmd.typed : SAVE_FILE;
            if (save_game(&game, name)) {
                printf("Saved in %s. Type load to come back to this moment.\n", name);
            } else {
                printf("Could not write %s.\n", name);
            }
            break;
        }
        case CMD_LOAD: {
            const char *name = cmd.typed[0] != '\0' ? cmd.typed : SAVE_FILE;
            char error[LINE_SIZE + 100];
            if (load_game(&game, name, error, sizeof error)) {
                printf("Loaded %s.\n", name);
                describe_room(&game);
            } else {
                printf("Could not load: %s. The game goes on as it was.\n", error);
            }
            break;
        }
        case CMD_HELP:
            show_help();
            break;
        default:
            printf("I do not know the word \"%s\". Type help for the commands.\n", cmd.word);
            break;
        }
    }
    if (game.state == WON) {
        int spare = EXAM_TIME - game.clock;
        printf("\nYou got there at %d:%02d, with %d minute%s to spare.\n",
               game.clock / 60, game.clock % 60, spare, spare == 1 ? "" : "s");
    }
    printf("You moved %d time%s and saw %d of the %d places.\n",
           game.moves, game.moves == 1 ? "" : "s", count_visited(&game), ROOMS);
    printf("Bye!\n");
    return 0;
}
