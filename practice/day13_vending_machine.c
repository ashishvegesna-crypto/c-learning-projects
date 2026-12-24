/* Day 13: a vending machine as a state machine
 *
 * The machine is always in one of three states:
 *
 *     WAITING   no money put in yet
 *     PAYING    some coins are in, waiting for a choice
 *     SERVICE   the shopkeeper has opened it to refill it
 *
 * and things that can happen to it (events) are: a coin goes in, an
 * item is chosen, the cancel button is pressed, or the service key is
 * turned. What the machine does depends on both: choosing an item while
 * WAITING asks for money, while PAYING sells it, and in SERVICE fills
 * it up again.
 *
 * Instead of a long chain of if / else, every pair (state, event) has
 * its own small function in a table of function pointers:
 *
 *     next_state = table[state][event](&machine, argument);
 *
 * Each function does its job and returns the next state, and the
 * program prints every change, such as  WAITING --coin--> PAYING.
 *
 * Change is given from the coins inside the machine, and there may not
 * be many of each. Taking the biggest coin first does not always work
 * (for 6 with one 5 and three 2s, taking the 5 leaves 1 that cannot be
 * paid), so a recursive search tries the biggest coin first and backs
 * up when it gets stuck. If no change can be made, the sale is refused
 * and the coins stay in for another choice or cancel.
 *
 * Money is in whole rupees, and the coins are 1, 2, 5, 10 and 20.
 * (The items and prices are only examples.)
 *
 * Shows: enum, an array of structs, a 2D table of function pointers
 *        with a typedef, designated initializers ([PAYING] = ...),
 *        recursion with backtracking, and passing a struct by pointer.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strcmp */

#define COIN_KINDS 5
#define ITEM_COUNT 5
#define MAX_STOCK 8

typedef enum { WAITING, PAYING, SERVICE, STATE_COUNT } State;
typedef enum { EV_COIN, EV_CHOOSE, EV_CANCEL, EV_KEY, EVENT_COUNT } Event;

static const char *state_name[STATE_COUNT] = {"WAITING", "PAYING", "SERVICE"};
static const char *event_name[EVENT_COUNT] = {"coin", "choose", "cancel", "key"};

static const int coin_value[COIN_KINDS] = {20, 10, 5, 2, 1};   /* biggest first */

typedef struct {
    const char *name;
    int price;
    int stock;
} Item;

typedef struct {
    Item items[ITEM_COUNT];
    int box[COIN_KINDS];        /* coins kept inside to give change */
    int inserted[COIN_KINDS];   /* coins put in for this sale */
    int paid;                   /* the value of inserted[] */
    int takings;                /* money from sales since the start */
    int sold;
} Machine;

typedef State (*Handler)(Machine *m, int argument);

/* ---------- helpers ---------- */

int coin_index(int value)
{
    for (int i = 0; i < COIN_KINDS; i++) {
        if (coin_value[i] == value) {
            return i;
        }
    }
    return -1;
}

void print_coins(const int count[COIN_KINDS])
{
    int any = 0;
    for (int i = 0; i < COIN_KINDS; i++) {
        if (count[i] > 0) {
            printf("%s%d x Rs %d", any ? ", " : "", count[i], coin_value[i]);
            any = 1;
        }
    }
    if (!any) {
        printf("no coins");
    }
}

/* Find coins from have[] that add up to amount, trying the biggest
 * coin first and backing up when it gets stuck. Fills use[] and
 * returns 1 if it worked. It looks for the fewest coins. */
static int best_count;

void search(int amount, int kind, const int have[], int use[], int used_so_far,
            int best[])
{
    if (amount == 0) {
        if (best_count < 0 || used_so_far < best_count) {
            best_count = used_so_far;
            for (int i = 0; i < COIN_KINDS; i++) {
                best[i] = use[i];
            }
        }
        return;
    }
    if (kind == COIN_KINDS) {
        return;                                     /* stuck: back up */
    }
    if (best_count >= 0 && used_so_far >= best_count) {
        return;                                     /* cannot do better */
    }
    int most = amount / coin_value[kind];
    if (most > have[kind]) {
        most = have[kind];
    }
    for (int n = most; n >= 0; n--) {               /* as many as possible first */
        use[kind] = n;
        search(amount - n * coin_value[kind], kind + 1, have, use,
               used_so_far + n, best);
    }
    use[kind] = 0;
}

int make_change(int amount, const int have[], int give[])
{
    int use[COIN_KINDS] = {0};
    best_count = -1;
    for (int i = 0; i < COIN_KINDS; i++) {
        give[i] = 0;
    }
    search(amount, 0, have, use, 0, give);
    return best_count >= 0;
}

void return_inserted(Machine *m)
{
    printf("  Returned: ");
    print_coins(m->inserted);
    printf(" (Rs %d).\n", m->paid);
    for (int i = 0; i < COIN_KINDS; i++) {
        m->inserted[i] = 0;
    }
    m->paid = 0;
}

/* ---------- what each (state, event) does ---------- */

