/*
 * Tests for the library.
 *
 * Like test_life.c, this file #includes library.c, so it tests the very
 * same functions the program uses. library.c has its own main(), so we
 * rename it to library_main() before including it. FILE_NAME is set
 * first, so the tests save to test_library.txt and never touch your
 * library.txt.
 *
 * Compile and run (from this folder):
 *     gcc -std=c17 -Wall -Wextra test_library.c -o test_library
 *     ./test_library       (Windows PowerShell: .\test_library.exe)
 * It prints one line per group of checks and exits with 0 if everything passed.
 */

#define FILE_NAME "test_library.txt"
#define main library_main
#include "library.c"
#undef main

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

/* An empty library, ready for a test. */
void start_empty(Library *lib)
{
    lib->count = 0;
    lib->next_number = 1;
}

void test_text_helpers(void)
{
    char text[40] = "   Let Us C  \t";
    trim(text);
    check(strcmp(text, "Let Us C") == 0, "trim should remove spaces and tabs at both ends");

    char blank[10] = "    ";
    trim(blank);
    check(blank[0] == '\0', "trim of only spaces should leave empty text");

    check(contains_ignore_case("The C Programming Language", "c prog"),
          "\"c prog\" should be found in the title, ignoring capitals");
    check(contains_ignore_case("Wings of Fire", "FIRE"), "a word at the very end should be found");
    check(!contains_ignore_case("Let Us C", "Let Us C++"), "a longer word should not be found");
    check(!contains_ignore_case("The Hobbit", "rabbit"), "a missing word should not be found");

    check(compare_ignore_case("let us c", "Let Us C") == 0, "capitals should not matter when comparing");
    check(compare_ignore_case("apple", "Banana") < 0, "apple should come before Banana");
    check(compare_ignore_case("Hobbit", "Hob") > 0, "a longer text should come after its start");
    printf("text helpers: done\n");
}

void test_numbers(void)
{
    Library lib;
    start_empty(&lib);
    add_book(&lib, "First", "A", 2000);
    add_book(&lib, "Second", "B", 2001);
    add_book(&lib, "Third", "C", 2002);
    check(lib.count == 3, "3 books should be added");
    check(lib.books[2].number == 3, "the third book should get number 3");
    check(lib.books[0].borrower[0] == '\0', "a new book should be on the shelf");

    delete_book(&lib, find_book(&lib, 2));
    check(lib.count == 2, "removing a book should leave 2");
    check(find_book(&lib, 2) == NULL, "book 2 should be gone");
    check(find_book(&lib, 3) != NULL && strcmp(find_book(&lib, 3)->title, "Third") == 0,
          "book 3 should keep its number after book 2 is removed");

    add_book(&lib, "Fourth", "D", 2003);
    check(lib.books[2].number == 4, "a new book should get 4, never the removed 2");

    start_empty(&lib);
    for (int i = 0; i < MAX_BOOKS; i++) {
        add_book(&lib, "Book", "Author", 2000);
    }
    check(add_book(&lib, "One too many", "Author", 2000) == 0, "a full library should refuse a book");
    check(lib.count == MAX_BOOKS, "a full library should keep 50 books");
    printf("book numbers: done\n");
}

void test_loans(void)
{
    Library lib;
    start_empty(&lib);
    add_book(&lib, "First", "A", 2000);
    add_book(&lib, "Second", "B", 2001);
    add_book(&lib, "Third", "C", 2002);
    strcpy(lib.books[0].borrower, "Asha");
    strcpy(lib.books[2].borrower, "ASHA");

    check(count_loans(&lib, "asha") == 2, "Asha and ASHA should be the same reader with 2 books");
    check(count_loans(&lib, "Ravi") == 0, "a reader with no books should have 0");
    check(count_loans(&lib, "Ash") == 0, "part of a name should not count as the reader");

    check(count_readers(&lib) == 1, "Asha and ASHA should be counted as 1 reader");
    check(first_book_of_reader(&lib, 0) && !first_book_of_reader(&lib, 2),
          "a reader should be met for the first time at their first book only");
    check(!first_book_of_reader(&lib, 1), "a book on the shelf should have no reader");
    strcpy(lib.books[1].borrower, "Ravi");
    check(count_readers(&lib) == 2, "after Ravi borrows a book there should be 2 readers");
    start_empty(&lib);
    check(count_readers(&lib) == 0, "an empty library should have 0 readers");
    printf("loans: done\n");
}

