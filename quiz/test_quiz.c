/*
 * Tests for the quiz.
 *
 * Like the other tests in this repository, this file #includes quiz.c, so
 * it tests the very same functions the program uses. quiz.c has its own
 * main(), so we rename it to quiz_main() before including it. The tests
 * write their own file, test_quiz.txt, and remove it at the end.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_quiz.c -o test_quiz
 *     ./test_quiz          (Windows PowerShell: .\test_quiz.exe)
 * It exits with 0 if everything passed.
 */

#define main quiz_main
#include "quiz.c"
#undef main

#define TEST_FILE "test_quiz.txt"
#define TEST_SCORES "test_quiz_scores.txt"

int checks = 0;
int failures = 0;

/* Count one check, and say so if it fails. */
void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failures++;
        printf("  FAIL: %s\n", what);
    }
}

/* Write text to a file, exactly as given (binary mode keeps \r as it is). */
void write_file(const char *name, const char *text)
{
    FILE *f = fopen(name, "wb");
    if (f == NULL) {
        printf("  Could not write %s\n", name);
        exit(1);
    }
    fputs(text, f);
    fclose(f);
}

/* Parse one line (a copy, because parse_question changes it). */
int parse(const char *text, Question *q, char *error)
{
    char line[LINE_SIZE];
    snprintf(line, sizeof line, "%s", text);
    error[0] = '\0';
    return parse_question(line, q, error, 120);
}

int is_right_text(const Question *q, const char *text)
{
    return strcmp(q->choice[q->correct], text) == 0;
}

void test_parse(void)
{
    Question q;
    char error[120];

    check(parse("Q?|one|two|three|four|c", &q, error), "a good line is accepted");
    check(strcmp(q.text, "Q?") == 0 && strcmp(q.choice[0], "one") == 0 &&
          strcmp(q.choice[3], "four") == 0 && q.correct == 2, "the parts end up in the right places");
    check(parse("  Q?  |  one |two| three |four |  D \r", &q, error) &&
          strcmp(q.text, "Q?") == 0 && strcmp(q.choice[0], "one") == 0 && q.correct == 3,
          "spaces, a capital letter and a \\r are removed");

    check(!parse("no bars at all", &q, error) && strstr(error, "split by |") != NULL, "no | is refused");
    check(!parse("Q|a|b|c|d", &q, error), "a missing letter is refused");
    check(!parse("Q|a|b|c|d|a|extra", &q, error) && strstr(error, "split by |") != NULL,
          "one | too many is refused");
    check(!parse("Q|a|b|c|d|e", &q, error) && strstr(error, "a, b, c or d") != NULL,
          "the letter e is refused");
    check(!parse("Q|a|b|c|d|ab", &q, error), "two letters are refused");
    check(!parse("|a|b|c|d|a", &q, error) && strstr(error, "question is empty") != NULL,
          "an empty question is refused");
    check(!parse("Q|a||c|d|a", &q, error) && strstr(error, "answer b is empty") != NULL,
          "an empty answer is named");

    char long_line[LINE_SIZE];
    char x[TEXT_SIZE + 1];
    memset(x, 'x', TEXT_SIZE);
    x[TEXT_SIZE] = '\0';
    snprintf(long_line, sizeof long_line, "Q|%s|b|c|d|a", x);
    check(!parse(long_line, &q, error) && strstr(error, "longer than") != NULL, "a too long answer is refused");
    memset(x, 'x', TEXT_SIZE - 1);
    x[TEXT_SIZE - 1] = '\0';
    snprintf(long_line, sizeof long_line, "Q|%s|b|c|d|a", x);
    check(parse(long_line, &q, error) && strlen(q.choice[0]) == TEXT_SIZE - 1, "the longest answer that fits is accepted");
}