State take_coin(Machine *m, int value)
{
    int k = coin_index(value);
    if (k < 0) {
        printf("  A Rs %d coin is not taken and falls out again.\n", value);
        return m->paid > 0 ? PAYING : WAITING;
    }
    m->inserted[k]++;
    m->paid += value;
    printf("  Paid so far: Rs %d.\n", m->paid);
    return PAYING;
}

State ask_for_money(Machine *m, int item)
{
    Item *it = &m->items[item];
    printf("  %s costs Rs %d. Please put coins in first.\n", it->name, it->price);
    return WAITING;
}

State sell(Machine *m, int item)
{
    Item *it = &m->items[item];
    if (it->stock == 0) {
        printf("  Sorry, %s is sold out. Choose another or cancel.\n", it->name);
        return PAYING;
    }
    if (m->paid < it->price) {
        printf("  %s costs Rs %d: put in Rs %d more.\n", it->name, it->price,
               it->price - m->paid);
        return PAYING;
    }
    /* the coins put in can be used for the change too */
    int have[COIN_KINDS], give[COIN_KINDS];
    for (int i = 0; i < COIN_KINDS; i++) {
        have[i] = m->box[i] + m->inserted[i];
    }
    int change = m->paid - it->price;
    if (!make_change(change, have, give)) {
        printf("  Sorry, the machine cannot give Rs %d change with its coins.\n", change);
        printf("  Put in the exact money or cancel.\n");
        return PAYING;
    }
    for (int i = 0; i < COIN_KINDS; i++) {
        m->box[i] = have[i] - give[i];
        m->inserted[i] = 0;
    }
    it->stock--;
    m->takings += it->price;
    m->sold++;
    m->paid = 0;
    printf("  Out comes your %s.", it->name);
    if (change > 0) {
        printf(" Change: Rs %d as ", change);
        print_coins(give);
        printf(".");
    }
    printf("\n");
    return WAITING;
}

State nothing_to_return(Machine *m, int unused)
{
    (void)m;
    (void)unused;
    printf("  There is no money to give back.\n");
    return WAITING;
}

State cancel_sale(Machine *m, int unused)
{
    (void)unused;
    return_inserted(m);
    return WAITING;
}

State open_up(Machine *m, int unused)
{
    (void)unused;
    printf("  Service: sales %d, takings Rs %d. Coins inside: ", m->sold, m->takings);
    print_coins(m->box);
    printf(".\n  Choose an item to fill it up, put coins in to add them to the box,\n");
    printf("  and turn the key again to close.\n");
    return SERVICE;
}

State finish_sale_first(Machine *m, int unused)
{
    (void)m;
    (void)unused;
    printf("  Someone is paying: buy something or cancel before opening the machine.\n");
    return PAYING;
}

State add_to_box(Machine *m, int value)
{
    int k = coin_index(value);
    if (k < 0) {
        printf("  Rs %d is not a coin this machine uses.\n", value);
    } else {
        m->box[k]++;
        printf("  Added a Rs %d coin to the change box (%d of them now).\n", value, m->box[k]);
    }
    return SERVICE;
}

State refill(Machine *m, int item)
{
    Item *it = &m->items[item];
    printf("  %s filled up from %d to %d.\n", it->name, it->stock, MAX_STOCK);
    it->stock = MAX_STOCK;
    return SERVICE;
}

State nothing_in_service(Machine *m, int unused)
{
    (void)m;
    (void)unused;
    printf("  The machine is open for service; turn the key (k) to close it.\n");
    return SERVICE;
}

State close_up(Machine *m, int unused)
{
    (void)m;
    (void)unused;
    printf("  Closed. Ready to sell.\n");
    return WAITING;
}

static const Handler table[STATE_COUNT][EVENT_COUNT] = {
    [WAITING] = {[EV_COIN] = take_coin,  [EV_CHOOSE] = ask_for_money,
                 [EV_CANCEL] = nothing_to_return, [EV_KEY] = open_up},
    [PAYING]  = {[EV_COIN] = take_coin,  [EV_CHOOSE] = sell,
                 [EV_CANCEL] = cancel_sale, [EV_KEY] = finish_sale_first},
    [SERVICE] = {[EV_COIN] = add_to_box, [EV_CHOOSE] = refill,
                 [EV_CANCEL] = nothing_in_service, [EV_KEY] = close_up},
};

State handle(Machine *m, State state, Event event, int argument)
{
    State next = table[state][event](m, argument);
    printf("  [%s --%s--> %s]\n", state_name[state], event_name[event], state_name[next]);
    return next;
}

/* ---------- the machine ---------- */

void start_machine(Machine *m)
{
    static const Item start[ITEM_COUNT] = {
        {"Water bottle", 20, 5}, {"Biscuits", 10, 3}, {"Chips", 15, 4},
        {"Cold coffee", 35, 2}, {"Chocolate", 7, 1}
    };
    static const int start_box[COIN_KINDS] = {1, 2, 1, 1, 0};   /* no Rs 1 coins */
    for (int i = 0; i < ITEM_COUNT; i++) {
        m->items[i] = start[i];
    }
    for (int i = 0; i < COIN_KINDS; i++) {
        m->box[i] = start_box[i];
        m->inserted[i] = 0;
    }
    m->paid = 0;
    m->takings = 0;
    m->sold = 0;
}

