/* Library: a small book list in the terminal
 *
 * Keeps up to 50 books in an array of structs. Each book gets a number
 * that never changes, so it can be found again later, for example to
 * borrow it or return it. One reader can have up to 3 books at once.
 * Books can also be found by part of the title or the author's name, and
 * removed (the other books keep their numbers). A typing mistake in a
 * title, author or year can be fixed by editing the book.
 * The list can be shown in order of number, title, author or year, and
 * a summary counts the books, loans and readers.
 *
 * The books are saved in library.txt (in the folder you run the program
 * from) after every change, and read back the next time it starts.
 *
 * Build and run:
 *     gcc -std=c17 -Wall -Wextra library.c -o library
 *     ./library          (Windows PowerShell: .\library.exe)
 */

#include <ctype.h>    /* isspace, tolower */
#include <stdio.h>
#include <stdlib.h>   /* exit, qsort */
#include <string.h>   /* strchr, strcspn, strlen, strcmp, strncmp, memmove */

#define MAX_BOOKS 50
#define TITLE_SIZE 60
#define AUTHOR_SIZE 40
#define NAME_SIZE 30
#define MAX_LOANS 3                /* books one reader can have at once */
#ifndef FILE_NAME                  /* test_library.c uses its own file */
#define FILE_NAME "library.txt"
#endif
#define LINE_SIZE 200              /* longer than any valid line in the file */

typedef struct {
    int number;                    /* given once and never reused */
    char title[TITLE_SIZE];
    char author[AUTHOR_SIZE];
    int year;
    char borrower[NAME_SIZE];      /* empty when the book is on the shelf */
} Book;

typedef struct {
    Book books[MAX_BOOKS];
    int count;
    int next_number;               /* number for the next book added */
} Library;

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
    memmove(text, text + start, end - start);   /* memmove: the two parts overlap */
    text[end - start] = '\0';
}

/* Ask for text that is not empty. Long text is cut to fit.
 * The | sign is not allowed because the file uses it between fields. */
void ask_text(const char *question, char *text, int size)
{
    while (1) {
        read_line(question, text, size);
        trim(text);
        if (text[0] == '\0') {
            printf("  Please type something.\n");
        } else if (strchr(text, '|') != NULL) {
            printf("  Please do not use the | sign.\n");
        } else {
            return;
        }
    }
}

/* Add a book and give it the next number. Returns 0 if the library is full. */
int add_book(Library *lib, const char *title, const char *author, int year)
{
    if (lib->count == MAX_BOOKS) {
        return 0;
    }
    Book *b = &lib->books[lib->count];
    b->number = lib->next_number++;
    snprintf(b->title, sizeof b->title, "%s", title);       /* copies and cuts if too long */
    snprintf(b->author, sizeof b->author, "%s", author);
    b->year = year;
    b->borrower[0] = '\0';         /* a new book starts on the shelf */
    lib->count++;
    return 1;
}

void print_heading(void)
{
    printf("  %-4s %-34s %-22s %-5s %s\n", "No.", "Title", "Author", "Year", "Status");
}

/* One book as a line of the table. */
void print_row(const Book *b)
{
    /* %.34s prints at most 34 characters, so the columns stay in line */
    printf("  %-4d %-34.34s %-22.22s %-5d ", b->number, b->title, b->author, b->year);
    if (b->borrower[0] == '\0') {
        printf("on the shelf\n");
    } else {
        printf("borrowed by %s\n", b->borrower);
    }
}

/* Compare two texts like strcmp, but ignoring capitals,
 * so "let us C" and "Let Us C" are equal. */
