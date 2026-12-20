/*
 * Quiz: a multiple choice quiz in the terminal.
 *
 * A few built-in C questions, each with 4 answers, or questions read
 * from a text file (see questions.txt). The program asks them one by
 * one, says whether each answer is right and shows the score and a mark
 * out of 10 at the end. The questions and the answers are shuffled each
 * time. Give a seed number to get the same order again.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra quiz.c -o quiz
 *     ./quiz                    (Windows PowerShell: .\quiz.exe)
 *     ./quiz questions.txt      to use the questions in a file
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define MAX_QUESTIONS 50
#define CHOICES 4
#define TEXT_SIZE 120            /* longest question or answer, with the \0 */
#define LINE_SIZE 700
#define SCORE_FILE "quiz_scores.txt"
#define MAX_SCORES 5             /* the best 5 are kept */
#define NAME_SIZE 21

typedef struct {
    char text[TEXT_SIZE];
    char choice[CHOICES][TEXT_SIZE];
    int correct;                 /* 0 to 3: which choice is right */
} Question;

typedef struct {
    char name[NAME_SIZE];
    int score;                   /* questions right */
    int asked;                   /* questions asked */
} Entry;

/* The built-in questions, in a form that can be written down simply. */
typedef struct {
    const char *text;
    const char *choice[CHOICES];
    int correct;
} Builtin;

static const Builtin BUILTIN[] = {
    {"Which symbol gives the address of a variable?",
     {"*", "&", "#", "%"}, 1},
    {"What does sizeof(char) always give?",
     {"1", "2", "4", "It depends on the computer"}, 0},
    {"Which function reads a whole line safely?",
     {"gets", "scanf(\"%s\")", "fgets", "getch"}, 2},
    {"What is 7 / 2 for two int values?",
     {"3.5", "3", "4", "2"}, 1},
    {"Which header declares printf?",
     {"<stdlib.h>", "<string.h>", "<math.h>", "<stdio.h>"}, 3},
    {"What does malloc return when there is no memory?",
     {"0 bytes", "NULL", "-1", "It stops the program"}, 1},
    {"How do you write the last element of int a[5]?",
     {"a[5]", "a[4]", "a[-1]", "a(4)"}, 1},
    {"Which loop always runs its body at least once?",
     {"for", "while", "do ... while", "if"}, 2},
};
#define BUILTIN_COUNT ((int)(sizeof BUILTIN / sizeof BUILTIN[0]))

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

/* Ask for a choice a, b, c or d (capitals are fine). Returns 0 to 3. */
int ask_choice(void)
{
    char line[100];
    while (1) {
        read_line("Your answer (a, b, c or d): ", line, sizeof line);
        if (line[0] != '\0' && line[1] == '\0') {
            char ch = line[0];
            if (ch >= 'A' && ch <= 'D') {
                ch = (char)(ch - 'A' + 'a');
            }
            if (ch >= 'a' && ch <= 'd') {
                return ch - 'a';
            }
        }
        printf("  Please type just a, b, c or d.\n");
    }
}

/* Ask one question. Returns 1 if the answer was right. */
int ask_question(int number, int total, const Question *q)
{
    printf("\nQuestion %d of %d: %s\n", number, total, q->text);
    for (int i = 0; i < CHOICES; i++) {
        printf("  %c) %s\n", 'a' + i, q->choice[i]);
    }
    int answer = ask_choice();
    if (answer == q->correct) {
        printf("  Correct!\n");
        return 1;
    }
    printf("  Not quite. The answer is %c) %s.\n", 'a' + q->correct, q->choice[q->correct]);
    return 0;
}

/* A random number from 0 to n - 1. */
int random_below(int n)
{
    return (int)((double)rand() / ((double)RAND_MAX + 1.0) * n);
}

/* Put the questions in a random order. Going from the end, each place
 * gets one of the questions that are left (a Fisher-Yates shuffle), so
 * every order is equally likely. */
void shuffle_questions(Question list[], int count)
{
    for (int i = count - 1; i > 0; i--) {
        int j = random_below(i + 1);
        Question spare = list[i];
        list[i] = list[j];
        list[j] = spare;
    }
}

/* Shuffle the 4 answers of one question and keep track of the right one. */
void shuffle_choices(Question *q)
{
    for (int i = CHOICES - 1; i > 0; i--) {
        int j = random_below(i + 1);
        char spare[TEXT_SIZE];
        memcpy(spare, q->choice[i], TEXT_SIZE);
        memcpy(q->choice[i], q->choice[j], TEXT_SIZE);
        memcpy(q->choice[j], spare, TEXT_SIZE);
        if (q->correct == i) {
            q->correct = j;
        } else if (q->correct == j) {
            q->correct = i;
        }
    }
}

