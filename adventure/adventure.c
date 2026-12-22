/*
 * Adventure: a small text adventure in the terminal.
 *
 * It is the morning of your first C exam, and you are in your hostel
 * room. Walk around the college with commands such as "go north" (or
 * just "n"), "look" and "help".
 *
 * The college is an array of rooms. Each room is a struct with a name,
 * a description and 4 exits, one for each direction in an enum. An exit
 * holds the number of the room it leads to, or NO_EXIT, so moving is
 * just room = ROOM[room].exit[direction].
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra adventure.c -o adventure
 *     ./adventure               (Windows PowerShell: .\adventure.exe)
 */

#include <stdio.h>
#include <string.h>   /* strchr, strcspn, strcmp, strlen */
#include <ctype.h>    /* tolower, isspace */

#define LINE_SIZE 200
#define WORD_SIZE 40
#define NO_EXIT (-1)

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

typedef struct {
    int room;                    /* where the player is */
    int moves;                   /* how many times the player has moved */
    int visited[ROOMS];          /* 1 once a room has been seen */
} Game;

typedef enum { CMD_EMPTY, CMD_GO, CMD_LOOK, CMD_HELP, CMD_QUIT, CMD_UNKNOWN } Verb;

typedef struct {
    Verb verb;
    char word[WORD_SIZE];        /* the first word as typed (small letters) */
    char noun[WORD_SIZE];        /* the rest of the line, such as "north" */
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
 * extra spaces removed: "  Go   NORTH " gives "go" and "north". */
void split_words(const char *line, char *first, char *rest)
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
                rest[r++] = ' ';     /* one space between words of the rest */
            }
        }
        char ch = (char)tolower((unsigned char)*p);
        if (word == 1 && f < WORD_SIZE - 1) {
            first[f++] = ch;
        } else if (word > 1 && r < WORD_SIZE - 1) {
            rest[r++] = ch;
        }
    }
    first[f] = '\0';
    rest[r] = '\0';
}

/* Turn a typed line into a command. */
void parse_command(const char *line, Command *cmd)
{
    split_words(line, cmd->word, cmd->noun);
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
    g->room = next;
    g->moves++;
    if (g->visited[next]) {
        /* Seen before: the name is enough. Type "look" for the rest. */
        printf("\n%s\n", ROOM[next].name);
    } else {
        g->visited[next] = 1;
        describe_room(g);
    }
    return 1;
}

void show_help(void)
{
    printf("Commands:\n"
           "  go north (or north, or n), and the same for east, south and west\n"
           "  look (or l)    describe the room again\n"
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
    while (1) {
        if (!read_line("\n> ", line, sizeof line)) {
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
        case CMD_HELP:
            show_help();
            break;
        default:
            printf("I do not know the word \"%s\". Type help for the commands.\n", cmd.word);
            break;
        }
    }
    printf("You moved %d time%s and saw %d of the %d places.\n",
           game.moves, game.moves == 1 ? "" : "s", count_visited(&game), ROOMS);
    printf("Bye!\n");
    return 0;
}