int compare_ignore_case(const char *a, const char *b)
{
    while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* qsort compare functions. qsort sorts an array of Book pointers, so each
 * argument points to a pointer: first get the Book * out of it. Books that
 * are equal stay in the order of their numbers. */
int by_number(const void *x, const void *y)
{
    const Book *a = *(const Book *const *)x;
    const Book *b = *(const Book *const *)y;
    return a->number - b->number;
}

int by_title(const void *x, const void *y)
{
    const Book *a = *(const Book *const *)x;
    const Book *b = *(const Book *const *)y;
    int result = compare_ignore_case(a->title, b->title);
    return result != 0 ? result : a->number - b->number;
}

int by_author(const void *x, const void *y)
{
    const Book *a = *(const Book *const *)x;
    const Book *b = *(const Book *const *)y;
    int result = compare_ignore_case(a->author, b->author);
    return result != 0 ? result : a->number - b->number;
}

int by_year(const void *x, const void *y)
{
    const Book *a = *(const Book *const *)x;
    const Book *b = *(const Book *const *)y;
    return a->year != b->year ? a->year - b->year : a->number - b->number;
}

/* List the books in the order the user picks. The books themselves are
 * not moved: an array of pointers to them is sorted instead. */
void list_books(const Library *lib)
{
    if (lib->count == 0) {
        printf("  The library is empty.\n");
        return;
    }

    char answer[20];
    int (*compare)(const void *, const void *) = by_number;   /* a pointer to a function */
    while (1) {
        read_line("Order by 1. number, 2. title, 3. author or 4. year (Enter means number): ",
                  answer, sizeof answer);
        trim(answer);
        if (answer[0] == '\0' || strcmp(answer, "1") == 0) {
            break;
        } else if (strcmp(answer, "2") == 0) {
            compare = by_title;
            break;
        } else if (strcmp(answer, "3") == 0) {
            compare = by_author;
            break;
        } else if (strcmp(answer, "4") == 0) {
            compare = by_year;
            break;
        }
        printf("  Please type 1 to 4, or press Enter.\n");
    }

    const Book *order[MAX_BOOKS];
    for (int i = 0; i < lib->count; i++) {
        order[i] = &lib->books[i];
    }
    qsort(order, lib->count, sizeof order[0], compare);

    int out = 0;
    print_heading();
    for (int i = 0; i < lib->count; i++) {
        print_row(order[i]);
        if (order[i]->borrower[0] != '\0') {
            out++;
        }
    }
    printf("  %d book%s, %d borrowed.\n", lib->count, lib->count == 1 ? "" : "s", out);
}

/* Returns 1 if word appears anywhere in text, ignoring capitals,
 * so "c prog" is found in "The C Programming Language". */
int contains_ignore_case(const char *text, const char *word)
{
    int word_length = (int)strlen(word);
    for (int start = 0; text[start] != '\0'; start++) {
        int i = 0;
        while (i < word_length && text[start + i] != '\0'
               && tolower((unsigned char)text[start + i]) == tolower((unsigned char)word[i])) {
            i++;
        }
        if (i == word_length) {
            return 1;              /* every letter of word matched */
        }
    }
    return 0;
}

void search_books(const Library *lib)
{
    char word[TITLE_SIZE];
    ask_text("Part of the title or author: ", word, sizeof word);

    int found = 0;
    for (int i = 0; i < lib->count; i++) {
        const Book *b = &lib->books[i];
        if (contains_ignore_case(b->title, word) || contains_ignore_case(b->author, word)) {
            if (found == 0) {
                print_heading();
            }
            print_row(b);
            found++;
        }
    }
    if (found == 0) {
        printf("  No book matches \"%s\".\n", word);
    } else {
        printf("  %d book%s found.\n", found, found == 1 ? "" : "s");
    }
}

/* Find a book by its number. Returns NULL if there is no such book. */
Book *find_book(Library *lib, int number)
{
    for (int i = 0; i < lib->count; i++) {
        if (lib->books[i].number == number) {
            return &lib->books[i];
        }
    }
    return NULL;
}

/* Ask for a book number and return that book, or NULL if it does not exist. */
Book *ask_book(Library *lib, const char *question)
{
    int number = ask_whole(question, 1, 9999);
    Book *b = find_book(lib, number);
    if (b == NULL) {
        printf("  There is no book %d. Choose 1 to see the list.\n", number);
    }
    return b;
}

/* How many books this reader has now. Capitals are ignored, so
 * "asha" and "Asha" are the same reader. */
int count_loans(const Library *lib, const char *name)
{
    int loans = 0;
    for (int i = 0; i < lib->count; i++) {
        if (lib->books[i].borrower[0] != '\0'
            && compare_ignore_case(lib->books[i].borrower, name) == 0) {
            loans++;
        }
    }
    return loans;
}

void borrow_book(Library *lib)
{
    Book *b = ask_book(lib, "Number of the book to borrow: ");
    if (b == NULL) {
        return;
    }
    if (b->borrower[0] != '\0') {
        printf("  \"%s\" is already borrowed by %s.\n", b->title, b->borrower);
        return;
    }
    char name[NAME_SIZE];
    ask_text("Your name: ", name, sizeof name);
    int has = count_loans(lib, name);
    if (has >= MAX_LOANS) {
        printf("  %s already has %d books, the most one reader can borrow.\n", name, has);
        printf("  Please return one first (choose 5).\n");
        return;
    }
    snprintf(b->borrower, sizeof b->borrower, "%s", name);
    printf("  %s has borrowed \"%s\" (%d of %d).\n", b->borrower, b->title, has + 1, MAX_LOANS);
}

/* Show the books one reader has borrowed. */
void reader_books(const Library *lib)
{
    char name[NAME_SIZE];
    ask_text("Reader's name: ", name, sizeof name);

    int found = 0;
    for (int i = 0; i < lib->count; i++) {
        const Book *b = &lib->books[i];
        if (b->borrower[0] != '\0' && compare_ignore_case(b->borrower, name) == 0) {
            if (found == 0) {
                print_heading();
            }
            print_row(b);
            found++;
        }
    }
    if (found == 0) {
        printf("  %s has no books from the library.\n", name);
    } else {
        printf("  %s has %d of the %d books one reader can borrow.\n", name, found, MAX_LOANS);
    }
}

/* 1 if book i is borrowed and no book before it in the list has the same
 * reader, so each reader is met "for the first time" exactly once. */
int first_book_of_reader(const Library *lib, int i)
{
    const char *name = lib->books[i].borrower;
    if (name[0] == '\0') {
        return 0;                  /* on the shelf */
    }
    for (int j = 0; j < i; j++) {
        if (compare_ignore_case(lib->books[j].borrower, name) == 0) {
            return 0;
        }
    }
    return 1;
}

/* How many different readers have a book now. */
int count_readers(const Library *lib)
{
    int readers = 0;
    for (int i = 0; i < lib->count; i++) {
        readers += first_book_of_reader(lib, i);
    }
    return readers;
}

/* Numbers about the whole library: books, loans, readers, oldest and newest. */
void show_summary(const Library *lib)
{
    if (lib->count == 0) {
        printf("  The library has no books.\n");
        return;
    }

    int borrowed = 0;
    const Book *oldest = &lib->books[0];
    const Book *newest = &lib->books[0];
    for (int i = 0; i < lib->count; i++) {
        const Book *b = &lib->books[i];
        if (b->borrower[0] != '\0') {
            borrowed++;
        }
        if (b->year < oldest->year) {
            oldest = b;
        }
        if (b->year > newest->year) {
            newest = b;
        }
    }
    int readers = count_readers(lib);

    printf("  Books:    %d (room for %d more)\n", lib->count, MAX_BOOKS - lib->count);
    printf("  On shelf: %d\n", lib->count - borrowed);
    printf("  Borrowed: %d, by %d reader%s\n", borrowed, readers, readers == 1 ? "" : "s");
    printf("  Oldest:   \"%s\" (%d)\n", oldest->title, oldest->year);
    printf("  Newest:   \"%s\" (%d)\n", newest->title, newest->year);

    /* Each reader once, with how many books they have. */
    if (readers > 0) {
        printf("  Readers:\n");
    }
    for (int i = 0; i < lib->count; i++) {
        if (first_book_of_reader(lib, i)) {
            const char *name = lib->books[i].borrower;
            int has = count_loans(lib, name);
            printf("    %-28s %d book%s\n", name, has, has == 1 ? "" : "s");
        }
    }
}

void return_book(Library *lib)
{
    Book *b = ask_book(lib, "Number of the book to return: ");
    if (b == NULL) {
        return;
    }
    if (b->borrower[0] == '\0') {
        printf("  \"%s\" is already on the shelf.\n", b->title);
        return;
    }
    printf("  Thank you, %s. \"%s\" is back on the shelf.\n", b->borrower, b->title);
    b->borrower[0] = '\0';
}

/* Write every book to the file, one line each:
 *     number|year|title|author|borrower
 * Returns 1 if it worked. */
int save_library(const Library *lib)
{
    FILE *file = fopen(FILE_NAME, "w");
    if (file == NULL) {
        return 0;
    }
    fprintf(file, "# Library: number|year|title|author|borrower (empty if on the shelf)\n");
    fprintf(file, "next|%d\n", lib->next_number);   /* so a removed number is not given again */
    for (int i = 0; i < lib->count; i++) {
        const Book *b = &lib->books[i];
        fprintf(file, "%d|%d|%s|%s|%s\n", b->number, b->year, b->title, b->author, b->borrower);
    }
    /* fclose also writes out anything still waiting, so check it too */
    int ok = !ferror(file);
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}

void save_and_tell(const Library *lib)
{
    if (!save_library(lib)) {
        printf("  Could not save to %s. The change is kept only until you quit.\n", FILE_NAME);
    }
}

/* Cut a line at each | sign. Returns how many fields were found,
 * or -1 if there are more than max. */
int split_fields(char *line, char *fields[], int max)
{
    int count = 0;
    char *start = line;
    while (1) {
        if (count == max) {
            return -1;
        }
        fields[count++] = start;
        char *bar = strchr(start, '|');
        if (bar == NULL) {
            return count;
        }
        *bar = '\0';               /* end this field here */
        start = bar + 1;
    }
}

/* Check one line of the file and turn it into a book. Returns 1 if valid. */
int parse_book(char *line, Book *b)
{
    char *fields[5];
    int number, year;
    char extra;

    if (split_fields(line, fields, 5) != 5) {
        return 0;
    }
    if (sscanf(fields[0], "%d %c", &number, &extra) != 1 || number < 1 || number > 9999) {
        return 0;
    }
    if (sscanf(fields[1], "%d %c", &year, &extra) != 1 || year < 1450 || year > 2100) {
        return 0;
    }
    if (fields[2][0] == '\0' || strlen(fields[2]) >= TITLE_SIZE
        || fields[3][0] == '\0' || strlen(fields[3]) >= AUTHOR_SIZE
        || strlen(fields[4]) >= NAME_SIZE) {
        return 0;
    }
    b->number = number;
    b->year = year;
    strcpy(b->title, fields[2]);   /* safe: the lengths were checked above */
    strcpy(b->author, fields[3]);
    strcpy(b->borrower, fields[4]);
    return 1;
}

/* Read the books from the file. Returns 0 if there is no file yet.
 * Lines that are not valid are skipped with a message. */
int load_library(Library *lib)
{
    FILE *file = fopen(FILE_NAME, "r");
    if (file == NULL) {
        return 0;
    }

    char line[LINE_SIZE];
    int line_number = 0;
    lib->count = 0;
    lib->next_number = 1;

    while (fgets(line, sizeof line, file) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(file)) {
            /* Too long to be a book: skip the rest of this line. */
            int ch;
            while ((ch = fgetc(file)) != '\n' && ch != EOF) {
            }
            printf("  Line %d of %s is too long: skipped.\n", line_number, FILE_NAME);
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';   /* \r too, for files saved on Windows */
        if (line[0] == '#' || line[0] == '\0') {
            continue;                           /* a comment or an empty line */
        }
        if (strncmp(line, "next|", 5) == 0) {
            int next;
            char extra;
            if (sscanf(line + 5, "%d %c", &next, &extra) == 1 && next >= 1 && next <= 10000) {
                if (next > lib->next_number) {
                    lib->next_number = next;
                }
            } else {
                printf("  Line %d of %s has a bad next number: skipped.\n", line_number, FILE_NAME);
            }
            continue;
        }
        if (lib->count == MAX_BOOKS) {
            printf("  %s has more than %d books: the rest are skipped.\n", FILE_NAME, MAX_BOOKS);
            break;
        }

        Book b;
        if (!parse_book(line, &b)) {
            printf("  Line %d of %s is not a valid book: skipped.\n", line_number, FILE_NAME);
            continue;
        }
        if (find_book(lib, b.number) != NULL) {
            printf("  Line %d of %s repeats book number %d: skipped.\n",
                   line_number, FILE_NAME, b.number);
            continue;
        }
        lib->books[lib->count++] = b;           /* a struct can be copied with = */
        if (b.number >= lib->next_number) {
            lib->next_number = b.number + 1;
        }
    }
    if (ferror(file)) {
        printf("  Could not read all of %s.\n", FILE_NAME);
    }
    fclose(file);
    return 1;
}

/* Take a book out of the array. The books after it move up one place,
 * so the array has no gap, but every book keeps its own number. */
void delete_book(Library *lib, Book *b)
{
    int index = (int)(b - lib->books);     /* pointer minus array start = index */
    for (int i = index; i < lib->count - 1; i++) {
        lib->books[i] = lib->books[i + 1];
    }
    lib->count--;
}

/* Ask which book to remove, check it is on the shelf and confirm. */
void remove_book(Library *lib)
{
    Book *b = ask_book(lib, "Number of the book to remove: ");
    if (b == NULL) {
        return;
    }
    if (b->borrower[0] != '\0') {
        printf("  \"%s\" is borrowed by %s. Return it first.\n", b->title, b->borrower);
        return;
    }

    char answer[20];
    printf("  Remove \"%s\" by %s?\n", b->title, b->author);
    read_line("  Type 1 to remove it (Enter means no): ", answer, sizeof answer);
    trim(answer);
    if (strcmp(answer, "1") != 0) {
        printf("  Not removed.\n");
        return;
    }

    printf("  Removed \"%s\".\n", b->title);
    delete_book(lib, b);
}

/* Ask for new text, showing the old one. Enter keeps the old text.
 * Returns 1 if the text was changed. */
int ask_change(const char *label, char *text, int size)
{
    char question[120];
    char answer[TITLE_SIZE];
    snprintf(question, sizeof question, "%s [%s] (Enter keeps it): ", label, text);
    while (1) {
        read_line(question, answer, sizeof answer);
        trim(answer);
        if (answer[0] == '\0') {
            return 0;
        }
        if (strchr(answer, '|') == NULL) {
            break;
        }
        printf("  Please do not use the | sign.\n");
    }
    if (strcmp(answer, text) == 0) {
        return 0;
    }
    snprintf(text, size, "%s", answer);
    return 1;
}

/* Fix the title, author or year of a book. Its number stays the same. */
void edit_book(Library *lib)
{
    Book *b = ask_book(lib, "Number of the book to edit: ");
    if (b == NULL) {
        return;
    }

    int changes = 0;
    changes += ask_change("Title", b->title, sizeof b->title);
    changes += ask_change("Author", b->author, sizeof b->author);

    char question[60];
    char answer[20];
    snprintf(question, sizeof question, "Year [%d] (Enter keeps it): ", b->year);
    while (1) {
        read_line(question, answer, sizeof answer);
        trim(answer);
        if (answer[0] == '\0') {
            break;
        }
        int year;
        char extra;
        if (sscanf(answer, "%d %c", &year, &extra) == 1 && year >= 1450 && year <= 2100) {
            if (year != b->year) {
                b->year = year;
                changes++;
            }
            break;
        }
        printf("  Please type a year from 1450 to 2100, or press Enter.\n");
    }

    if (changes == 0) {
        printf("  Nothing changed.\n");
        return;
    }
    printf("  Book %d is now:\n", b->number);
    print_heading();
    print_row(b);
}

void add_from_keyboard(Library *lib)
{
    if (lib->count == MAX_BOOKS) {
        printf("  The library is full (%d books).\n", MAX_BOOKS);
        return;
    }
    if (lib->next_number > 9999) {
        printf("  All book numbers up to 9999 have been used.\n");
        return;
    }
    char title[TITLE_SIZE];
    char author[AUTHOR_SIZE];
    ask_text("Title: ", title, sizeof title);
    ask_text("Author: ", author, sizeof author);
    int year = ask_whole("Year (1450 to 2100): ", 1450, 2100);

    add_book(lib, title, author, year);
    printf("  Added as book %d.\n", lib->books[lib->count - 1].number);
}

int main(void)
{
    Library lib = {.count = 0, .next_number = 1};

    printf("Library\n");
    if (load_library(&lib)) {
        printf("Read %d book%s from %s.\n", lib.count, lib.count == 1 ? "" : "s", FILE_NAME);
    } else {
        /* First run: a few books to start with, so the list is not empty. */
        add_book(&lib, "The C Programming Language", "Kernighan and Ritchie", 1978);
        add_book(&lib, "Let Us C", "Yashavant Kanetkar", 1991);
        add_book(&lib, "Wings of Fire", "A. P. J. Abdul Kalam", 1999);
        add_book(&lib, "The Hobbit", "J. R. R. Tolkien", 1937);
        printf("No %s yet: starting with %d books.\n", FILE_NAME, lib.count);
        save_and_tell(&lib);
    }

    while (1) {
        printf("\n1. List books\n2. Add a book\n3. Search\n4. Borrow a book\n5. Return a book\n"
               "6. Remove a book\n7. Books a reader has\n8. Edit a book\n9. Summary\n10. Quit\n");
        int choice = ask_whole("Choose 1 to 10: ", 1, 10);

        if (choice == 1) {
            list_books(&lib);
        } else if (choice == 2) {
            add_from_keyboard(&lib);
            save_and_tell(&lib);
        } else if (choice == 3) {
            search_books(&lib);
        } else if (choice == 4) {
            borrow_book(&lib);
            save_and_tell(&lib);
        } else if (choice == 5) {
            return_book(&lib);
            save_and_tell(&lib);
        } else if (choice == 6) {
            remove_book(&lib);
            save_and_tell(&lib);
        } else if (choice == 7) {
            reader_books(&lib);
        } else if (choice == 8) {
            edit_book(&lib);
            save_and_tell(&lib);
        } else if (choice == 9) {
            show_summary(&lib);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