/* Ask for a whole number between min and max. Enter gives the default. */
long ask_whole(const char *question, long min, long max, long default_value)
{
    char line[100];
    long value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%ld %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %ld to %ld, or press Enter for %ld.\n",
               min, max, default_value);
    }
}

/* Copy the built-in questions into the list. Returns how many. */
int use_builtin(Question list[])
{
    for (int i = 0; i < BUILTIN_COUNT; i++) {
        snprintf(list[i].text, TEXT_SIZE, "%s", BUILTIN[i].text);
        for (int c = 0; c < CHOICES; c++) {
            snprintf(list[i].choice[c], TEXT_SIZE, "%s", BUILTIN[i].choice[c]);
        }
        list[i].correct = BUILTIN[i].correct;
    }
    return BUILTIN_COUNT;
}

/* Remove spaces, tabs and a \r from both ends of a piece of text. */
void trim(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
    size_t start = 0;
    while (s[start] == ' ' || s[start] == '\t') {
        start++;
    }
    memmove(s, s + start, strlen(s + start) + 1);
}

/* Read one line of the file: question|a|b|c|d|letter
 * Returns 1 and fills *q if the line is good. Otherwise returns 0 and
 * puts what is wrong in error. */
int parse_question(char *line, Question *q, char *error, size_t error_size)
{
    char *part[CHOICES + 2];
    int count = 0;
    char *p = line;
    while (count < CHOICES + 2) {
        part[count++] = p;
        char *bar = strchr(p, '|');
        if (bar == NULL) {
            break;
        }
        if (count == CHOICES + 2) {
            count++;              /* one | too many */
            break;
        }
        *bar = '\0';
        p = bar + 1;
    }
    if (count != CHOICES + 2) {
        snprintf(error, error_size, "it needs a question, 4 answers and the right letter, split by |");
        return 0;
    }
    for (int i = 0; i < CHOICES + 2; i++) {
        trim(part[i]);
    }
    for (int i = 0; i < CHOICES + 1; i++) {
        if (part[i][0] == '\0') {
            snprintf(error, error_size, i == 0 ? "the question is empty" : "answer %c is empty", 'a' + i - 1);
            return 0;
        }
        if (strlen(part[i]) >= TEXT_SIZE) {
            snprintf(error, error_size, "%s is longer than %d characters",
                     i == 0 ? "the question" : "an answer", TEXT_SIZE - 1);
            return 0;
        }
    }
    char letter = part[CHOICES + 1][0];
    if (letter >= 'A' && letter <= 'D') {
        letter = (char)(letter - 'A' + 'a');
    }
    if (part[CHOICES + 1][1] != '\0' || letter < 'a' || letter > 'd') {
        snprintf(error, error_size, "the right answer must be a, b, c or d");
        return 0;
    }
    snprintf(q->text, TEXT_SIZE, "%s", part[0]);
    for (int c = 0; c < CHOICES; c++) {
        snprintf(q->choice[c], TEXT_SIZE, "%s", part[c + 1]);
    }
    q->correct = letter - 'a';
    return 1;
}

/* Read questions from a file. Lines that start with # and empty lines
 * are skipped, and a bad line is reported and skipped. Returns how many
 * questions were read, or -1 if the file cannot be opened. */
int load_questions(const char *name, Question list[], int max)
{
    FILE *f = fopen(name, "r");
    if (f == NULL) {
        return -1;
    }
    char line[LINE_SIZE], error[120];
    int count = 0, line_number = 0;
    while (fgets(line, sizeof line, f) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            printf("  Line %d is too long, skipped.\n", line_number);
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            continue;
        }
        line[strcspn(line, "\n")] = '\0';
        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        if (count == max) {
            printf("  Only the first %d questions are used.\n", max);
            break;
        }
        if (parse_question(line, &list[count], error, sizeof error)) {
            count++;
        } else {
            printf("  Line %d skipped: %s.\n", line_number, error);
        }
    }
    fclose(f);
    return count;
}

/* 1 if a is a better result than b: a higher share of right answers
 * (score / asked, compared without dividing), and for the same share,
 * more questions asked. */
int better(const Entry *a, const Entry *b)
{
    long left = (long)a->score * b->asked;
    long right = (long)b->score * a->asked;
    if (left != right) {
        return left > right;
    }
    return a->asked > b->asked;
}

/* Put a result into the table, which is kept best first. A new result
 * goes after equal ones, so an older result keeps its place. Returns the
 * place it took (0 is the top), or -1 if it did not make the top
 * MAX_SCORES. *count is how many entries the table has. */
int add_score(Entry table[], int *count, const Entry *entry)
{
    int place = *count;
    while (place > 0 && better(entry, &table[place - 1])) {
        place--;
    }
    if (place >= MAX_SCORES) {
        return -1;
    }
    int last = *count < MAX_SCORES ? *count : MAX_SCORES - 1;
    for (int i = last; i > place; i--) {
        table[i] = table[i - 1];
    }
    table[place] = *entry;
    if (*count < MAX_SCORES) {
        (*count)++;
    }
    return place;
}

