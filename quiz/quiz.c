/*
 * Quiz: a multiple choice quiz in the terminal.
 *
 * A few built-in C questions, each with 4 answers, or questions read
 * from a text file (see questions.txt). The program asks them one by
 * one, says whether each answer is right and shows the score and a mark
 * out of 10 at the end.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra quiz.c -o quiz
 *     ./quiz                    (Windows PowerShell: .\quiz.exe)
 *     ./quiz questions.txt      to use the questions in a file
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_QUESTIONS 50
#define CHOICES 4
#define TEXT_SIZE 120            /* longest question or answer, with the \0 */
#define LINE_SIZE 700

typedef struct {
    char text[TEXT_SIZE];
    char choice[CHOICES][TEXT_SIZE];
    int correct;                 /* 0 to 3: which choice is right */
} Question;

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

    printf("C quiz: %d question%s\n", total, total == 1 ? "" : "s");
    int score = 0;
    for (int i = 0; i < total; i++) {
        score += ask_question(i + 1, total, &list[i]);
    }
    printf("\nYou got %d out of %d right (%.1f out of 10).\n",
           score, total, 10.0 * score / total);
    return 0;
}
