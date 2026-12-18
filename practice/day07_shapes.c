/* Day 7: shapes with an enum and a union
 *
 * A circle needs a radius, a rectangle needs a width and a height, and a
 * square needs one side. A union keeps these different sizes in the SAME
 * piece of memory, so a shape only takes the room of its biggest member.
 * An enum remembers which kind of shape it is, so we know which member
 * of the union is the one to read.
 *
 * Shows: enum with named values, union inside a struct, switch on an
 *        enum, and sizeof to compare a union with a struct.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_SHAPES 8
#define PI 3.14159265358979

typedef enum {
    CIRCLE,                   /* 0 */
    RECTANGLE,                /* 1 */
    SQUARE                    /* 2 */
} ShapeKind;

typedef struct {
    ShapeKind kind;           /* says which member of the union is in use */
    union {
        struct { double radius; } circle;
        struct { double width, height; } rectangle;
        struct { double side; } square;
    } size;
} Shape;

/* The same three members, but in a struct: each gets its own memory. */
typedef struct {
    struct { double radius; } circle;
    struct { double width, height; } rectangle;
    struct { double side; } square;
} AllSizes;

const char *kind_names[] = {"circle", "rectangle", "square"};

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

/* Ask for a length above 0 and up to 1000, such as 2.5 */
double ask_length(const char *question)
{
    char line[100];
    double value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%lf %c", &value, &extra) == 1 && value > 0 && value <= 1000) {
            return value;
        }
        printf("  Please type a length above 0 and up to 1000, such as 2.5\n");
    }
}

Shape ask_shape(void)
{
    Shape s;

    printf("1. Circle\n2. Rectangle\n3. Square\n");
    s.kind = (ShapeKind)(ask_whole("Kind of shape (1 to 3): ", 1, 3) - 1);

    switch (s.kind) {
    case CIRCLE:
        s.size.circle.radius = ask_length("Radius: ");
        break;
    case RECTANGLE:
        s.size.rectangle.width = ask_length("Width: ");
        s.size.rectangle.height = ask_length("Height: ");
        break;
    case SQUARE:
        s.size.square.side = ask_length("Side: ");
        break;
    }
    return s;
}

double area(const Shape *s)
{
    switch (s->kind) {
    case CIRCLE:
        return PI * s->size.circle.radius * s->size.circle.radius;
    case RECTANGLE:
        return s->size.rectangle.width * s->size.rectangle.height;
    case SQUARE:
        return s->size.square.side * s->size.square.side;
    }
    return 0;                 /* not reached: every kind is handled above */
}

double perimeter(const Shape *s)
{
    switch (s->kind) {
    case CIRCLE:
        return 2 * PI * s->size.circle.radius;
    case RECTANGLE:
        return 2 * (s->size.rectangle.width + s->size.rectangle.height);
    case SQUARE:
        return 4 * s->size.square.side;
    }
    return 0;
}

/* Write a short description such as "circle, radius 2.5" into text. */
void describe(const Shape *s, char *text, int size)
{
    switch (s->kind) {
    case CIRCLE:
        snprintf(text, size, "circle, radius %g", s->size.circle.radius);
        break;
    case RECTANGLE:
        snprintf(text, size, "rectangle, %g x %g", s->size.rectangle.width, s->size.rectangle.height);
        break;
    case SQUARE:
        snprintf(text, size, "square, side %g", s->size.square.side);
        break;
    }
}

void list_shapes(const Shape shapes[], int count)
{
    if (count == 0) {
        printf("  No shapes yet.\n");
        return;
    }

    double total = 0;
    int largest = 0;
    printf("  %-3s %-28s %12s %12s\n", "No.", "Shape", "Area", "Perimeter");
    for (int i = 0; i < count; i++) {
        char text[60];
        describe(&shapes[i], text, sizeof text);
        printf("  %-3d %-28s %12.2f %12.2f\n", i + 1, text, area(&shapes[i]), perimeter(&shapes[i]));
        total += area(&shapes[i]);
        if (area(&shapes[i]) > area(&shapes[largest])) {
            largest = i;
        }
    }
    printf("  Total area: %.2f\n", total);
    printf("  Largest: shape %d (%s)\n", largest + 1, kind_names[shapes[largest].kind]);
}

int main(void)
{
    Shape shapes[MAX_SHAPES];
    int count = 0;

    printf("Memory used:\n");
    printf("  a double:                      %2d bytes\n", (int)sizeof(double));
    printf("  the union of the three sizes:  %2d bytes (only the biggest member)\n",
           (int)sizeof shapes[0].size);
    printf("  a struct of the three sizes:   %2d bytes (every member)\n", (int)sizeof(AllSizes));
    printf("  a whole Shape (enum + union):  %2d bytes\n", (int)sizeof(Shape));

    while (1) {
        printf("\n1. Add a shape\n2. List shapes\n3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 1) {
            if (count == MAX_SHAPES) {
                printf("  The list is full (%d shapes).\n", MAX_SHAPES);
                continue;
            }
            shapes[count] = ask_shape();
            char text[60];
            describe(&shapes[count], text, sizeof text);
            printf("  Added: %s\n", text);
            count++;
        } else if (choice == 2) {
            list_shapes(shapes, count);
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