void test_sorting(void)
{
    Library lib;
    start_empty(&lib);
    add_book(&lib, "wings of Fire", "Kalam", 1999);
    add_book(&lib, "Let Us C", "Kanetkar", 1991);
    add_book(&lib, "The Hobbit", "Tolkien", 1937);

    const Book *order[MAX_BOOKS];
    for (int i = 0; i < lib.count; i++) {
        order[i] = &lib.books[i];
    }
    qsort(order, lib.count, sizeof order[0], by_title);
    check(order[0]->number == 2 && order[1]->number == 3 && order[2]->number == 1,
          "by title: Let Us C, The Hobbit, then wings of Fire");
    check(lib.books[0].number == 1, "sorting should not move the books themselves");

    qsort(order, lib.count, sizeof order[0], by_year);
    check(order[0]->year == 1937 && order[2]->year == 1999, "by year: oldest first");

    qsort(order, lib.count, sizeof order[0], by_number);
    check(order[0]->number == 1 && order[2]->number == 3, "by number: 1, 2, 3");
    printf("sorting: done\n");
}

void test_parse_book(void)
{
    Book b;
    char good[] = "7|1978|The C Programming Language|Kernighan and Ritchie|Asha";
    check(parse_book(good, &b) == 1, "a good line should be read");
    check(b.number == 7 && b.year == 1978, "number and year should be read");
    check(strcmp(b.author, "Kernighan and Ritchie") == 0 && strcmp(b.borrower, "Asha") == 0,
          "author and borrower should be read");

    char on_shelf[] = "2|1991|Let Us C|Kanetkar|";
    check(parse_book(on_shelf, &b) == 1 && b.borrower[0] == '\0', "an empty borrower means on the shelf");

    char missing[] = "3|1999|Wings of Fire|Kalam";
    check(parse_book(missing, &b) == 0, "a line with 4 fields should be refused");
    char extra[] = "3|1999|Wings of Fire|Kalam||more";
    check(parse_book(extra, &b) == 0, "a line with 6 fields should be refused");
    char bad_year[] = "3|1300|Wings of Fire|Kalam|";
    check(parse_book(bad_year, &b) == 0, "a year before 1450 should be refused");
    char bad_number[] = "3x|1999|Wings of Fire|Kalam|";
    check(parse_book(bad_number, &b) == 0, "a number with letters should be refused");
    char no_title[] = "3|1999||Kalam|";
    check(parse_book(no_title, &b) == 0, "an empty title should be refused");
    char long_author[] = "3|1999|Title|An author name that is much longer than forty letters|";
    check(parse_book(long_author, &b) == 0, "an author that does not fit should be refused");
    printf("reading a line: done\n");
}

void test_save_and_load(void)
{
    Library saved, loaded;
    start_empty(&saved);
    add_book(&saved, "First", "A", 2000);
    add_book(&saved, "Second", "B", 2001);
    add_book(&saved, "Third", "C", 2002);
    strcpy(saved.books[1].borrower, "Ravi");
    delete_book(&saved, find_book(&saved, 3));   /* next number stays 4 */

    check(save_library(&saved) == 1, "saving should work");
    check(load_library(&loaded) == 1, "the saved file should be found");
    check(loaded.count == 2, "2 books should be read back");
    check(loaded.next_number == 4, "the next number 4 should be read back, so 3 is not reused");
    check(loaded.books[1].number == 2 && strcmp(loaded.books[1].title, "Second") == 0,
          "book 2 should be read back with its title");
    check(strcmp(loaded.books[1].borrower, "Ravi") == 0, "the borrower should be read back");

    /* A file written by hand, with Windows line ends and some bad lines. */
    FILE *file = fopen(FILE_NAME, "w");
    if (file == NULL) {
        check(0, "could not write the test file");
        return;
    }
    fprintf(file, "# a comment\r\n");
    fprintf(file, "\r\n");
    fprintf(file, "5|2001|Good book|Someone|\r\n");
    fprintf(file, "6|1200|Too old|Someone|\r\n");
    fprintf(file, "5|2002|Same number|Someone|\r\n");
    fprintf(file, "9|2003|Another good book|Someone else|Asha\r\n");
    fclose(file);

    printf("(the next 2 messages are expected)\n");
    check(load_library(&loaded) == 1, "the hand-written file should be found");
    check(loaded.count == 2, "only the 2 good lines should be read");
    check(loaded.next_number == 10, "with no next line, the next number should be after the highest");
    check(strcmp(loaded.books[1].borrower, "Asha") == 0, "the \\r of a Windows line end should be removed");

    remove(FILE_NAME);
    check(load_library(&loaded) == 0, "a missing file should be reported");
    printf("saving and loading: done\n");
}

int main(void)
{
    test_text_helpers();
    test_numbers();
    test_loans();
    test_sorting();
    test_parse_book();
    test_save_and_load();

    printf("\n%d checks, %d failed.\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
