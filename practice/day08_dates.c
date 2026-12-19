/* Day 8: dates with a struct
 *
 * A date is three numbers that belong together, so it is a struct:
 * day, month and year. To find the days between two dates, or the date
 * 100 days from now, it is easiest to turn a date into one number: how
 * many days it is from 1 January of year 1. Then "days between" is a
 * subtraction, and "100 days later" is an addition and turning the
 * number back into a date.
 *
 * The calendar is the one we use now (Gregorian), counted backwards for
 * old years too. Leap years: every 4th year, but not every 100th, but
 * again every 400th (2000 was a leap year, 1900 was not).
 * 1 January of year 1 is a Monday in this calendar.
 *
 * Dates are typed as DD-MM-YYYY or DD/MM/YYYY, for example 19-12-2026.
 *
 * Shows: a struct passed and returned by value, a const array of month
 *        lengths, checking input fully, and turning a date into a number
 *        and back.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

typedef struct {
    int day;
    int month;
    int year;
} Date;

const char *MONTH_NAMES[12] = {
    "January", "February", "March", "April", "May", "June", "July",
    "August", "September", "October", "November", "December"
};
const char *DAY_NAMES[7] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
};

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
long ask_whole(const char *question, long min, long max)
{
    char line[100];
    long value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%ld %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %ld to %ld.\n", min, max);
    }
}

int is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    static const int LENGTHS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month == 2 && is_leap(year)) {
        return 29;
    }
    return LENGTHS[month - 1];
}

/* Days in all the years before this one (from year 1). */
long days_before_year(int year)
{
    long y = year - 1;
    return 365 * y + y / 4 - y / 100 + y / 400;   /* plus one for each leap year */
}

/* Which day of its year a date is: 1 January is 1. */
int day_of_year(Date d)
{
    int total = d.day;
    for (int m = 1; m < d.month; m++) {
        total += days_in_month(m, d.year);
    }
    return total;
}

/* 1 January of year 1 is day 1. */
long to_number(Date d)
{
    return days_before_year(d.year) + day_of_year(d);
}

/* The opposite of to_number. */
Date from_number(long number)
{
    Date d;

    /* A first guess for the year (a year is about 365.2425 days long),
     * then move it until the number falls inside that year. */
    d.year = (int)(number / 365.2425) + 1;
    while (days_before_year(d.year) >= number) {
        d.year--;
    }
    while (days_before_year(d.year + 1) < number) {
        d.year++;
    }

    int left = (int)(number - days_before_year(d.year));   /* 1 to 366 */
    d.month = 1;
    while (left > days_in_month(d.month, d.year)) {
        left -= days_in_month(d.month, d.year);
        d.month++;
    }
    d.day = left;
    return d;
}

const char *weekday(Date d)
{
    return DAY_NAMES[(to_number(d) - 1) % 7];
}

void print_date(Date d)
{
    printf("%s %d %s %d", weekday(d), d.day, MONTH_NAMES[d.month - 1], d.year);
}

/* Ask until a correct date is typed. */
Date ask_date(const char *question)
{
    char line[100];
    Date d;
    char sep1, sep2, extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%d%c%d%c%d %c", &d.day, &sep1, &d.month, &sep2, &d.year, &extra) != 5
            || (sep1 != '-' && sep1 != '/') || sep2 != sep1) {
            printf("  Please type the date as DD-MM-YYYY, for example 19-12-2026.\n");
        } else if (d.year < 1 || d.year > 9999) {
            printf("  The year must be from 1 to 9999.\n");
        } else if (d.month < 1 || d.month > 12) {
            printf("  The month must be from 1 to 12.\n");
        } else if (d.day < 1 || d.day > days_in_month(d.month, d.year)) {
            printf("  %s %d has %d days.\n", MONTH_NAMES[d.month - 1], d.year,
                   days_in_month(d.month, d.year));
        } else {
            return d;
        }
    }
}

void about_one_date(void)
{
    Date d = ask_date("Date (DD-MM-YYYY): ");
    int number = day_of_year(d);
    int year_length = is_leap(d.year) ? 366 : 365;

    printf("  ");
    print_date(d);
    printf("\n  Day %d of %d in the year, %d left.\n", number, year_length, year_length - number);
    printf("  %d %s a leap year.\n", d.year, is_leap(d.year) ? "is" : "is not");
}

void days_between(void)
{
    Date first = ask_date("First date (DD-MM-YYYY): ");
    Date second = ask_date("Second date (DD-MM-YYYY): ");
    long difference = to_number(second) - to_number(first);
    long days = difference < 0 ? -difference : difference;

    printf("  From ");
    print_date(first);
    printf("\n  to   ");
    print_date(second);
    printf("\n  is %ld day%s", days, days == 1 ? "" : "s");
    if (days >= 7) {
        printf(" (%ld week%s and %ld day%s)", days / 7, days / 7 == 1 ? "" : "s",
               days % 7, days % 7 == 1 ? "" : "s");
    }
    printf("%s.\n", difference < 0 ? ", going backwards" : "");
}

void add_days(void)
{
    Date start = ask_date("Start date (DD-MM-YYYY): ");
    long change = ask_whole("Days to add (use a minus sign to go back, -100000 to 100000): ",
                            -100000, 100000);
    long number = to_number(start) + change;

    if (number < 1 || number > to_number((Date){ 31, 12, 9999 })) {
        printf("  That goes outside the years 1 to 9999.\n");
        return;
    }
    Date result = from_number(number);
    printf("  %ld day%s %s ", change < 0 ? -change : change,
           (change == 1 || change == -1) ? "" : "s", change < 0 ? "before" : "after");
    print_date(start);
    printf("\n  is ");
    print_date(result);
    printf(".\n");
}

int main(void)
{
    while (1) {
        printf("\n1. Day of the week and day of the year\n"
               "2. Days between two dates\n"
               "3. Add or take away days\n"
               "4. Quit\n");
        int choice = (int)ask_whole("Choose 1 to 4: ", 1, 4);

        if (choice == 1) {
            about_one_date();
        } else if (choice == 2) {
            days_between();
        } else if (choice == 3) {
            add_days();
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
