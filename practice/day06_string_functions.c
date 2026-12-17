/* Day 6: writing strlen, strcpy, strcat and strcmp by hand
 *
 * A C string is an array of characters that ends with '\0'. Every
 * function here is a loop that runs until it meets that '\0'. Each
 * answer is checked against the real function from <string.h>.
 *
 * Shows: the '\0' at the end of strings, const char *, and making sure
 *        the array is big enough before joining.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define TEXT_SIZE 50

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

int my_strlen(const char *s)
{
    int length = 0;
    while (s[length] != '\0') {
        length++;
    }
    return length;
}

void my_strcpy(char *to, const char *from)
{
    int i = 0;
    while (from[i] != '\0') {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';                  /* do not forget the end mark */
}

void my_strcat(char *to, const char *from)
{
    my_strcpy(to + my_strlen(to), from);
}

/* 0 if equal, negative if a comes first, positive if b comes first. */
int my_strcmp(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

/* Only the sign of strcmp matters, so turn it into -1, 0 or 1. */
int sign(int n)
{
    return (n > 0) - (n < 0);
}

int main(void)
{
    char first[TEXT_SIZE], second[TEXT_SIZE];
    char joined[2 * TEXT_SIZE];    /* room for both texts */
    char check[2 * TEXT_SIZE];

    read_line("First text (up to 48 characters): ", first, sizeof first);
    read_line("Second text (up to 48 characters): ", second, sizeof second);

    printf("\nLengths: %d and %d\n", my_strlen(first), my_strlen(second));

    my_strcpy(joined, first);
    my_strcat(joined, second);
    printf("Joined:  \"%s\"\n", joined);

    int order = sign(my_strcmp(first, second));
    if (order == 0) {
        printf("Order:   the texts are the same\n");
    } else {
        printf("Order:   \"%s\" comes first (capitals come before small letters)\n",
               order < 0 ? first : second);
    }

    strcpy(check, first);
    strcat(check, second);
    int same = (size_t)my_strlen(first) == strlen(first)
               && strcmp(joined, check) == 0
               && order == sign(strcmp(first, second));
    printf("Same answers as <string.h>: %s\n", same ? "yes" : "NO, there is a bug");
    return same ? 0 : 1;
}