void show_machine(const Machine *m, State state)
{
    printf("\n  +-------------------------------+\n");
    for (int i = 0; i < ITEM_COUNT; i++) {
        const Item *it = &m->items[i];
        if (it->stock > 0) {
            printf("  | %d %-14s Rs %3d  (%d)  |\n", i + 1, it->name, it->price, it->stock);
        } else {
            printf("  | %d %-14s SOLD OUT     |\n", i + 1, it->name);
        }
    }
    printf("  +-------------------------------+\n");
    printf("  State: %s.  Paid: Rs %d.\n", state_name[state], m->paid);
}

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

/* Turns a line such as "c 10", "b 3", "x" or "k" into an event.
 * Returns 0 if the line is not one. */
int parse(const char *line, Event *event, int *argument)
{
    char cmd, extra;
    int n;
    if (sscanf(line, " %c %d %c", &cmd, &n, &extra) == 2) {
        if (cmd == 'c' && n > 0 && n <= 1000) {
            *event = EV_COIN;
            *argument = n;
            return 1;
        }
        if (cmd == 'b' && n >= 1 && n <= ITEM_COUNT) {
            *event = EV_CHOOSE;
            *argument = n - 1;
            return 1;
        }
        return 0;
    }
    if (sscanf(line, " %c %c", &cmd, &extra) == 1) {
        if (cmd == 'x') {
            *event = EV_CANCEL;
            *argument = 0;
            return 1;
        }
        if (cmd == 'k') {
            *event = EV_KEY;
            *argument = 0;
            return 1;
        }
    }
    return 0;
}

/* A fixed list of events that goes through every state, including a
 * sale refused for want of change and change that taking the biggest
 * coin first would get wrong. Start it on a new machine. */
void demo(Machine *m, State *state)
{
    static const struct {
        const char *command;
        const char *note;
    } steps[] = {
        {"b 2",  "choose before paying"},
        {"c 3",  "there is no Rs 3 coin"},
        {"c 10", NULL}, {"c 5", "Rs 15 in"},
        {"b 1",  "water is Rs 20"},
        {"b 3",  "chips, the exact money"},
        {"c 10", NULL},
        {"b 5",  "chocolate is Rs 7, but there is no Rs 1 coin for Rs 3 change"},
        {"x",    "so take the money back"},
        {"x",    "nothing to give back now"},
        {"c 5",  NULL}, {"k", "the shopkeeper cannot open it while someone pays"},
        {"x",    NULL},
        {"k",    "open up"}, {"b 5", "refill the chocolate"},
        {"c 2",  NULL}, {"c 2", "two Rs 2 coins for change"}, {"k", "close"},
        {"c 5",  NULL}, {"c 2", NULL}, {"c 2", NULL}, {"c 2", NULL},
        {"c 2",  "Rs 13 in"},
        {"b 5",  "Rs 6 change: a Rs 5 first would leave Rs 1, which it cannot pay"},
        {"c 20", NULL}, {"c 10", NULL}, {"c 10", NULL},
        {"b 4",  "cold coffee, Rs 5 change"},
    };
    start_machine(m);
    *state = WAITING;
    printf("\nA new machine. Coins inside for change: ");
    print_coins(m->box);
    printf(".\n");
    for (int i = 0; i < (int)(sizeof steps / sizeof steps[0]); i++) {
        Event e;
        int arg;
        printf("\n> %s", steps[i].command);
        if (steps[i].note != NULL) {
            printf("        (%s)", steps[i].note);
        }
        printf("\n");
        if (parse(steps[i].command, &e, &arg)) {
            *state = handle(m, *state, e, arg);
        }
    }
    show_machine(m, *state);
}

int main(void)
{
    Machine m;
    start_machine(&m);
    State state = WAITING;

    printf("A vending machine (prices are only examples)\n");
    printf("c 10 = put in a Rs 10 coin (1, 2, 5, 10, 20)   b 3 = buy item 3\n");
    printf("x = cancel and get your coins back   k = turn the service key\n");
    printf("s = show the machine   d = run a demo on a new machine   q = quit\n");
    show_machine(&m, state);

    char line[100];
    while (1) {
        read_line("\n> ", line, sizeof line);
        if (strcmp(line, "q") == 0) {
            if (m.paid > 0) {
                return_inserted(&m);
            }
            printf("Bye.\n");
            return 0;
        }
        if (strcmp(line, "s") == 0 || line[0] == '\0') {
            show_machine(&m, state);
            continue;
        }
        if (strcmp(line, "d") == 0) {
            demo(&m, &state);
            continue;
        }
        Event e;
        int arg;
        if (!parse(line, &e, &arg)) {
            printf("  Please type c and a coin (c 10), b and an item from 1 to %d (b 3),\n", ITEM_COUNT);
            printf("  or x, k, s, d or q.\n");
            continue;
        }
        state = handle(&m, state, e, arg);
    }
}
