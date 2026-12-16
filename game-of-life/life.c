/*
 * ============================================================
 *  LIFE IN THE TERMINAL  -  Conway's Game of Life in C
 * ============================================================
 *
 *  A grid of cells. Each cell is either ALIVE or DEAD.
 *  Every "generation", all cells update at the same time
 *  using just 3 simple rules:
 *
 *    1. A live cell with 2 or 3 live neighbours stays alive.
 *    2. A dead cell with exactly 3 live neighbours is born.
 *    3. Every other cell dies (or stays dead).
 *
 *  From these tiny rules you get gliders that walk across the
 *  screen, guns that shoot them, and patterns that "breathe".
 *
 *  HOW THE PROGRAM FLOWS (start reading at main, at the bottom):
 *
 *    main            repeats run_game until the player says no
 *    run_game        asks the questions (read_int), then
 *      |               find_repeat spots a world that repeats (oscillators)
 *      |               ask_load_world reads a world file (choice 11)
 *      |               setup_world places the chosen pattern
 *      |               print_summary shows the chosen settings
 *      |
 *      +-> loop:     sleep_ms -> step -> draw, again and again
 *      |               step   uses count_neighbours and the 3 rules
 *      |               draw   uses draw_two_cells and cell_color
 *      |
 *      +-> end:      print_results shows the results and calls draw_graph
 *                      ask_save_world offers to save the final world
 *
 *  Compile (Windows PowerShell or Linux):
 *      gcc life.c -o life -Wall -Wextra
 *  Run:
 *      Windows:  .\life.exe
 *      Linux:    ./life
 * ============================================================
 */

/* On Linux/Mac we need this line so that nanosleep() is available. */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>    /* printf, fgets, fflush            */
#include <errno.h>    /* errno, to spot numbers that are too big */
#include <stdlib.h>   /* rand, srand, strtol               */
#include <string.h>   /* strlen, strchr                    */
#include <time.h>     /* time() for a random seed          */
#include <signal.h>   /* signal, to notice Ctrl+C          */

/* ------------------------------------------------------------
 *  Small "platform" section.
 *  Windows and Linux sleep in different ways, so we write one
 *  function sleep_ms() and let the compiler pick the right code.
 *  #ifdef is checked BEFORE compiling (the preprocessor step).
 * ------------------------------------------------------------ */
#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static void sleep_ms(int ms)
{
    Sleep(ms);
}

/* Symbols like the half block need the UTF-8 text encoding.
 * We remember the old setting and put it back at the end.     */
static UINT old_code_page;

static void use_utf8(void)
{
    old_code_page = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
}

static void restore_code_page(void)
{
    SetConsoleOutputCP(old_code_page);
}

/* Old Windows consoles need permission to understand colour codes. */
static void enable_colors(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}
#else
static void sleep_ms(int ms)
{
    struct timespec t;
    t.tv_sec = ms / 1000;
    t.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&t, NULL);
}

static void use_utf8(void) { }            /* already UTF-8 */
static void restore_code_page(void) { }

static void enable_colors(void)
{
    /* Linux and Mac terminals already understand colour codes. */
}
#endif

/* ------------------------------------------------------------
 *  Settings you can change (try it!)
 * ------------------------------------------------------------ */
#define ROWS 44          /* height of the world (keep it even)     */
#define MAX_GENERATIONS 5000
#define GRAPH_WIDTH 60   /* size of the population graph           */
#define GRAPH_HEIGHT 8
#define COLS 80          /* width of the world                     */

/* Colours use ANSI codes: "\033[48;2;R;G;Bm" sets the background to
 * any red/green/blue mix (0-255 each). "\033[0m" resets to normal.
 * If your terminal shows strange symbols like "[48;2;", set
 * USE_COLOR to 0 and rebuild.                                    */
#define USE_COLOR 1

#define TRAIL_LENGTH 10  /* generations a dead cell keeps glowing */

#if USE_COLOR
#define TITLE_COLOR "\033[1;93m"          /* bold yellow text           */
#define FRAME_COLOR "\033[38;2;80;95;150m" /* soft blue text            */
#define RESET       "\033[0m"
#define TOP_LEFT     "╭"
#define TOP_RIGHT    "╮"
#define BOTTOM_LEFT  "╰"
#define BOTTOM_RIGHT "╯"
#define LINE         "─"
#define SIDE         "│"
#else
#define TITLE_COLOR ""
#define FRAME_COLOR ""
#define RESET       ""
#define TOP_LEFT     "+"
#define TOP_RIGHT    "+"
#define BOTTOM_LEFT  "+"
#define BOTTOM_RIGHT "+"
#define LINE         "-"
#define SIDE         "|"
#endif

/* ------------------------------------------------------------
 *  The world: two 2D arrays.
 *  grid[r][c] is 1 if the cell at row r, column c is alive.
 *  We need a second array because ALL cells must update at the
 *  same moment: we read from grid and write into next.
 * ------------------------------------------------------------ */
int grid[ROWS][COLS];
int next[ROWS][COLS];
int age[ROWS][COLS];     /* how many generations each cell has survived */
int trail[ROWS][COLS];   /* glow left behind by a cell that died        */

