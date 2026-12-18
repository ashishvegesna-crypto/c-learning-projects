/* Day 7: saving structs in a binary file
 *
 * A text file stores numbers as characters ("87" is two bytes). A binary
 * file stores the bytes of the struct exactly as they are in memory, so
 * every record has the same size and record n starts at byte
 * n * sizeof(Student). That lets the program jump straight to one record
 * with fseek and change it in place, without reading the whole file.
 *
 * The records are kept in students.dat, in the folder you run the program
 * from. Open it in a text editor and you will see mostly strange symbols:
 * it is meant for programs, not people.
 *
 * Shows: fwrite and fread with a struct, the modes "ab", "rb" and "r+b",
 *        fseek and ftell, and checking the result of every file call.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

#define FILE_NAME "students.dat"
#define NAME_SIZE 30

typedef struct {
    int roll;
    char name[NAME_SIZE];
    int marks;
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

/* Ask for a whole number between min and max, again until it is valid. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* How many records are in the file: its size in bytes divided by the
 * size of one record. Returns 0 if there is no file yet. */
int count_records(void)
{
    FILE *file = fopen(FILE_NAME, "rb");
    if (file == NULL) {
        return 0;
    }
    fseek(file, 0, SEEK_END);              /* jump to the end ... */
    long bytes = ftell(file);              /* ... and ask where we are */
    fclose(file);
    if (bytes < 0) {
        return 0;
    }
    return (int)(bytes / (long)sizeof(Student));
}

void add_student(void)
{
    Student s;
    memset(&s, 0, sizeof s);               /* no leftover bytes from memory go into the file */

    s.roll = ask_whole("Roll number (1 to 9999): ", 1, 9999);
    while (1) {
        read_line("Name: ", s.name, sizeof s.name);
        if (s.name[0] != '\0') {
            break;
        }
        printf("  Please type a name.\n");
    }
    s.marks = ask_whole("Marks (0 to 100): ", 0, 100);

    FILE *file = fopen(FILE_NAME, "ab");   /* a = add at the end, b = binary */
    if (file == NULL) {
        printf("  Could not open %s.\n", FILE_NAME);
        return;
    }
    size_t written = fwrite(&s, sizeof s, 1, file);   /* 1 record of sizeof s bytes */
    if (fclose(file) != 0 || written != 1) {
        printf("  Could not save the record.\n");
        return;
    }
    printf("  Saved as record %d.\n", count_records());
}

void list_students(void)
{
    FILE *file = fopen(FILE_NAME, "rb");
    if (file == NULL) {
        printf("  No records yet.\n");
        return;
    }

    Student s;
    int n = 0;
    long total = 0;
    printf("  %-7s %-5s %-30s %s\n", "Record", "Roll", "Name", "Marks");
    /* fread returns how many records it read: 1 each time, 0 at the end */
    while (fread(&s, sizeof s, 1, file) == 1) {
        n++;
        s.name[NAME_SIZE - 1] = '\0';      /* in case the file was damaged */
        printf("  %-7d %-5d %-30s %d\n", n, s.roll, s.name, s.marks);
        total += s.marks;
    }
    fclose(file);

    if (n == 0) {
        printf("  No records yet.\n");
        return;
    }
    printf("  %d record%s, average marks %.1f\n", n, n == 1 ? "" : "s", (double)total / n);
    printf("  File size: %d x %d bytes = %d bytes\n",
           n, (int)sizeof(Student), n * (int)sizeof(Student));
}

/* Jump straight to one record, show it and change its marks in place. */
void update_marks(void)
{
    int count = count_records();
    if (count == 0) {
        printf("  No records yet.\n");
        return;
    }

    char question[60];
    snprintf(question, sizeof question, "Record number (1 to %d): ", count);
    int n = ask_whole(question, 1, count);

    FILE *file = fopen(FILE_NAME, "r+b");  /* r+ = read and write, without emptying the file */
    if (file == NULL) {
        printf("  Could not open %s.\n", FILE_NAME);
        return;
    }

    long position = (long)(n - 1) * (long)sizeof(Student);
    Student s;
    if (fseek(file, position, SEEK_SET) != 0 || fread(&s, sizeof s, 1, file) != 1) {
        printf("  Could not read record %d.\n", n);
        fclose(file);
        return;
    }
    s.name[NAME_SIZE - 1] = '\0';
    printf("  Record %d starts at byte %ld: roll %d, %s, %d marks\n",
           n, position, s.roll, s.name, s.marks);

    s.marks = ask_whole("New marks (0 to 100): ", 0, 100);

    /* Between reading and writing the same file, C needs an fseek. */
    if (fseek(file, position, SEEK_SET) != 0 || fwrite(&s, sizeof s, 1, file) != 1) {
        printf("  Could not write record %d.\n", n);
        fclose(file);
        return;
    }
    if (fclose(file) != 0) {
        printf("  Could not save the change.\n");
        return;
    }
    printf("  Record %d now has %d marks.\n", n, s.marks);
}

int main(void)
{
    printf("Student records in a binary file (%s)\n", FILE_NAME);
    printf("Each record is %d bytes: int roll (%d) + name (%d) + int marks (%d)",
           (int)sizeof(Student), (int)sizeof(int), NAME_SIZE, (int)sizeof(int));
    if (sizeof(Student) != 2 * sizeof(int) + NAME_SIZE) {
        printf(" + %d padding", (int)(sizeof(Student) - 2 * sizeof(int) - NAME_SIZE));
    }
    printf(".\n");

    while (1) {
        printf("\n1. Add a student\n2. List students\n3. Change marks\n4. Quit\n");
        int choice = ask_whole("Choose 1 to 4: ", 1, 4);

        if (choice == 1) {
            add_student();
        } else if (choice == 2) {
            list_students();
        } else if (choice == 3) {
            update_marks();
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
