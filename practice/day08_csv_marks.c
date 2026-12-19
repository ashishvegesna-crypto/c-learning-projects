/* Day 8: read a class's marks from a CSV file and write a report
 *
 * A CSV file ("comma separated values") is a table saved as plain text:
 * one row per line and a comma between the columns. Excel and Google
 * Sheets can open and save it. The first line names the columns:
 *
 *   name,maths,physics,c
 *   Asha,91,78,88
 *   Ravi,67,72,95
 *
 * The program reads every row, checks it, and prints each student's total
 * and average, the average and best mark of each subject, and the topper.
 * Then it writes marks_report.csv, the same table with a total and an
 * average column added, which you can open in a spreadsheet.
 *
 * Why not strtok to split a line? strtok treats ",," as one comma, so a
 * missing mark would quietly shift the others one column left. Here
 * split_csv() changes each comma into '\0' itself and keeps empty fields,
 * so "Asha,91,,88" is caught as a row with a missing mark.
 *
 * Run it as  ./day08_csv_marks file.csv,  or with no name to be asked
 * (Enter means marks.csv; if it does not exist, a sample one is written).
 *
 * Shows: fgets line by line, splitting a string in place with pointers,
 *        strtol to check numbers, an array of structs, and fprintf to
 *        write a file.
 */

#include <stdio.h>
#include <stdlib.h>   /* strtol, exit */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* isspace */

#define MAX_SUBJECTS 6
#define MAX_STUDENTS 60
#define NAME_SIZE 31
#define REPORT_FILE "marks_report.csv"

typedef struct {
    char name[NAME_SIZE];
    int marks[MAX_SUBJECTS];
    int total;
} Student;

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

/* Remove spaces at the start and the end of text. */
void trim(char *text)
{
    int start = 0;
    while (isspace((unsigned char)text[start])) {
        start++;
    }
    int end = (int)strlen(text);
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }
    memmove(text, text + start, end - start);
    text[end - start] = '\0';
}

/* Split a line at its commas, in place. fields[] gets a pointer to the
 * start of each field. Returns how many fields there are, or max + 1 if
 * there are too many. Empty fields are kept. */
int split_csv(char *line, char *fields[], int max)
{
    int count = 0;
    char *start = line;
    while (1) {
        if (count == max) {
            return max + 1;
        }
        fields[count++] = start;
        char *comma = strchr(start, ',');
        if (comma == NULL) {
            break;
        }
        *comma = '\0';                 /* end this field here */
        start = comma + 1;             /* the next one starts after the comma */
    }
    for (int i = 0; i < count; i++) {
        trim(fields[i]);
    }
    return count;
}

/* A mark from 0 to 100, or -1 if the text is not one. */
int parse_mark(const char *text)
{
    char *end;
    long value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || value < 0 || value > 100) {
        return -1;
    }
    return (int)value;
}

void write_sample(const char *name)
{
    FILE *f = fopen(name, "w");
    if (f == NULL) {
        return;
    }
    fprintf(f, "name,maths,physics,c,english\n");
    fprintf(f, "Asha,91,78,88,84\n");
    fprintf(f, "Ravi,67,72,95,70\n");
    fprintf(f, "Meena,88,93,79,91\n");
    fprintf(f, "John,55,61,58,77\n");
    fprintf(f, "Priya,99,85,92,88\n");
    fprintf(f, "Kiran,74,,81,69\n");           /* a missing mark: this row is skipped */
    fprintf(f, "Divya,82,90,101,85\n");        /* 101 is too big: this row is skipped */
    fclose(f);
    printf("%s did not exist, so a sample file was written.\n", name);
}

/* "  91.25" style average with two places, from whole numbers only. */
void print_average(int sum, int count)
{
    int hundredths = (sum * 100 + count / 2) / count;   /* rounded */
    printf("%4d.%02d", hundredths / 100, hundredths % 100);
}

