/*
 * Tests for the adventure.
 *
 * Like the other tests in this repository, this file #includes
 * adventure.c, so it tests the very same functions the game uses.
 * adventure.c has its own main(), so we rename it to adventure_main()
 * before including it.
 *
 * The game prints a lot while it plays, so the tests send the game's
 * printing (stdout) to the file test_adventure_out.txt and write their
 * own results to stderr, which still shows on the screen. The tests
 * also write test_adventure_save.txt. Both files are removed at the end.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_adventure.c -o test_adventure
 *     ./test_adventure     (Windows PowerShell: .\test_adventure.exe)
 * It exits with 0 if everything passed.
 */

#define main adventure_main
#include "adventure.c"
#undef main

#define OUT_FILE "test_adventure_out.txt"
#define TEST_SAVE "test_adventure_save.txt"

int checks = 0;
int failures = 0;

/* Count one check, and say so if it fails. */
void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failures++;
        fprintf(stderr, "  FAIL: %s\n", what);
    }
}

/* Write text to a file, exactly as given (binary mode keeps \r as it is). */
void write_file(const char *name, const char *text)
{
    FILE *f = fopen(name, "wb");
    if (f == NULL) {
        fprintf(stderr, "  Could not write %s\n", name);
        exit(1);
    }
    fputs(text, f);
    fclose(f);
}

/* Carry out several commands, split by ';', in the game as it is. */
void run(Game *g, const char *commands)
{
    char line[LINE_SIZE];
    const char *p = commands;
    while (*p != '\0') {
        size_t len = strcspn(p, ";");
        snprintf(line, sizeof line, "%.*s", (int)len, p);
        do_command(g, line);
        p += len;
        if (*p == ';') {
            p++;
        }
    }
}

/* The same, from a new game. */
void play(Game *g, const char *commands)
{
    start_game(g);
    run(g, commands);
}

void test_parser(void)
{
    fprintf(stderr, "Reading commands\n");
    Command c;

    parse_command("  GO   North ", &c);
    check(c.verb == CMD_GO && strcmp(c.noun, "north") == 0, "\"  GO   North \" is go north");
    parse_command("n", &c);
    check(c.verb == CMD_GO && strcmp(c.noun, "n") == 0, "\"n\" is go n");
    parse_command("West", &c);
    check(c.verb == CMD_GO && direction_from_word(c.noun) == WEST, "\"West\" is go west");
    parse_command("north door", &c);
    check(c.verb == CMD_UNKNOWN, "\"north door\" is not a command");
    parse_command("Take The Lab  Key", &c);
    check(c.verb == CMD_TAKE && strcmp(c.noun, "the lab key") == 0,
          "\"Take The Lab  Key\" is take \"the lab key\"");
    parse_command("x pen", &c);
    check(c.verb == CMD_EXAMINE && strcmp(c.noun, "pen") == 0, "\"x pen\" is examine pen");
    parse_command("I", &c);
    check(c.verb == CMD_INVENTORY, "\"I\" is inventory");
    parse_command("", &c);
    check(c.verb == CMD_EMPTY, "an empty line does nothing");
    parse_command(" \t ", &c);
    check(c.verb == CMD_EMPTY, "a line of spaces does nothing");
    parse_command("dance wildly", &c);
    check(c.verb == CMD_UNKNOWN && strcmp(c.word, "dance") == 0, "\"dance\" is unknown");
    parse_command("save My_Game.txt", &c);
    check(c.verb == CMD_SAVE && strcmp(c.typed, "My_Game.txt") == 0,
          "save keeps the capitals of the file name");
    parse_command("QUIT", &c);
    check(c.verb == CMD_QUIT, "\"QUIT\" is quit");

    char long_line[LINE_SIZE];
    memset(long_line, 'a', sizeof long_line - 1);
    long_line[sizeof long_line - 1] = '\0';
    long_line[100] = ' ';
    parse_command(long_line, &c);
    check(strlen(c.word) == WORD_SIZE - 1 && strlen(c.noun) == WORD_SIZE - 1,
          "very long words are cut to fit");

    check(direction_from_word("north") == NORTH && direction_from_word("s") == SOUTH &&
          direction_from_word("east") == EAST && direction_from_word("w") == WEST,
          "the four directions and their letters");
    check(direction_from_word("up") < 0 && direction_from_word("no") < 0 &&
          direction_from_word("") < 0, "\"up\", \"no\" and \"\" are not directions");

    check(find_item("key") == LAB_KEY && find_item("lab key") == LAB_KEY &&
          find_item("the key") == LAB_KEY, "the key by its word, its name and with \"the\"");
    check(find_item("id card") == ID_CARD && find_item("card") == ID_CARD,
          "the ID card in small letters");
    check(find_item("banana") < 0 && find_item("the") < 0 && find_item("") < 0,
          "things that are not in the game");
}