/* 0 = cells outside the grid are dead (walls).
 * 1 = the edges are joined: leave on the right, come back on the left. */
int wrap_edges = 0;

/* Running totals for the results: how many cells were born and how
 * many died over the whole run (run_game sets them to 0 each game). */
long long total_births = 0;
long long total_deaths = 0;

/* ------------------------------------------------------------
 *  Patterns, drawn as text. 'O' = alive, '.' = dead.
 *  A pattern is an array of strings (char pointers).
 * ------------------------------------------------------------ */
const char *GLIDER[] = {
    ".O.",
    "..O",
    "OOO",
};

const char *PULSAR[] = {
    "..OOO...OOO..",
    ".............",
    "O....O.O....O",
    "O....O.O....O",
    "O....O.O....O",
    "..OOO...OOO..",
    ".............",
    "..OOO...OOO..",
    "O....O.O....O",
    "O....O.O....O",
    "O....O.O....O",
    ".............",
    "..OOO...OOO..",
};

/* Discovered by Bill Gosper in 1970: it shoots a glider every 30 generations. */
const char *GLIDER_GUN[] = {
    "........................O...........",
    "......................O.O...........",
    "............OO......OO............OO",
    "...........O...O....OO............OO",
    "OO........O.....O...OO..............",
    "OO........O...O.OO....O.O...........",
    "..........O.....O.......O...........",
    "...........O...O....................",
    "............OO......................",
};

/* An "eater": a still pattern that swallows every glider that
 * hits it and then repairs itself. Without it, crashed gliders
 * pile up at the wall and eventually destroy the gun.          */
const char *EATER[] = {
    "OO..",
    "O.O.",
    "..O.",
    "..OO",
};

/* Only 5 cells, but it explodes into chaos for hundreds of generations. */
const char *R_PENTOMINO[] = {
    ".OO",
    "OO.",
    ".O.",
};

/* Lightweight spaceship (LWSS): flies straight to the right,
 * moving 2 cells every 4 generations.                          */
const char *SPACESHIP[] = {
    ".O..O",
    "O....",
    "O...O",
    "OOOO.",
};

/* Acorn: 7 cells that keep growing for over 5000 generations. */
const char *ACORN[] = {
    ".O.....",
    "...O...",
    "OO..OOO",
};

/* Diehard: it looks harmless, but it vanishes after exactly 130 generations. */
const char *DIEHARD[] = {
    "......O.",
    "OO......",
    ".O...OOO",
};

/* Pentadecathlon: a row of 10 cells turns into an oscillator that
 * repeats every 15 generations.                                    */
const char *PENTADECATHLON[] = {
    "OOOOOOOOOO",
};

/* Pi-heptomino: 7 cells that look like the letter pi. It grows for
 * 173 generations and then settles into a few small, still shapes. */
const char *PI_HEPTOMINO[] = {
    "OOO",
    "O.O",
    "O.O",
};

/* Small oscillators, the "garden" of choice 12. Each is placed on its own. */
const char *BLINKER[] = {     /* period 2 */
    "OOO",
};
const char *TOAD[] = {        /* period 2 */
    ".OOO",
    "OOO.",
};
const char *BEACON[] = {      /* period 2 */
    "OO..",
    "OO..",
    "..OO",
    "..OO",
};
const char *BLOCK[] = {       /* does not change at all */
    "OO",
    "OO",
};

/* A world read from a file waits here until setup_world copies it in. */
int loaded[ROWS][COLS];

/* Number of rows in a pattern = total size / size of one row. */
#define PATTERN_ROWS(p) ((int)(sizeof(p) / sizeof(p[0])))

/* ------------------------------------------------------------
 *  Set every cell to dead.
 * ------------------------------------------------------------ */
void clear_grid(void)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            grid[r][c] = 0;
            age[r][c] = 0;
            trail[r][c] = 0;
        }
    }
}

/* ------------------------------------------------------------
 *  Copy a text pattern into the grid, with its top-left corner
 *  at (top, left). Cells that would fall outside are skipped.
 * ------------------------------------------------------------ */
void place_pattern(const char *pattern[], int rows, int top, int left)
{
    for (int r = 0; r < rows; r++) {
        int len = (int)strlen(pattern[r]);
        for (int c = 0; c < len; c++) {
            int gr = top + r;
            int gc = left + c;
            if (gr >= 0 && gr < ROWS && gc >= 0 && gc < COLS) {
                grid[gr][gc] = (pattern[r][c] == 'O');
            }
        }
    }
}

/* ------------------------------------------------------------
 *  Fill the grid randomly. percent is the chance (0-100) that a
 *  cell starts alive, so 25 means about 1 cell in 4.
 * ------------------------------------------------------------ */
void random_fill(int percent)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            grid[r][c] = (rand() % 100 < percent);
        }
    }
}

