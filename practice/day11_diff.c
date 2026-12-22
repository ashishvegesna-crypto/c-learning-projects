/* Day 11: what changed between two texts, with the longest common subsequence
 *
 * The diff tool shows which lines were removed (-) and added (+) to turn
 * one file into another. It keeps as many lines as possible unchanged.
 * The lines it keeps are a LONGEST COMMON SUBSEQUENCE (LCS): lines that
 * appear in both files in the same order, though not always side by side.
 *
 * Trying every way to choose lines would take forever, so the program
 * uses DYNAMIC PROGRAMMING: it fills a table where L[i][j] is the length
 * of the LCS of the end of text a (from line i) and the end of text b
 * (from line j). Starting from the bottom right corner:
 *
 *   - if a[i] and b[j] are the same, L[i][j] = 1 + L[i+1][j+1]
 *   - if not, drop one of the two lines, whichever keeps more:
 *     L[i][j] = the bigger of L[i+1][j] and L[i][j+1]
 *
 * Each box needs only boxes already filled in, so every answer is worked
 * out once instead of again and again as plain recursion would. Then a
 * walk from L[0][0] reads the changes in order: same lines are kept,
 * otherwise the step that keeps the bigger L is taken.
 *
 * It works the same for letters in a word as for lines in a file, so the
 * program can also show the whole table for two words.
 *
 * Give two file names (./day11_diff old.c new.c) to compare two files,
 * or none to choose between two words and a built-in example.
 *
 * Shows: a 2D table filled from the end, an array of strings read from a
 *        file, argc / argv, and the difference between recursion that
 *        repeats work and a table that remembers it.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strcmp, strlen */

#define MAX_LINES 300
#define LINE_SIZE 200
#define MAX_WORD 12

static int L[MAX_LINES + 1][MAX_LINES + 1];

typedef struct {
    char line[MAX_LINES][LINE_SIZE];
    int count;
} Text;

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

/* Read a file into t. Returns 0 if it cannot be opened or is too big.
 * The line ends are removed, so a Windows file (\r\n) and a Linux file
 * (\n) with the same lines are the same. */
int load_text(const char *path, Text *t)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        printf("Cannot open %s.\n", path);
        return 0;
    }
    char buffer[LINE_SIZE];
    t->count = 0;
    int cut = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (strchr(buffer, '\n') == NULL && !feof(f)) {
            /* Too long: keep the start and skip the rest of the line. */
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            cut++;
        }
        if (t->count == MAX_LINES) {
            printf("%s has more than %d lines, which is too many here.\n", path, MAX_LINES);
            fclose(f);
            return 0;
        }
        buffer[strcspn(buffer, "\r\n")] = '\0';
        strcpy(t->line[t->count++], buffer);
    }
    fclose(f);
    if (cut > 0) {
        printf("(%s has %d line%s longer than %d characters: only the start is compared.)\n",
               path, cut, cut == 1 ? "" : "s", LINE_SIZE - 2);
    }
    return 1;
}

/* Fill the table for two texts of lines. Returns the LCS length. */
int fill_lines(const Text *a, const Text *b)
{
    for (int i = a->count; i >= 0; i--) {
        for (int j = b->count; j >= 0; j--) {
            if (i == a->count || j == b->count) {
                L[i][j] = 0;            /* one text has run out */
            } else if (strcmp(a->line[i], b->line[j]) == 0) {
                L[i][j] = 1 + L[i + 1][j + 1];
            } else {
                L[i][j] = L[i + 1][j] > L[i][j + 1] ? L[i + 1][j] : L[i][j + 1];
            }
        }
    }
    return L[0][0];
}

/* Walk the table and print the changes with line numbers. */
void print_diff(const Text *a, const Text *b)
{
    int i = 0, j = 0;
    int kept = 0, removed = 0, added = 0;
    printf("\n");
    while (i < a->count || j < b->count) {
        if (i < a->count && j < b->count && strcmp(a->line[i], b->line[j]) == 0) {
            printf("  %3d %3d    %s\n", i + 1, j + 1, a->line[i]);
            i++;
            j++;
            kept++;
        } else if (j == b->count || (i < a->count && L[i + 1][j] >= L[i][j + 1])) {
            printf("- %3d        %s\n", i + 1, a->line[i]);
            i++;
            removed++;
        } else {
            printf("+     %3d    %s\n", j + 1, b->line[j]);
            j++;
            added++;
        }
    }
    printf("\n%d line%s kept, %d removed (-), %d added (+).\n",
           kept, kept == 1 ? "" : "s", removed, added);
    if (removed == 0 && added == 0) {
        printf("The two texts are the same.\n");
    }
}

/* Plain recursion for the same answer, counting its calls. It works out
 * the same boxes again and again. */
int lcs_recursive(const char *a, const char *b, long *calls)
{
    (*calls)++;
    if (a[0] == '\0' || b[0] == '\0') {
        return 0;
    }
    if (a[0] == b[0]) {
        return 1 + lcs_recursive(a + 1, b + 1, calls);
    }
    int drop_a = lcs_recursive(a + 1, b, calls);
    int drop_b = lcs_recursive(a, b + 1, calls);
    return drop_a > drop_b ? drop_a : drop_b;
}