void test_load(void)
{
    Question list[MAX_QUESTIONS];

    check(load_questions("no_such_file.txt", list, MAX_QUESTIONS) == -1, "a missing file gives -1");

    write_file(TEST_FILE, "");
    check(load_questions(TEST_FILE, list, MAX_QUESTIONS) == 0, "an empty file has 0 questions");

    write_file(TEST_FILE,
               "# comment\n\nA?|1|2|3|4|a\nbad line\nB?|1|2|3|4|d\r\n   \nC?|1|2|3|4|b");
    int n = load_questions(TEST_FILE, list, MAX_QUESTIONS);
    check(n == 3, "comments, empty lines and a bad line are skipped (3 left)");
    check(n == 3 && strcmp(list[1].text, "B?") == 0 && list[1].correct == 3, "a Windows line end is fine");
    check(n == 3 && strcmp(list[2].text, "C?") == 0 && list[2].correct == 1,
          "the last line works without a line end");

    write_file(TEST_FILE, "A?|1|2|3|4|a\nB?|1|2|3|4|a\nC?|1|2|3|4|a\n");
    check(load_questions(TEST_FILE, list, 2) == 2, "no more than the maximum are read");

    /* The shipped example file must load without a single bad line. */
    int shipped = load_questions("questions.txt", list, MAX_QUESTIONS);
    check(shipped >= 1, "questions.txt can be read");
    int all_good = shipped >= 1;
    for (int i = 0; i < shipped; i++) {
        all_good = all_good && list[i].correct >= 0 && list[i].correct < CHOICES;
    }
    check(all_good, "every question in questions.txt has a right answer from a to d");
}

void test_builtin(void)
{
    Question list[MAX_QUESTIONS];
    int n = use_builtin(list);
    check(n == BUILTIN_COUNT && n >= 1, "all built-in questions are copied");
    int ok = 1;
    for (int i = 0; i < n; i++) {
        ok = ok && strcmp(list[i].choice[list[i].correct], BUILTIN[i].choice[BUILTIN[i].correct]) == 0;
    }
    check(ok, "the right answer is still the same text after copying");
}

void test_shuffle(void)
{
    Question list[MAX_QUESTIONS];
    int n = use_builtin(list);

    /* Shuffling the answers must keep the right one marked. */
    int kept = 1, moved = 0;
    for (unsigned seed = 1; seed <= 200; seed++) {
        Question q = list[0];
        char right[TEXT_SIZE];
        snprintf(right, sizeof right, "%s", q.choice[q.correct]);
        srand(seed);
        shuffle_choices(&q);
        kept = kept && is_right_text(&q, right);
        moved += q.correct != list[0].correct;

        /* the same 4 answers, only in another order */
        int found = 0;
        for (int a = 0; a < CHOICES; a++) {
            for (int b = 0; b < CHOICES; b++) {
                found += strcmp(list[0].choice[a], q.choice[b]) == 0;
            }
        }
        kept = kept && found == CHOICES;
    }
    check(kept, "200 shuffles of the answers keep the right answer and all 4 answers");
    check(moved > 100 && moved < 200, "the right answer moves to another place most of the time");

    /* Shuffling the questions must keep every question once. */
    int all_once = 1;
    for (unsigned seed = 1; seed <= 100; seed++) {
        Question copy[MAX_QUESTIONS];
        memcpy(copy, list, sizeof(Question) * (size_t)n);
        srand(seed);
        shuffle_questions(copy, n);
        for (int i = 0; i < n; i++) {
            int times = 0;
            for (int j = 0; j < n; j++) {
                times += strcmp(list[i].text, copy[j].text) == 0;
            }
            all_once = all_once && times == 1;
        }
    }
    check(all_once, "100 shuffles of the questions keep every question exactly once");

    /* The same seed gives the same order. */
    Question a[MAX_QUESTIONS], b[MAX_QUESTIONS];
    memcpy(a, list, sizeof(Question) * (size_t)n);
    memcpy(b, list, sizeof(Question) * (size_t)n);
    srand(77);
    shuffle_questions(a, n);
    srand(77);
    shuffle_questions(b, n);
    int same = 1;
    for (int i = 0; i < n; i++) {
        same = same && strcmp(a[i].text, b[i].text) == 0;
    }
    check(same, "the same seed gives the same order");

    /* Every question should be able to come first. */
    int first_seen[MAX_QUESTIONS] = {0};
    for (unsigned seed = 1; seed <= 400; seed++) {
        Question copy[MAX_QUESTIONS];
        memcpy(copy, list, sizeof(Question) * (size_t)n);
        srand(seed);
        shuffle_questions(copy, n);
        for (int i = 0; i < n; i++) {
            if (strcmp(copy[0].text, list[i].text) == 0) {
                first_seen[i] = 1;
            }
        }
    }
    int every = 1;
    for (int i = 0; i < n; i++) {
        every = every && first_seen[i];
    }
    check(every, "in 400 shuffles every question comes first at least once");
}