/* ------------------------------------------------------------
 *  Count the live neighbours of cell (r, c).
 *  A cell has up to 8 neighbours:
 *
 *      (r-1,c-1) (r-1,c) (r-1,c+1)
 *      (r,  c-1)  [cell] (r,  c+1)
 *      (r+1,c-1) (r+1,c) (r+1,c+1)
 *
 *  Cells outside the grid count as dead, unless wrap_edges is on.
 *  Then % (remainder) brings us back in on the opposite side:
 *  (21 + 1) % 22 is 0. We add ROWS first because in C,
 *  -1 % 22 is -1, which is not a valid array index.
 * ------------------------------------------------------------ */
int count_neighbours(int r, int c)
{
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) {
                continue;                 /* don't count the cell itself */
            }
            int nr = r + dr;
            int nc = c + dc;
            if (wrap_edges) {
                nr = (nr + ROWS) % ROWS;
                nc = (nc + COLS) % COLS;
            }
            if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS) {
                count += grid[nr][nc];
            }
        }
    }
    return count;
}

/* ------------------------------------------------------------
 *  Work out the next generation using the 3 rules.
 *  Returns 1 if anything changed, 0 if the world is frozen.
 * ------------------------------------------------------------ */
int step(void)
{
    int changed = 0;

    /* 1) Calculate every new cell into next[][] */
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int n = count_neighbours(r, c);
            if (grid[r][c] == 1) {
                next[r][c] = (n == 2 || n == 3);   /* survive? */
            } else {
                next[r][c] = (n == 3);             /* born?    */
            }
        }
    }

    /* 2) Copy next[][] back into grid[][] and notice changes */
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (grid[r][c] != next[r][c]) {
                changed = 1;
            }
            if (!grid[r][c] && next[r][c]) {
                total_births++;       /* dead -> alive */
            } else if (grid[r][c] && !next[r][c]) {
                total_deaths++;       /* alive -> dead */
            }
            if (grid[r][c] && next[r][c]) {
                age[r][c]++;          /* survived: one generation older */
            } else {
                age[r][c] = 0;        /* just born, or dead             */
            }
            if (grid[r][c] && !next[r][c]) {
                trail[r][c] = TRAIL_LENGTH;   /* just died: start glowing */
            } else if (trail[r][c] > 0) {
                trail[r][c]--;                /* the glow fades away      */
            }
            grid[r][c] = next[r][c];
        }
    }
    return changed;
}

/* ------------------------------------------------------------
 *  Count how many cells are alive right now.
 * ------------------------------------------------------------ */
int count_alive(void)
{
    int alive = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            alive += grid[r][c];
        }
    }
    return alive;
}

/* ------------------------------------------------------------
 *  Spotting a repeating world.
 *  Many worlds end up as oscillators (like the pulsar) that return
 *  to the same picture again and again. We keep copies of the last
 *  MAX_PERIOD worlds, and each generation we compare the new world
 *  with them. If it matches the world from p generations ago, the
 *  world repeats every p generations.
 * ------------------------------------------------------------ */
#define MAX_PERIOD 30

unsigned char recent[MAX_PERIOD][ROWS][COLS];

/* Call once per generation, with gen = the generation number.
 * Returns the period (2 to MAX_PERIOD) if the world just repeated an
 * earlier one, or 0 if not. Period 1 (a frozen world) is already
 * noticed by step(), so we start at 2.                              */
int find_repeat(int gen)
{
    int period = 0;

    for (int p = 2; p <= MAX_PERIOD && p <= gen && period == 0; p++) {
        int same = 1;
        int slot = (gen - p) % MAX_PERIOD;
        for (int r = 0; r < ROWS && same; r++) {
            for (int c = 0; c < COLS; c++) {
                if (recent[slot][r][c] != grid[r][c]) {
                    same = 0;
                    break;
                }
            }
        }
        if (same) {
            period = p;
        }
    }

    /* Remember this world. It overwrites the one from MAX_PERIOD ago,
     * which we have just compared with anyway.                        */
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            recent[gen % MAX_PERIOD][r][c] = (unsigned char)grid[r][c];
        }
    }
    return period;
}

/* A colour is 3 numbers, so we group them in a struct. */
typedef struct {
    int r, g, b;
} Color;

const Color BACKGROUND = {  14,  17,  30 };   /* dark navy    */
const Color TRAIL_GLOW = { 110,  35, 105 };   /* dim purple   */
const Color NEWBORN    = { 255, 244, 170 };   /* pale yellow  */
const Color YOUNG      = {  70, 230, 120 };   /* bright green */
const Color ADULT      = {  30, 165, 215 };   /* sky blue     */
const Color OLD        = {  75,  85, 215 };   /* indigo       */

/* ------------------------------------------------------------
 *  Mix two colours. part = 0 gives a, part = total gives b,
 *  and anything in between gives a smooth blend.
 * ------------------------------------------------------------ */
Color mix(Color a, Color b, int part, int total)
{
    Color m;
    m.r = a.r + (b.r - a.r) * part / total;
    m.g = a.g + (b.g - a.g) * part / total;
    m.b = a.b + (b.b - a.b) * part / total;
    return m;
}

/* ------------------------------------------------------------
 *  Choose the colour of cell (r, c) from its age or its trail.
 * ------------------------------------------------------------ */