void test_map(void)
{
    fprintf(stderr, "The map\n");
    int opposite[DIRECTIONS] = {SOUTH, WEST, NORTH, EAST};
    int all_ok = 1;
    for (int r = 0; r < ROOMS; r++) {
        for (int d = 0; d < DIRECTIONS; d++) {
            int to = ROOM[r].exit[d];
            if (to != NO_EXIT && (to < 0 || to >= ROOMS || ROOM[to].exit[opposite[d]] != r)) {
                all_ok = 0;
                fprintf(stderr, "  room %d going %s does not lead back\n", r, DIRECTION_NAME[d]);
            }
        }
    }
    check(all_ok, "every exit leads back the opposite way");

    int all_start_ok = 1;
    for (int i = 0; i < ITEMS; i++) {
        if (ITEM[i].start < 0 || ITEM[i].start >= ROOMS || ITEM[i].start == EXAM_HALL) {
            all_start_ok = 0;
        }
    }
    check(all_start_ok, "every item starts in a room outside the exam hall");
}

void test_moving(void)
{
    fprintf(stderr, "Moving and the clock\n");
    Game g;
    start_game(&g);
    check(g.room == HOSTEL && g.clock == START_TIME && g.state == PLAYING, "a new game");

    check(!go(&g, WEST) && g.room == HOSTEL && g.moves == 0 && g.clock == START_TIME,
          "a wall does not move you or cost a minute");
    check(!go(&g, -1) && g.room == HOSTEL, "no direction does not move you");
    check(go(&g, NORTH) && g.room == CORRIDOR && g.moves == 1 && g.clock == START_TIME + 1,
          "going north from the hostel room reaches the corridor in a minute");
    check(g.visited[CORRIDOR] && !g.visited[CANTEEN], "the corridor is now visited");

    play(&g, "look;i;help;x card;dance");
    check(g.clock == START_TIME && g.moves == 0, "looking, inventory, help and examine are free");

    play(&g, "n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s;n;s");
    check(g.state == LATE && g.clock == EXAM_TIME, "30 minutes of walking is too late");
    int moves = g.moves;
    do_command(&g, "n");
    check(g.moves == moves + 1 && g.state == LATE, "being late stays late");
}

void test_items(void)
{
    fprintf(stderr, "Items and doors\n");
    Game g;
    start_game(&g);

    check(!take(&g, "key"), "the key is not in the hostel room");
    check(!take(&g, "banana"), "there is no banana");
    check(!take(&g, ""), "take needs a word");
    check(take(&g, "card") && has(&g, ID_CARD) && g.clock == START_TIME + 1,
          "take the ID card, in a minute");
    check(!take(&g, "card"), "the card cannot be taken twice");
    check(!drop(&g, "pen"), "the pen cannot be dropped before it is taken");
    check(drop(&g, "card") && g.item_at[ID_CARD] == HOSTEL, "a dropped card is in the room");

    play(&g, "n;n;e");
    check(g.room == LIBRARY && !g.lab_open, "the lab is locked without the key");

    play(&g, "take card;n;w;take key;take coffee;e;n");
    check(carried_count(&g) == 3 && g.room == LIBRARY, "three things carried");
    check(!take(&g, "pen") && g.item_at[PEN] == LIBRARY, "a fourth thing does not fit");

    play(&g, "n;w;take key;e;n;e");
    check(g.room == LAB && g.lab_open, "the key opens the lab");
    play(&g, "n;w;take key;e;n;e;drop key;w;e");
    check(g.room == LAB && !has(&g, LAB_KEY) && g.item_at[LAB_KEY] == LAB,
          "the lab stays open after the key is dropped");
}

void test_exam_hall(void)
{
    fprintf(stderr, "Getting into the exam hall\n");
    Game g;

    play(&g, "n;e;n");
    check(g.room == STAIRS && g.state == PLAYING, "no entry with nothing");

    play(&g, "take card;n;w;take key;e;n;take pen;e;drop key;take ticket;w;s;e;n");
    check(g.room == EXAM_HALL && g.state == WON, "the shortest win");
    check(g.clock == START_TIME + 14 && g.moves == 9, "it takes 14 minutes and 9 moves");
    check(count_visited(&g) == ROOMS, "every place was seen on the way");

    play(&g, "take card;n;w;take key;e;n;e;drop key;take ticket;w;s;e;n");
    check(g.room == STAIRS && g.state == PLAYING, "no entry without the pen");

    /* Wait at the stairs until 8:59, then go in: still in time. */
    play(&g, "take card;n;w;take key;e;n;take pen;e;drop key;take ticket;w;s;e");
    for (int k = 0; k < 8; k++) {
        do_command(&g, "w");
        do_command(&g, "e");
    }
    check(g.room == STAIRS && g.clock == EXAM_TIME - 1 && g.state == PLAYING,
          "waiting at the stairs until 8:59");
    do_command(&g, "n");
    check(g.state == WON, "going in at 8:59 is still in time");
}

