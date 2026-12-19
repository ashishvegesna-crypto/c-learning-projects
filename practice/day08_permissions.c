/* Day 8: file permissions as bit flags
 *
 * On Linux every file has 9 yes/no permissions: read (r), write (w) and
 * run (x, "execute") for three kinds of people: the owner (u, "user"),
 * the group (g) and everyone else (o, "others"). 9 yes/no values fit in
 * the bits of one int:
 *
 *     owner  group  others
 *     r w x  r w x  r w x
 *     8 7 6  5 4 3  2 1 0     <- bit number
 *
 * Each group of 3 bits is one octal digit (0 to 7, since r = 4, w = 2,
 * x = 1), so the permissions are usually written as 3 octal digits:
 * 754 means rwx for the owner, r-x for the group and r-- for others.
 * In C a number that starts with 0 is octal, so 0754 is the same 9 bits.
 *
 * Changes are typed like the chmod command: u+x gives the owner the
 * right to run the file, go-w takes writing away from the group and
 * others, and a=r sets everyone to read only (a means all three).
 *
 * Shows: bit masks, | to turn bits on, & ~ to turn them off, & to test
 *        one, << to build a mask, octal numbers, and an enum of flags.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strlen */

/* One flag per bit. 0400 is octal: bit 8. */
enum {
    OWNER_READ = 0400, OWNER_WRITE = 0200, OWNER_RUN = 0100,
    GROUP_READ = 0040, GROUP_WRITE = 0020, GROUP_RUN = 0010,
    OTHER_READ = 0004, OTHER_WRITE = 0002, OTHER_RUN = 0001
};

#define ALL_BITS 0777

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

/* Write the 9 bits as rwxr-xr-- into text (which needs room for 10). */
void to_letters(int mode, char text[])
{
    const char *letters = "rwxrwxrwx";
    for (int i = 0; i < 9; i++) {
        int bit = 1 << (8 - i);              /* bit 8 first, bit 0 last */
        text[i] = (mode & bit) ? letters[i] : '-';
    }
    text[9] = '\0';
}

void show(int mode)
{
    char letters[10];
    to_letters(mode, letters);

    printf("  Octal %03o   letters %s   bits ", mode, letters);
    for (int bit = 8; bit >= 0; bit--) {
        printf("%d", (mode >> bit) & 1);
        if (bit == 6 || bit == 3) {
            printf(" ");
        }
    }
    printf("\n");

    const char *names[3] = { "Owner", "Group", "Others" };
    for (int i = 0; i < 3; i++) {
        /* Shift this person's 3 bits down to bits 2, 1 and 0, where they
         * line up with the OTHER_ flags. */
        int bits = (mode >> (6 - 3 * i)) & 7;
        printf("  %-7s", names[i]);
        if (bits == 0) {
            printf(" nothing");
        }
        if (bits & OTHER_READ) {
            printf(" read");
        }
        if (bits & OTHER_WRITE) {
            printf(" write");
        }
        if (bits & OTHER_RUN) {
            printf(" run");
        }
        printf("\n");
    }
    if (mode & OTHER_WRITE) {
        printf("  Careful: everyone can change this file.\n");
    }
    if (!(mode & OWNER_READ)) {
        printf("  Careful: even the owner cannot read this file.\n");
    }
}

/* "754" -> 0754. Returns -1 if the text is not 3 octal digits. */
int from_octal(const char *text)
{
    if (strlen(text) != 3) {
        return -1;
    }
    int mode = 0;
    for (int i = 0; i < 3; i++) {
        if (text[i] < '0' || text[i] > '7') {
            return -1;
        }
        mode = mode * 8 + (text[i] - '0');   /* like base 10, but times 8 */
    }
    return mode;
}

/* "rwxr-xr--" -> 0754. Returns -1 if a letter is wrong. */
int from_letters(const char *text)
{
    const char *letters = "rwxrwxrwx";
    if (strlen(text) != 9) {
        return -1;
    }
    int mode = 0;
    for (int i = 0; i < 9; i++) {
        if (text[i] == letters[i]) {
            mode |= 1 << (8 - i);
        } else if (text[i] != '-') {
            return -1;
        }
    }
    return mode;
}

/* Apply a change such as u+x, go-w or a=r. Returns 0 if it is not valid. */
int change(int *mode, const char *text)
{
    int who = 0;
    int i = 0;

    for (; text[i] != '\0' && strchr("ugoa", text[i]) != NULL; i++) {
        if (text[i] == 'u') {
            who |= 0700;
        } else if (text[i] == 'g') {
            who |= 0070;
        } else if (text[i] == 'o') {
            who |= 0007;
        } else {
            who |= 0777;
        }
    }
    if (who == 0) {
        who = 0777;                  /* chmod +x means a+x */
    }

    char how = text[i];
    if (how != '+' && how != '-' && how != '=') {
        return 0;
    }
    i++;

    /* r, w and x in all three places; who then picks the places. */
    int what = 0;
    for (; text[i] != '\0'; i++) {
        if (text[i] == 'r') {
            what |= 0444;
        } else if (text[i] == 'w') {
            what |= 0222;
        } else if (text[i] == 'x') {
            what |= 0111;
        } else {
            return 0;
        }
    }
    int bits = who & what;

    if (how == '+') {
        *mode |= bits;               /* turn these bits on */
    } else if (how == '-') {
        *mode &= ~bits;              /* turn these bits off */
    } else {
        *mode = (*mode & ~who) | bits;   /* clear who's bits, then set */
    }
    *mode &= ALL_BITS;
    return 1;
}

int main(void)
{
    int mode = 0644;                 /* rw-r--r--: a normal text file */
    char line[100];

    printf("File permissions as 9 bits. The file starts as 644.\n");
    while (1) {
        printf("\n");
        show(mode);
        printf("1. Type octal (754)   2. Type letters (rwxr-xr--)\n"
               "3. Change like chmod (u+x, go-w, a=r)   4. Quit\n");
        int choice = ask_whole("Choose 1 to 4: ", 1, 4);

        if (choice == 1) {
            read_line("Three octal digits (0 to 7 each): ", line, sizeof line);
            int value = from_octal(line);
            if (value < 0) {
                printf("  That is not 3 digits from 0 to 7, such as 755.\n");
            } else {
                mode = value;
            }
        } else if (choice == 2) {
            read_line("Nine letters, - for no (rwxr-xr--): ", line, sizeof line);
            int value = from_letters(line);
            if (value < 0) {
                printf("  Use r, w, x or - in the order rwxrwxrwx, such as rw-r-----.\n");
            } else {
                mode = value;
            }
        } else if (choice == 3) {
            read_line("Change (who u/g/o/a, then + - or =, then r/w/x): ", line, sizeof line);
            if (!change(&mode, line)) {
                printf("  Try something like u+x, go-w, a=r or o=.\n");
            }
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