Color cell_color(int r, int c)
{
    int a = age[r][c];

    if (!grid[r][c]) return mix(BACKGROUND, TRAIL_GLOW, trail[r][c], TRAIL_LENGTH);
    if (a < 4)       return mix(NEWBORN, YOUNG, a, 4);
    if (a < 20)      return mix(YOUNG, ADULT, a - 4, 16);
    if (a < 60)      return mix(ADULT, OLD, a - 20, 40);
    return OLD;
}

/* ------------------------------------------------------------
 *  Draw two cells, (r, c) and the one below it, in ONE character.
 *  A character is twice as tall as it is wide, so each half is a
 *  neat square. The symbol "▀" fills only the top half:
 *  its text colour (38) paints the top cell and
 *  its background colour (48) paints the bottom cell.
 * ------------------------------------------------------------ */
void draw_two_cells(int r, int c)
{
    if (USE_COLOR) {
        Color top = cell_color(r, c);
        Color low = cell_color(r + 1, c);
        printf("\033[38;2;%d;%d;%d;48;2;%d;%d;%dm▀",
               top.r, top.g, top.b, low.r, low.g, low.b);
    } else {
        /* index 0 = both dead, 1 = top alive, 2 = bottom alive, 3 = both */
        printf("%c", " '.:"[grid[r][c] + 2 * grid[r + 1][c]]);
    }
}

/* Change only the text colour. Does nothing in plain mode. */
void set_text_color(Color k)
{
    if (USE_COLOR) printf("\033[38;2;%d;%d;%dm", k.r, k.g, k.b);
}

/* ------------------------------------------------------------
 *  Draw one horizontal border line with the given corners.
 * ------------------------------------------------------------ */
void draw_border(const char *left, const char *right)
{
    printf(FRAME_COLOR "%s", left);
    for (int c = 0; c < COLS; c++) printf(LINE);
    printf("%s" RESET "\n", right);
}

/* ------------------------------------------------------------
 *  Draw a progress bar that blends from green to indigo.
 * ------------------------------------------------------------ */
void draw_progress(int done, int total)
{
    int width = COLS - 5;
    int filled = done * width / total;

    printf(" ");
    for (int i = 0; i < width; i++) {
        if (i < filled) {
            set_text_color(mix(YOUNG, OLD, i, width));
            printf(USE_COLOR ? "━" : "#");
        } else {
            set_text_color(mix(BACKGROUND, OLD, 1, 3));
            printf(USE_COLOR ? "━" : ".");
        }
    }
    printf(RESET " %3d%%\n", done * 100 / total);
}

/* ------------------------------------------------------------
 *  Explain what the colours mean.
 * ------------------------------------------------------------ */
void draw_legend(void)
{
    if (!USE_COLOR) return;
    set_text_color(NEWBORN);    printf(" ■ born   ");
    set_text_color(YOUNG);      printf("■ young   ");
    set_text_color(ADULT);      printf("■ adult   ");
    set_text_color(OLD);        printf("■ old   ");
    set_text_color(mix(TRAIL_GLOW, NEWBORN, 1, 3)); printf("■ just died");
    printf(RESET "\n");
}

/* ------------------------------------------------------------
 *  Draw the world with a border around it.
 *  "\033[H" moves the cursor to the top-left corner, so each
 *  frame is drawn over the previous one (an animation!).
 * ------------------------------------------------------------ */
void draw(int generation, int total, const char *name)
{
    printf("\033[H");
    printf(TITLE_COLOR " %-22s" RESET "  Generation %4d / %-4d   Alive %4d \n",
           name, generation, total, count_alive());

    draw_border(TOP_LEFT, TOP_RIGHT);

    for (int r = 0; r < ROWS; r += 2) {      /* two rows at a time */
        printf(FRAME_COLOR SIDE RESET);
        for (int c = 0; c < COLS; c++) {
            draw_two_cells(r, c);
        }
        printf(RESET FRAME_COLOR SIDE RESET "\n");
    }

    draw_border(BOTTOM_LEFT, BOTTOM_RIGHT);
    draw_progress(generation, total);
    draw_legend();

    fflush(stdout);   /* push the whole frame to the screen at once */
}

/* ------------------------------------------------------------
 *  Ask the user for a whole number between min and max.
 *  Pressing Enter on an empty line picks the default.
 *  We read a whole line with fgets (safer than scanf) and then
 *  check it carefully with strtol:
 *    - "12abc", "3.5" and "1 2" are rejected (leftover text)
 *    - huge numbers are rejected (errno becomes ERANGE)
 *    - a line that is too long for the buffer is thrown away,
 *      so its leftover part is not read as the next answer
 * ------------------------------------------------------------ */