void test_random_below(void)
{
    int counts[5] = {0};
    int in_range = 1;
    srand(3);
    for (int i = 0; i < 5000; i++) {
        int r = random_below(5);
        in_range = in_range && r >= 0 && r < 5;
        if (r >= 0 && r < 5) {
            counts[r]++;
        }
    }
    check(in_range, "random_below(5) stays from 0 to 4");
    int fair = 1;
    for (int i = 0; i < 5; i++) {
        fair = fair && counts[i] > 800 && counts[i] < 1200;   /* about 1000 each */
    }
    check(fair, "each of 5 numbers comes up about a fifth of the time");
}

void test_scores(void)
{
    Entry table[MAX_SCORES];
    int count = 0;
    Entry a = {"Asha", 6, 8}, b = {"Ravi", 8, 8}, c = {"Meena", 3, 4}, d = {"Kiran", 5, 10};

    check(better(&b, &a) && !better(&a, &b), "8 of 8 is better than 6 of 8");
    check(!better(&c, &a) && better(&c, &d), "3 of 4 is better than 5 of 10 but not than 6 of 8 (75% each, fewer asked)");
    Entry e = {"X", 8, 8}, f = {"Y", 4, 4};
    check(better(&e, &f) && !better(&f, &e), "the same share is better with more questions asked");

    check(add_score(table, &count, &a) == 0 && count == 1, "the first result takes place 0");
    check(add_score(table, &count, &b) == 0 && strcmp(table[0].name, "Ravi") == 0 &&
          strcmp(table[1].name, "Asha") == 0, "a better result goes to the top");
    check(add_score(table, &count, &a) == 2 && count == 3, "an equal result goes after the old one");
    add_score(table, &count, &c);
    add_score(table, &count, &d);
    check(count == MAX_SCORES, "the table is full at 5");
    Entry zero = {"Zed", 0, 8};
    check(add_score(table, &count, &zero) == -1 && count == MAX_SCORES, "a result below the 5th is not added");
    Entry top = {"Top", 8, 8};
    check(add_score(table, &count, &top) == 1 && count == MAX_SCORES, "a new top-equal result pushes the last one out");
    int sorted = 1;
    for (int i = 1; i < count; i++) {
        sorted = sorted && !better(&table[i], &table[i - 1]);
    }
    check(sorted, "the table stays best first");

    check(save_scores(TEST_SCORES, table, count), "the table can be saved");
    Entry again[MAX_SCORES];
    int n = load_scores(TEST_SCORES, again);
    int same = n == count;
    for (int i = 0; i < n && i < count; i++) {
        same = same && strcmp(again[i].name, table[i].name) == 0 &&
               again[i].score == table[i].score && again[i].asked == table[i].asked;
    }
    check(same, "a saved table loads back the same");

    check(load_scores("no_such_scores.txt", again) == 0, "a missing score file is an empty table");
    write_file(TEST_SCORES, "Good|3|4\nno bars\n|2|4\nToo|9|4\nNeg|-1|4\nZero|1|0\nText|a|4\nOk|1|2\r\nExtra|1|2|3\n");
    n = load_scores(TEST_SCORES, again);
    check(n == 2 && strcmp(again[0].name, "Good") == 0 && strcmp(again[1].name, "Ok") == 0,
          "bad lines in the score file are skipped (2 good ones left, with a Windows line end)");
}

int main(void)
{
    test_parse();
    test_load();
    test_builtin();
    test_shuffle();
    test_random_below();
    test_scores();
    remove(TEST_FILE);
    remove(TEST_SCORES);

    printf("%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