/* The same idea for the letters of two words, showing the table. */
void compare_words(void)
{
    char a[100], b[100];
    while (1) {
        read_line("First word (Enter for kitten): ", a, sizeof a);
        if (a[0] == '\0') {
            strcpy(a, "kitten");
        }
        read_line("Second word (Enter for sitting): ", b, sizeof b);
        if (b[0] == '\0') {
            strcpy(b, "sitting");
        }
        if (strlen(a) <= MAX_WORD && strlen(b) <= MAX_WORD) {
            break;
        }
        printf("  Please keep both words to %d letters, so the table fits.\n", MAX_WORD);
    }
    int n = (int)strlen(a), m = (int)strlen(b);

    for (int i = n; i >= 0; i--) {
        for (int j = m; j >= 0; j--) {
            if (i == n || j == m) {
                L[i][j] = 0;
            } else if (a[i] == b[j]) {
                L[i][j] = 1 + L[i + 1][j + 1];
            } else {
                L[i][j] = L[i + 1][j] > L[i][j + 1] ? L[i + 1][j] : L[i][j + 1];
            }
        }
    }

    printf("\nL[i][j] is the LCS of the end of \"%s\" from letter i and the end of\n"
           "\"%s\" from letter j. The answer is in the top left corner.\n\n     ", a, b);
    for (int j = 0; j < m; j++) {
        printf("  %c", b[j]);
    }
    printf("  -\n");
    for (int i = 0; i <= n; i++) {
        printf("  %c  ", i < n ? a[i] : '-');
        for (int j = 0; j <= m; j++) {
            printf("%3d", L[i][j]);
        }
        printf("\n");
    }

    /* Walk the table: same letters go into the LCS. */
    char common[MAX_WORD + 1];
    int len = 0;
    int i = 0, j = 0;
    printf("\nChanges: ");
    while (i < n || j < m) {
        if (i < n && j < m && a[i] == b[j]) {
            common[len++] = a[i];
            printf("%c", a[i]);
            i++;
            j++;
        } else if (j == m || (i < n && L[i + 1][j] >= L[i][j + 1])) {
            printf("[-%c]", a[i]);
            i++;
        } else {
            printf("[+%c]", b[j]);
            j++;
        }
    }
    common[len] = '\0';
    printf("\nLongest common subsequence: \"%s\" (%d letter%s).\n",
           common, len, len == 1 ? "" : "s");
    printf("[-x] is a letter taken out of the first word, [+x] one put in.\n");

    long calls = 0;
    int check = lcs_recursive(a, b, &calls);
    printf("\nThe table has %d boxes, each worked out once. Plain recursion gets %d\n"
           "too, but with %ld calls, because it works out the same boxes again.\n",
           (n + 1) * (m + 1), check, calls);
}

void add_line(Text *t, const char *s)
{
    strcpy(t->line[t->count++], s);
}

void example(void)
{
    static Text a, b;
    a.count = 0;
    b.count = 0;
    add_line(&a, "#include <stdio.h>");
    add_line(&a, "");
    add_line(&a, "int main(void)");
    add_line(&a, "{");
    add_line(&a, "    int total = 0;");
    add_line(&a, "    for (int i = 1; i <= 10; i++)");
    add_line(&a, "        total = total + i;");
    add_line(&a, "    printf(\"%d\\n\", total);");
    add_line(&a, "}");

    add_line(&b, "#include <stdio.h>");
    add_line(&b, "");
    add_line(&b, "int main(void)");
    add_line(&b, "{");
    add_line(&b, "    int total = 0;");
    add_line(&b, "    for (int i = 1; i <= 10; i++) {");
    add_line(&b, "        total += i;");
    add_line(&b, "    }");
    add_line(&b, "    printf(\"%d\\n\", total);");
    add_line(&b, "    return 0;");
    add_line(&b, "}");

    printf("\nTwo versions of a small program:\n");
    int same = fill_lines(&a, &b);
    print_diff(&a, &b);
    printf("(The longest common subsequence is %d lines.)\n", same);
}

int main(int argc, char *argv[])
{
    if (argc == 3) {
        static Text a, b;
        if (!load_text(argv[1], &a) || !load_text(argv[2], &b)) {
            return 1;
        }
        printf("Comparing %s (%d lines) with %s (%d lines).\n",
               argv[1], a.count, argv[2], b.count);
        printf("The numbers are the line in the first and in the second file.\n");
        fill_lines(&a, &b);
        print_diff(&a, &b);
        return 0;
    }
    if (argc != 1) {
        printf("Give two file names, like: %s old.c new.c\n", argv[0]);
        printf("or none to try two words and an example.\n");
        return 1;
    }

    char line[20];
    printf("What changed? The longest common subsequence of two texts.\n");
    while (1) {
        printf("\n1 Two words, letter by letter, with the table\n"
               "2 Two versions of a small program, line by line\n0 Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (strcmp(line, "0") == 0) {
            break;
        } else if (line[0] == '\0' || strcmp(line, "1") == 0) {
            compare_words();
        } else if (strcmp(line, "2") == 0) {
            example();
        } else {
            printf("  Please type 1, 2 or 0.\n");
        }
    }
    printf("Bye!\n");
    return 0;
}