int read_int(const char *question, int min, int max, int def)
{
    char line[64];

    while (1) {
        printf("%s [%d-%d, Enter = %d]: ", question, min, max, def);
        fflush(stdout);

        if (fgets(line, sizeof line, stdin) == NULL) {
            return def;                       /* input ended: use default */
        }

        /* No newline in the line means it was longer than the buffer.
         * Read and drop the rest of it, then ask again.              */
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("  That line is too long.\n");
            continue;
        }

        char *end;
        errno = 0;
        long value = strtol(line, &end, 10);

        if (end == line) {
            /* No digits found. An empty or blank line means default. */
            while (*end == ' ' || *end == '\t' || *end == '\r') end++;
            if (*end == '\n' || *end == '\0') {
                return def;
            }
        } else {
            /* Only spaces may follow the number. */
            while (*end == ' ' || *end == '\t' || *end == '\r') end++;
            if ((*end == '\n' || *end == '\0') && errno != ERANGE
                && value >= min && value <= max) {
                return (int)value;
            }
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* ------------------------------------------------------------
 *  Ask for a line of text, such as a file name. Returns 1 if the
 *  player typed something, 0 if they just pressed Enter (or the
 *  input ended). A line that is too long is thrown away, like in
 *  read_int, and we ask again.
 * ------------------------------------------------------------ */
int read_text(const char *question, char *text, int size)
{
    while (1) {
        printf("%s", question);
        fflush(stdout);

        if (fgets(text, size, stdin) == NULL) {
            text[0] = '\0';
            return 0;
        }
        if (strchr(text, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("  That line is too long.\n");
            continue;
        }

        /* Cut off the newline (and a Windows '\r') at the end. */
        text[strcspn(text, "\r\n")] = '\0';
        return text[0] != '\0';
    }
}

/* Number of live cells in every generation, for the graph. */
int history[MAX_GENERATIONS + 1];

/* ------------------------------------------------------------
 *  Draw a bar graph of history[0] to history[count - 1].
 *  A long run doesn't fit on the screen, so each column shows
 *  the average of a small group of generations.
 * ------------------------------------------------------------ */
void draw_graph(int count, int peak)
{
    int width = count < GRAPH_WIDTH ? count : GRAPH_WIDTH;
    int average[GRAPH_WIDTH];

    for (int x = 0; x < width; x++) {
        int start = x * count / width;
        int end = (x + 1) * count / width;
        int sum = 0;
        for (int i = start; i < end; i++) {
            sum += history[i];
        }
        average[x] = sum / (end - start);
    }

    /* Symbols that fill none, half or all of a character, so the
     * bars are twice as smooth as with whole characters.        */
    const char *BLOCKS[] = { " ", "▄", "█" };

    printf("\n Population over time:\n");
    for (int row = GRAPH_HEIGHT; row >= 1; row--) {      /* top to bottom */
        if (row == GRAPH_HEIGHT) printf(" %4d " SIDE, peak);
        else                     printf("      " SIDE);

        set_text_color(mix(OLD, YOUNG, row - 1, GRAPH_HEIGHT - 1));
        for (int x = 0; x < width; x++) {
            /* bar height in halves, then the part inside this row */
            int halves = average[x] * GRAPH_HEIGHT * 2 / peak;
            int part = halves - (row - 1) * 2;
            if (part < 0) part = 0;
            if (part > 2) part = 2;
            if (USE_COLOR) printf("%s", BLOCKS[part]);
            else           printf("%c", part > 0 ? '#' : ' ');
        }
        printf(RESET "\n");
    }
    printf("    0 " BOTTOM_LEFT);
    for (int x = 0; x < width; x++) printf(LINE);
    printf("\n       generation 0 to %d\n", count - 1);
}

/* Ctrl+C normally kills the program at once. Instead we only set
 * this flag, and the main loop sees it and finishes politely.
 * volatile tells the compiler the value can change at any moment. */
volatile sig_atomic_t stop_requested = 0;

void handle_ctrl_c(int sig)
{
    (void)sig;                 /* we don't need the signal number */
    stop_requested = 1;
}

/* ------------------------------------------------------------
 *  Print the title and the list of patterns to choose from.
 * ------------------------------------------------------------ */
void show_menu(void)
{
    printf(TITLE_COLOR "\n  ==== LIFE IN THE TERMINAL ====\n\n" RESET);
    printf("  1. Random soup     (chaos that settles down)\n");
    printf("  2. Glider          (5 cells that walk)\n");
    printf("  3. Pulsar          (an oscillator that breathes)\n");
    printf("  4. Glider gun      (a machine that shoots gliders at an eater)\n");
    printf("  5. R-pentomino     (5 cells that explode)\n");
    printf("  6. Spaceship       (flies straight; try it with joined edges)\n");
    printf("  7. Acorn           (7 cells that grow for thousands of generations)\n");
    printf("  8. Diehard         (looks harmless, vanishes after 130 generations)\n");
    printf("  9. Pentadecathlon  (a row of 10 cells that turns into an oscillator)\n");
    printf("  10. Pi-heptomino   (7 cells that grow, then settle down)\n");
    printf("  11. From a file    (a world you saved earlier)\n");
    printf("  12. Oscillator garden (blinker, toad, beacon and a block side by side)\n\n");
}

/* ------------------------------------------------------------
 *  Start from an empty world and place the chosen pattern.
 *  The last two numbers of place_pattern are its top row and
 *  left column. Returns the name to show above the world.
 * ------------------------------------------------------------ */
const char *setup_world(int choice, int soup_percent)
{
    const char *name = "";
    clear_grid();

    switch (choice) {
    case 1:
        random_fill(soup_percent);
        name = "Random soup";
        break;
    case 2:
        place_pattern(GLIDER, PATTERN_ROWS(GLIDER), 1, 1);
        name = "Glider";
        break;
    case 3:
        place_pattern(PULSAR, PATTERN_ROWS(PULSAR), 15, 33);
        name = "Pulsar";
        break;
    case 4:
        place_pattern(GLIDER_GUN, PATTERN_ROWS(GLIDER_GUN), 2, 8);
        place_pattern(EATER, PATTERN_ROWS(EATER), 37, 57);
        name = "Gosper glider gun";
        break;
    case 6:
        place_pattern(SPACESHIP, PATTERN_ROWS(SPACESHIP), 20, 2);
        name = "Spaceship";
        break;
    case 7:
        place_pattern(ACORN, PATTERN_ROWS(ACORN), 20, 36);
        name = "Acorn";
        break;
    case 8:
        place_pattern(DIEHARD, PATTERN_ROWS(DIEHARD), 20, 36);
        name = "Diehard";
        break;
    case 9:
        place_pattern(PENTADECATHLON, PATTERN_ROWS(PENTADECATHLON), 22, 35);
        name = "Pentadecathlon";
        break;
    case 11:
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                grid[r][c] = loaded[r][c];
            }
        }
        name = "World from a file";
        break;
    case 12:
        place_pattern(BLINKER, PATTERN_ROWS(BLINKER), 22, 15);
        place_pattern(TOAD, PATTERN_ROWS(TOAD), 21, 30);
        place_pattern(BEACON, PATTERN_ROWS(BEACON), 20, 46);
        place_pattern(BLOCK, PATTERN_ROWS(BLOCK), 21, 62);
        name = "Oscillator garden";
        break;
    case 10:
        place_pattern(PI_HEPTOMINO, PATTERN_ROWS(PI_HEPTOMINO), 20, 39);
        name = "Pi-heptomino";
        break;
    default:
        place_pattern(R_PENTOMINO, PATTERN_ROWS(R_PENTOMINO), 20, 39);
        name = "R-pentomino";
        break;
    }

    return name;
}

/* ------------------------------------------------------------
 *  Show the chosen settings in a few lines, so the player can
 *  check them before the screen is cleared for the animation.
 * ------------------------------------------------------------ */
void print_summary(const char *name, int soup_percent, int seed,
                   int generations, int delay)
{
    printf("\n  Your settings:\n");
    if (strcmp(name, "Random soup") == 0) {
        printf("    Pattern:      %s (%d%% alive)\n", name, soup_percent);
        printf("    Seed:         %d (type it next time to repeat this soup)\n", seed);
    } else {
        printf("    Pattern:      %s\n", name);
    }
    printf("    Generations:  %d\n", generations);
    printf("    Delay:        %d ms (about %.1f seconds in total)\n",
           delay, generations * delay / 1000.0);
    printf("    Edges:        %s\n", wrap_edges ? "joined" : "not joined");
    printf("  Starting... (press Ctrl+C to stop early)\n");
    fflush(stdout);
    sleep_ms(1500);                /* time to read it */
}

/* ------------------------------------------------------------
 *  Say how many cells are alive during one full loop of a repeating
 *  world: the smallest and the biggest number in history[] over the
 *  last "period" generations up to and including gen.
 * ------------------------------------------------------------ */
void print_cycle_population(int gen, int period)
{
    int low = history[gen];
    int high = history[gen];
    for (int i = gen - period + 1; i <= gen; i++) {
        if (history[i] < low) low = history[i];
        if (history[i] > high) high = history[i];
    }
    if (low == high) {
        printf(" During the loop, %d cells are alive each generation.\n", low);
    } else {
        printf(" During the loop, between %d and %d cells are alive.\n", low, high);
    }
}

/* ------------------------------------------------------------
 *  Say why the run stopped, then show peak population and graph.
 *  (When the world froze or died out, main already said so.)
 * ------------------------------------------------------------ */
void print_results(int gen, int frozen, int peak, int peak_gen)
{
    if (stop_requested) {
        printf("\n Stopped at generation %d. %d cells are still alive.\n",
               gen, count_alive());
    } else if (!frozen) {
        printf("\n Finished %d generations. %d cells are still alive.\n",
               gen, count_alive());
    }
    printf(" Peak population: %d cells at generation %d.\n", peak, peak_gen);

    /* Average = total of all generations / number of generations.
     * long long, because 5000 generations x 3520 cells is a big total. */
    long long total = 0;
    int lowest = history[0];
    for (int i = 0; i <= gen; i++) {
        total += history[i];
        if (history[i] < lowest) {
            lowest = history[i];
        }
    }
    printf(" Average population: %.1f cells over %d generations.\n",
           (double)total / (gen + 1), gen + 1);
    printf(" Lowest population: %d cells.\n", lowest);
    printf(" Births: %lld cells were born and %lld cells died.\n",
           total_births, total_deaths);

    /* age[][] counts how long each live cell has survived, so the
     * biggest number in it belongs to the oldest cell.            */
    int oldest = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (grid[r][c] && age[r][c] > oldest) {
                oldest = age[r][c];
            }
        }
    }
    if (oldest > 0) {
        printf(" Oldest cell alive at the end: %d generations old.\n", oldest);
    }
    draw_graph(gen + 1, peak);
}