/* Two games are the same in everything that is saved. */
int same_game(const Game *a, const Game *b)
{
    if (a->room != b->room || a->clock != b->clock || a->moves != b->moves ||
        a->lab_open != b->lab_open || a->state != b->state) {
        return 0;
    }
    for (int r = 0; r < ROOMS; r++) {
        if (a->visited[r] != b->visited[r]) {
            return 0;
        }
    }
    for (int i = 0; i < ITEMS; i++) {
        if (a->item_at[i] != b->item_at[i]) {
            return 0;
        }
    }
    return 1;
}

/* Try to load a file made of the given text. Returns 1 if it loaded. */
int load_text(Game *g, const char *text)
{
    char error[LINE_SIZE + 100];
    write_file(TEST_SAVE, text);
    return load_game(g, TEST_SAVE, error, sizeof error);
}

void test_saving(void)
{
    fprintf(stderr, "Saving and loading\n");
    Game g, back;
    char error[LINE_SIZE + 100];

    play(&g, "take card;n;w;take key;e;n;e;drop key");
    check(save_game(&g, TEST_SAVE), "the game is saved");
    start_game(&back);
    check(load_game(&back, TEST_SAVE, error, sizeof error), "and loaded again");
    check(same_game(&g, &back), "the loaded game is the same");

    run(&back, "take ticket;w;s;e;n");
    check(back.state == PLAYING && back.room == STAIRS, "the loaded game goes on (no pen yet)");

    const char *good =
        "# a comment\r\n\r\nroom 4\r\nclock 514\r\nmoves 2\r\nlab_open 1\r\n"
        "visited 0000000\r\nitems -2 -2 4 5 2  \r\n";
    check(load_text(&g, good) && g.room == LIBRARY && g.clock == 514 && g.lab_open,
          "Windows line ends, comments and spaces at the end are fine");
    check(g.visited[LIBRARY], "the room you are in counts as visited");

    struct {
        const char *text;
        const char *why;
    } bad[] = {
        {"room 9\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 4 5 2\n",
         "a room that does not exist"},
        {"room 1\nclock 540\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 4 5 2\n",
         "a time of 9:00"},
        {"room 1\nclock 514\nmoves 2\nlab_open 2\nvisited 1110000\nitems -2 -2 4 5 2\n",
         "lab_open must be 0 or 1"},
        {"room 1\nclock 514\nmoves 2\nlab_open 0\nvisited 11100\nitems -2 -2 4 5 2\n",
         "too few rooms in visited"},
        {"room 1\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -1 4 5 2\n",
         "an item at -1"},
        {"room 1\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 4\n",
         "too few items"},
        {"room 1\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 -2 -2 2\n",
         "4 things carried"},
        {"room 6\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 4 5 2\n",
         "a game in the exam hall"},
        {"room 1\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\n", "a missing line"},
        {"room 1 x\nclock 514\nmoves 2\nlab_open 0\nvisited 1110000\nitems -2 -2 4 5 2\n",
         "something after a number"},
        {"hello\n", "a line that is not part of a saved game"},
        {"", "an empty file"},
    };
    int count = (int)(sizeof bad / sizeof bad[0]);
    for (int k = 0; k < count; k++) {
        play(&g, "n;w;take coffee");
        Game before = g;
        char what[120];
        snprintf(what, sizeof what, "refused: %s", bad[k].why);
        check(!load_text(&g, bad[k].text), what);
        snprintf(what, sizeof what, "the game is unchanged after %s", bad[k].why);
        check(same_game(&g, &before), what);
    }

    remove(TEST_SAVE);
    start_game(&g);
    check(!load_game(&g, TEST_SAVE, error, sizeof error), "a missing file is refused");

    play(&g, "n;save " TEST_SAVE ";n;load " TEST_SAVE);
    check(g.room == CORRIDOR && g.clock == START_TIME + 1, "save and load as typed commands");
}

int main(void)
{
    if (freopen(OUT_FILE, "w", stdout) == NULL) {
        fprintf(stderr, "Could not write %s\n", OUT_FILE);
        return 1;
    }

    test_parser();
    test_map();
    test_moving();
    test_items();
    test_exam_hall();
    test_saving();

    fclose(stdout);
    remove(OUT_FILE);
    remove(TEST_SAVE);
    fprintf(stderr, "%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
