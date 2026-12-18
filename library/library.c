/* Library: a small book list in the terminal
 *
 * Keeps up to 50 books in an array of structs. Each book gets a number
 * that never changes, so it can be found again later.
 *
 * Build and run:
 *     gcc -std=c17 -Wall -Wextra library.c -o library
 *     ./library          (Windows PowerShell: .\library.exe)
 */

#include <ctype.h>    /* isspace */
#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen, memmove */

#define MAX_BOOKS 50
#define TITLE_SIZE 60
#define AUTHOR_SIZE 40

typedef struct {
    int number;                    /* given once and never reused */
    char title[TITLE_SIZE];
    char author[AUTHOR_SIZE];
    int year;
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

/* Ask for text that is not empty. Long text is cut to fit. */
void ask_text(const char *question, char *text, int size)
{
    while (1) {
        read_line(question, text, size);
        trim(text);
        if (text[0] != '\0') {
            return;
        }
        printf("  Please type something.\n");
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
    lib->count++;
    return 1;
}

void list_books(const Library *lib)
{
    if (lib->count == 0) {
        printf("  The library is empty.\n");
        return;
    }
    printf("  %-4s %-34s %-22s %s\n", "No.", "Title", "Author", "Year");
    for (int i = 0; i < lib->count; i++) {
        const Book *b = &lib->books[i];
        /* %.34s prints at most 34 characters, so the columns stay in line */
        printf("  %-4d %-34.34s %-22.22s %d\n", b->number, b->title, b->author, b->year);
    }
    printf("  %d book%s.\n", lib->count, lib->count == 1 ? "" : "s");
}

void add_from_keyboard(Library *lib)
{
    if (lib->count == MAX_BOOKS) {
        printf("  The library is full (%d books).\n", MAX_BOOKS);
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

    /* A few books to start with, so the list is not empty. */
    add_book(&lib, "The C Programming Language", "Kernighan and Ritchie", 1978);
    add_book(&lib, "Let Us C", "Yashavant Kanetkar", 1991);
    add_book(&lib, "Wings of Fire", "A. P. J. Abdul Kalam", 1999);
    add_book(&lib, "The Hobbit", "J. R. R. Tolkien", 1937);

    printf("Library\n");
    while (1) {
        printf("\n1. List books\n2. Add a book\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 1) {
            list_books(&lib);
        } else if (choice == 2) {
            add_from_keyboard(&lib);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