/* ------------------------------------------------------------
 *  Write the world to a plain text file, one line per row:
 *  'O' = alive, '.' = dead (the same letters as the patterns
 *  above). Lines that start with '#' are comments.
 *  Returns 1 if it worked, 0 if the file could not be written.
 * ------------------------------------------------------------ */
int save_world(const char *filename)
{
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        return 0;
    }

    fprintf(f, "# Life in the terminal: world of %d x %d cells\n", COLS, ROWS);
    fprintf(f, "# O = alive, . = dead\n");
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            fputc(grid[r][c] ? 'O' : '.', f);
        }
        fputc('\n', f);
    }

    /* fclose can fail too (for example when the disk is full). */
    return fclose(f) == 0;
}

/* ------------------------------------------------------------
 *  Read a world file (the format save_world writes) into loaded[][].
 *    - Lines that start with '#' are comments, empty lines are skipped.
 *    - Every other line is one row: 'O' = alive, '.' = dead.
 *  A world smaller than 80 x 44 is placed in the middle.
 *  Nothing is trusted: the file is checked as we read it, and if
 *  anything is wrong we print a clear message and return 0, so the
 *  program never writes outside the arrays. Returns 1 when it worked.
 * ------------------------------------------------------------ */
int load_world(const char *filename)
{
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        printf("  Could not open %s (%s).\n", filename, strerror(errno));
        return 0;
    }

    /* rows[] holds the rows of the file until we know they are all fine.
     * The line buffer is bigger than a row, so a too-wide line is seen. */
    static char rows[ROWS][COLS + 1];
    char line[256];
    int row_count = 0;
    int widest = 0;
    int line_number = 0;
    int ok = 1;

    while (ok && fgets(line, sizeof line, f) != NULL) {
        line_number++;

        if (strchr(line, '\n') == NULL && !feof(f)) {
            printf("  Line %d is far too long for a world row (the most is %d cells).\n",
                   line_number, COLS);
            ok = 0;
            break;
        }

        /* Drop the newline, a Windows '\r' and spaces at the end. */
        int len = (int)strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'
                           || line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = '\0';
        }

        if (len == 0 || line[0] == '#') {
            continue;                        /* blank line or comment */
        }
        if (row_count == ROWS) {
            printf("  The world has more than %d rows (line %d). The most is %d.\n",
                   ROWS, line_number, ROWS);
            ok = 0;
        } else if (len > COLS) {
            printf("  Line %d has %d cells, but a row can have at most %d.\n",
                   line_number, len, COLS);
            ok = 0;
        } else {
            for (int c = 0; c < len; c++) {
                if (line[c] != 'O' && line[c] != '.') {
                    printf("  Line %d, column %d: found '%c'. Only O (alive) and . (dead) are allowed.\n",
                           line_number, c + 1, (line[c] >= ' ' && line[c] <= '~') ? line[c] : '?');
                    ok = 0;
                    break;
                }
            }
            if (ok) {
                strcpy(rows[row_count++], line);
                if (len > widest) widest = len;
            }
        }
    }

    if (ok && ferror(f)) {
        printf("  Could not read %s. Is it really a text file?\n", filename);
        ok = 0;
    }
    fclose(f);
    if (!ok) {
        return 0;
    }
    if (row_count == 0) {
        printf("  %s has no world in it (no rows of O and .).\n", filename);
        return 0;
    }

    /* Everything is fine: copy the rows into the middle of loaded[][]. */
    int top = (ROWS - row_count) / 2;
    int left = (COLS - widest) / 2;
    int alive = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            loaded[r][c] = 0;
        }
    }
    for (int r = 0; r < row_count; r++) {
        for (int c = 0; rows[r][c] != '\0'; c++) {
            loaded[top + r][left + c] = (rows[r][c] == 'O');
            alive += loaded[top + r][left + c];
        }
    }
    if (alive == 0) {
        printf("  %s has no live cells, so nothing would happen.\n", filename);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------
 *  Ask which file to load. Enter gives up. Returns 1 when a
 *  world was loaded.
 * ------------------------------------------------------------ */
int ask_load_world(void)
{
    char filename[100];

    while (1) {
        if (!read_text("  File to load (Enter = use the glider gun instead): ",
                       filename, sizeof filename)) {
            return 0;
        }
        if (load_world(filename)) {
            return 1;
        }
        printf("  Please try another file.\n");
    }
}

/* ------------------------------------------------------------
 *  Offer to save the final world. Enter means no thanks.
 * ------------------------------------------------------------ */
void ask_save_world(void)
{
    char filename[100];

    if (!read_text("\n  Save the final world to a file? (file name, Enter = no): ",
                   filename, sizeof filename)) {
        return;
    }
    if (save_world(filename)) {
        printf("  Saved the world (%d cells alive) to %s\n", count_alive(), filename);
    } else {
        printf("  Sorry, could not write %s. Is the name valid and the folder writable?\n",
               filename);
    }
}

/* ------------------------------------------------------------
 *  One complete game: ask the questions, run the simulation and
 *  show the results. main calls this again if the player wants
 *  to play again, so everything is set up fresh each time.
 * ------------------------------------------------------------ */
void run_game(void)
{
    stop_requested = 0;            /* forget an earlier Ctrl+C */
    total_births = 0;              /* and the totals of the last game */
    total_deaths = 0;

    show_menu();

    /* 1) Ask the player what to run. The last number is the default. */
    int choice = read_int("  Pick a pattern", 1, 12, 4);
    int soup_percent = 25;
    int seed = 0;                  /* 0 = a different soup every time */
    if (choice == 1) {
        soup_percent = read_int("  How crowded is the soup (% alive)", 1, 100, 25);
        seed = read_int("  Seed to repeat a soup (0 = random)", 0, 999999, 0);
    }
    if (choice == 11 && !ask_load_world()) {
        choice = 4;                /* no file: fall back to the glider gun */
    }
    int generations = read_int("  How many generations", 10, MAX_GENERATIONS, 300);
    int delay = read_int("  Delay between frames in ms", 10, 1000, 80);
    wrap_edges = read_int("  Join the edges? (0 = no, 1 = yes)", 0, 1, 0);
    int stop_on_repeat = read_int("  Stop when the world repeats? (0 = no, 1 = yes)", 0, 1, 0);

    /* 2) Start from an empty world and place the chosen pattern.
     *    The same seed always gives the same soup, so a run you liked
     *    can be played again. */
    if (seed == 0) {
        /* No seed typed: make one from the clock, so it can be shown
         * and typed in later to get the same soup again.            */
        seed = (int)(time(NULL) % 999999) + 1;
    }
    srand((unsigned)seed);
    const char *name = setup_world(choice, soup_percent);

    /* 3) Show the settings, then get the screen ready. */
    print_summary(name, soup_percent, seed, generations, delay);
    /* Ctrl+C only means "finish politely" during the animation. At a
     * question it keeps its normal job of ending the program, and a
     * Ctrl+C typed earlier can no longer stop the next run at once. */
    stop_requested = 0;
    signal(SIGINT, handle_ctrl_c);
    printf("\033[2J");             /* clear the whole screen once */
    printf("\033[?25l");           /* hide the blinking cursor    */

    int gen = 0;
    int frozen = 0;
    int peak = count_alive();      /* most cells alive at once...  */
    int peak_gen = 0;              /* ...and when that happened    */
    history[0] = peak;
    int period = 0;                /* how often the world repeats, 0 = not yet */
    int repeat_gen = 0;            /* generation where we first noticed it     */
    find_repeat(0);                /* remember the starting world */
    draw(gen, generations, name);

    /* 4) The main loop: wait, update the world, draw it, repeat. */
    while (gen < generations && !stop_requested) {
        sleep_ms(delay);
        int changed = step();
        gen++;
        draw(gen, generations, name);

        int alive = count_alive();
        history[gen] = alive;
        if (alive > peak) {
            peak = alive;
            peak_gen = gen;
        }

        if (alive == 0) {
            printf("\n Everything died at generation %d.\n", gen);
            frozen = 1;
            break;
        }
        if (!changed) {
            printf("\n The world froze (nothing changes) at generation %d.\n", gen);
            frozen = 1;
            break;
        }
        int found = find_repeat(gen);
        if (found > 0 && period == 0) {
            period = found;
            repeat_gen = gen;
            if (stop_on_repeat) {
                printf("\n The world repeats every %d generations (seen at generation %d).\n",
                       period, gen);
                print_cycle_population(gen, period);
                frozen = 1;
                break;
            }
        }
    }

    signal(SIGINT, SIG_DFL);       /* Ctrl+C ends the program again */

    /* 5) Say why we stopped, then show the results. */
    if (period > 0 && !stop_on_repeat) {
        printf("\n The world began repeating every %d generations at generation %d.\n",
               period, repeat_gen);
        print_cycle_population(gen, period);
    }
    print_results(gen, frozen, peak, peak_gen);
    printf("\033[0m");             /* reset colours, just in case */
    printf("\033[?25h");           /* show the cursor again       */
    fflush(stdout);

    ask_save_world();
}

int main(void)
{
    /* Full buffering: printf collects text and only shows it on
     * fflush(). That stops the animation from flickering.        */
    static char out_buffer[1 << 18];
    setvbuf(stdout, out_buffer, _IOFBF, sizeof out_buffer);

    enable_colors();
    use_utf8();

    /* Play again until the player says no. Pressing Enter (or the
     * input ending) means no, so the program always ends.         */
    int again;
    do {
        run_game();
        again = read_int("\n  Play again? (0 = no, 1 = yes)", 0, 1, 0);
    } while (again == 1);

    printf("\n  Thanks for playing!\n");
    restore_code_page();
    return 0;
}