/* Read the table from a file: name|score|asked per line. A missing file
 * is an empty table, and a bad line is skipped. */
int load_scores(const char *file_name, Entry table[])
{
    FILE *f = fopen(file_name, "r");
    int count = 0;
    if (f == NULL) {
        return 0;
    }
    char line[LINE_SIZE];
    while (fgets(line, sizeof line, f) != NULL) {
        Entry e;
        char *first = strchr(line, '|');
        if (first == NULL) {
            continue;
        }
        *first = '\0';
        int score, asked;
        char extra;
        if (strlen(line) == 0 || strlen(line) >= NAME_SIZE ||
            sscanf(first + 1, "%d|%d %c", &score, &asked, &extra) != 2 ||
            asked < 1 || score < 0 || score > asked) {
            continue;
        }
        snprintf(e.name, NAME_SIZE, "%.*s", NAME_SIZE - 1, line);
        e.score = score;
        e.asked = asked;
        add_score(table, &count, &e);
    }
    fclose(f);
    return count;
}

/* Returns 1 if the whole file was written. */
int save_scores(const char *file_name, const Entry table[], int count)
{
    FILE *f = fopen(file_name, "w");
    if (f == NULL) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        fprintf(f, "%s|%d|%d\n", table[i].name, table[i].score, table[i].asked);
    }
    return fclose(f) == 0;
}

void show_scores(const Entry table[], int count, int highlight)
{
    printf("\nBest results:\n");
    for (int i = 0; i < count; i++) {
        printf("  %d. %-20s %d of %d (%.0f%%)%s\n", i + 1, table[i].name, table[i].score,
               table[i].asked, 100.0 * table[i].score / table[i].asked,
               i == highlight ? "  <- you" : "");
    }
}

/* Ask for a name and put the result in the saved table. Enter skips it. */
void record_score(int score, int asked)
{
    char name[100];
    read_line("\nYour name for the best results (Enter to skip): ", name, sizeof name);
    trim(name);
    for (char *p = name; *p != '\0'; p++) {
        if (*p == '|') {
            *p = '-';            /* | splits the fields in the file */
        }
    }
    if (name[0] == '\0') {
        return;
    }
    Entry table[MAX_SCORES], entry;
    int count = load_scores(SCORE_FILE, table);
    snprintf(entry.name, NAME_SIZE, "%.*s", NAME_SIZE - 1, name);   /* a long name is cut */
    entry.score = score;
    entry.asked = asked;
    int place = add_score(table, &count, &entry);
    if (!save_scores(SCORE_FILE, table, count)) {
        printf("  Could not save %s.\n", SCORE_FILE);
    }
    show_scores(table, count, place);
    if (place < 0) {
        printf("  This result is not in the best %d.\n", MAX_SCORES);
    }
}

int main(int argc, char *argv[])
{
    static Question list[MAX_QUESTIONS];
    int total;

    if (argc > 1) {
        total = load_questions(argv[1], list, MAX_QUESTIONS);
        if (total < 0) {
            printf("Could not open %s.\n", argv[1]);
            return 1;
        }
        if (total == 0) {
            printf("There are no questions in %s.\n", argv[1]);
            return 1;
        }
    } else {
        total = use_builtin(list);
    }

    int asked = (int)ask_whole("How many questions? (Enter for all): ", 1, total, total);
    long seed = ask_whole("Seed number (0 or Enter for a new order each time): ", 0, 999999, 0);
    if (seed == 0) {
        seed = 1 + (long)(time(NULL) % 999999);
    }
    printf("  Seed %ld (type it next time to get the same order).\n", seed);
    srand((unsigned)seed);

    shuffle_questions(list, total);
    for (int i = 0; i < asked; i++) {
        shuffle_choices(&list[i]);
    }

    printf("\nC quiz: %d question%s\n", asked, asked == 1 ? "" : "s");
    int score = 0;
    int missed[MAX_QUESTIONS], missed_count = 0;
    for (int i = 0; i < asked; i++) {
        if (ask_question(i + 1, asked, &list[i])) {
            score++;
        } else {
            missed[missed_count++] = i;
        }
    }
    printf("\nYou got %d out of %d right (%.1f out of 10).\n",
           score, asked, 10.0 * score / asked);
    if (missed_count > 0) {
        printf("\nTo look at again:\n");
        for (int m = 0; m < missed_count; m++) {
            const Question *q = &list[missed[m]];
            printf("  Question %d: %s\n    Answer: %s\n", missed[m] + 1, q->text, q->choice[q->correct]);
        }
    }
    record_score(score, asked);
    return 0;
}
