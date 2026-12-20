/*
 * Quiz: a multiple choice quiz in the terminal.
 *
 * Step 1: a few built-in C questions, each with 4 answers. The program
 * asks them one by one, says whether each answer is right and shows the
 * score and a mark out of 10 at the end.
 *
 * Build and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra quiz.c -o quiz
 *     ./quiz          (Windows PowerShell: .\quiz.exe)
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_QUESTIONS 50
#define CHOICES 4

typedef struct {
    const char *text;
    const char *choice[CHOICES];
    int correct;                 /* 0 to 3: which choice is right */
} Question;

static const Question QUESTIONS[] = {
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
#define QUESTION_COUNT ((int)(sizeof QUESTIONS / sizeof QUESTIONS[0]))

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

int main(void)
{
    printf("C quiz: %d questions\n", QUESTION_COUNT);
    int score = 0;
    for (int i = 0; i < QUESTION_COUNT; i++) {
        score += ask_question(i + 1, QUESTION_COUNT, &QUESTIONS[i]);
    }
    printf("\nYou got %d out of %d right (%.1f out of 10).\n",
           score, QUESTION_COUNT, 10.0 * score / QUESTION_COUNT);
    return 0;
}