int main(int argc, char *argv[])
{
    char file_name[260];
    char line[300];
    char *fields[MAX_SUBJECTS + 2];
    char subjects[MAX_SUBJECTS][NAME_SIZE];
    Student students[MAX_STUDENTS];
    int subject_count = 0;
    int count = 0;
    int skipped = 0;

    if (argc > 2) {
        printf("Usage: %s [file.csv]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        snprintf(file_name, sizeof file_name, "%s", argv[1]);
    } else {
        read_line("CSV file (Enter for marks.csv): ", file_name, sizeof file_name);
        trim(file_name);
        if (file_name[0] == '\0') {
            snprintf(file_name, sizeof file_name, "marks.csv");
            FILE *test = fopen(file_name, "r");
            if (test == NULL) {
                write_sample(file_name);
            } else {
                fclose(test);
            }
        }
    }

    FILE *f = fopen(file_name, "r");
    if (f == NULL) {
        printf("Could not open \"%s\". Check the name and the folder.\n", file_name);
        return 1;
    }

    /* The first line: name, then one column per subject. */
    int line_number = 0;
    int header_done = 0;
    while (!header_done && fgets(line, sizeof line, f) != NULL) {
        line_number++;
        line[strcspn(line, "\r\n")] = '\0';    /* \r too, for files saved on Windows */
        if (line[0] == '\0') {
            continue;
        }
        int n = split_csv(line, fields, MAX_SUBJECTS + 1);
        if (n < 2 || n > MAX_SUBJECTS + 1) {
            printf("The first line must be name and 1 to %d subjects, split by commas.\n",
                   MAX_SUBJECTS);
            fclose(f);
            return 1;
        }
        subject_count = n - 1;
        for (int s = 0; s < subject_count; s++) {
            if (fields[s + 1][0] == '\0') {
                printf("Subject %d has no name in the first line.\n", s + 1);
                fclose(f);
                return 1;
            }
            snprintf(subjects[s], NAME_SIZE, "%s", fields[s + 1]);
        }
        header_done = 1;
    }
    if (!header_done) {
        printf("\"%s\" is empty.\n", file_name);
        fclose(f);
        return 1;
    }

    /* Every other line is one student. */
    while (fgets(line, sizeof line, f) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(f)) {
            printf("  Line %d is too long, skipped.\n", line_number);
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            skipped++;
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        trim(line);
        if (line[0] == '\0') {
            continue;                          /* empty lines are fine */
        }
        if (count == MAX_STUDENTS) {
            printf("  Only %d students fit. Line %d and the rest are skipped.\n",
                   MAX_STUDENTS, line_number);
            skipped++;
            break;
        }

        int n = split_csv(line, fields, MAX_SUBJECTS + 1);
        if (n > MAX_SUBJECTS + 1) {
            printf("  Line %d has too many fields: skipped.\n", line_number);
            skipped++;
            continue;
        }
        if (n != subject_count + 1) {
            printf("  Line %d has %d field%s, not %d: skipped.\n", line_number,
                   n, n == 1 ? "" : "s", subject_count + 1);
            skipped++;
            continue;
        }
        if (fields[0][0] == '\0') {
            printf("  Line %d has no name: skipped.\n", line_number);
            skipped++;
            continue;
        }

        Student *st = &students[count];
        snprintf(st->name, NAME_SIZE, "%s", fields[0]);
        st->total = 0;
        int ok = 1;
        for (int s = 0; s < subject_count; s++) {
            int mark = parse_mark(fields[s + 1]);
            if (mark < 0) {
                if (fields[s + 1][0] == '\0') {
                    printf("  Line %d (%s): no mark for %s: skipped.\n",
                           line_number, st->name, subjects[s]);
                } else {
                    printf("  Line %d (%s): \"%s\" is not a mark from 0 to 100 for %s: skipped.\n",
                           line_number, st->name, fields[s + 1], subjects[s]);
                }
                ok = 0;
                break;
            }
            st->marks[s] = mark;
            st->total += mark;
        }
        if (!ok) {
            skipped++;
            continue;
        }
        count++;
    }
    fclose(f);

    if (count == 0) {
        printf("No good rows of marks were found.\n");
        return 1;
    }

    /* The table. */
    printf("\n%-15s", "Name");
    for (int s = 0; s < subject_count; s++) {
        printf(" %8.8s", subjects[s]);
    }
    printf("   Total  Average\n");
    for (int i = 0; i < count; i++) {
        printf("%-15.15s", students[i].name);
        for (int s = 0; s < subject_count; s++) {
            printf(" %8d", students[i].marks[s]);
        }
        printf("  %6d  ", students[i].total);
        print_average(students[i].total, subject_count);
        printf("\n");
    }

    /* Each subject: average and the best mark (and who got it). */
    printf("\n%-15s", "Average");
    for (int s = 0; s < subject_count; s++) {
        int sum = 0;
        for (int i = 0; i < count; i++) {
            sum += students[i].marks[s];
        }
        printf(" ");
        print_average(sum, count);
        printf(" ");
    }
    printf("\n\nBest in each subject:\n");
    for (int s = 0; s < subject_count; s++) {
        int best = 0;
        for (int i = 1; i < count; i++) {
            if (students[i].marks[s] > students[best].marks[s]) {
                best = i;
            }
        }
        printf("  %-10s %3d  %s", subjects[s], students[best].marks[s], students[best].name);
        for (int i = 0; i < count; i++) {
            if (i != best && students[i].marks[s] == students[best].marks[s]) {
                printf(", %s", students[i].name);      /* a tie */
            }
        }
        printf("\n");
    }

    int top = 0;
    for (int i = 1; i < count; i++) {
        if (students[i].total > students[top].total) {
            top = i;
        }
    }
    printf("\nTopper: %s with %d out of %d.\n", students[top].name, students[top].total,
           subject_count * 100);
    printf("%d student%s read", count, count == 1 ? "" : "s");
    if (skipped > 0) {
        printf(", %d line%s skipped", skipped, skipped == 1 ? "" : "s");
    }
    printf(".\n");

    /* The report: the same table with a total and an average column. */
    FILE *out = fopen(REPORT_FILE, "w");
    if (out == NULL) {
        printf("Could not write %s.\n", REPORT_FILE);
        return 1;
    }
    fprintf(out, "name");
    for (int s = 0; s < subject_count; s++) {
        fprintf(out, ",%s", subjects[s]);
    }
    fprintf(out, ",total,average\n");
    for (int i = 0; i < count; i++) {
        int hundredths = (students[i].total * 100 + subject_count / 2) / subject_count;
        fprintf(out, "%s", students[i].name);
        for (int s = 0; s < subject_count; s++) {
            fprintf(out, ",%d", students[i].marks[s]);
        }
        fprintf(out, ",%d,%d.%02d\n", students[i].total, hundredths / 100, hundredths % 100);
    }
    fclose(out);
    printf("Wrote %s.\n", REPORT_FILE);
    return 0;
}
