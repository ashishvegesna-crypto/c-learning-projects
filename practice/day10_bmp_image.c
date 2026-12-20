/* Day 10: draw the Mandelbrot set into a BMP picture file, byte by byte
 *
 * A .bmp file is one of the simplest picture formats, and any picture
 * viewer on Windows or Linux can open it. It is a binary file:
 *
 *   - a 14-byte file header: the letters "BM", the size of the whole
 *     file, and where the pixels start (byte 54),
 *   - a 40-byte info header: width, height, 24 bits per pixel, ...,
 *   - the pixels, 3 bytes each in the order blue, green, red. The rows
 *     are stored from the BOTTOM of the picture up, and each row is
 *     padded with zero bytes so its length is a multiple of 4.
 *
 * Numbers in the headers are "little-endian": the lowest byte first. We
 * write each byte ourselves with fputc and >> instead of fwrite-ing a
 * struct, because the compiler may put padding inside a struct, and a
 * computer that keeps numbers the other way round would write them
 * backwards. day08_hex_dump.c can show the bytes of the file afterwards.
 *
 * The picture is the Mandelbrot set. For each pixel, take the point c
 * on the plane and repeat z = z * z + c, starting from z = 0. If z stays
 * close to 0 forever, c is in the set (black). If it flies away, the
 * number of steps it took picks the colour. Only + and * are needed.
 *
 * Shows: writing a binary file with "wb" and fputc, little-endian bytes
 *        with >> and &, row padding with %, reading the header back
 *        with fread to check it, and double arithmetic in a loop.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */
#include <stdint.h>   /* uint32_t */

#define HEADER_SIZE 54
#define DEFAULT_FILE "mandelbrot.bmp"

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* Write a number as 2 or 4 bytes, the lowest byte first. */
void put_u16(FILE *f, unsigned value)
{
    fputc(value & 0xFF, f);
    fputc((value >> 8) & 0xFF, f);
}

void put_u32(FILE *f, uint32_t value)
{
    for (int i = 0; i < 4; i++) {
        fputc((int)((value >> (8 * i)) & 0xFF), f);
    }
}

/* Read them back the same way. */
uint32_t get_u32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

/* Steps before z = z * z + c leaves the circle of radius 2, or
 * max_steps if it never does (then c is in the set). */
int mandelbrot_steps(double cx, double cy, int max_steps)
{
    double x = 0.0, y = 0.0;
    int steps = 0;
    while (steps < max_steps && x * x + y * y <= 4.0) {
        /* (x + iy)^2 = x*x - y*y + 2xy i */
        double new_x = x * x - y * y + cx;
        y = 2.0 * x * y + cy;
        x = new_x;
        steps++;
    }
    return steps;
}

/* The point on the plane for pixel (col, row): x from -2.5 to 1.0, and
 * y chosen so the squares of the plane stay square in the picture. */
void pixel_to_point(int col, int row, int width, int height, double *cx, double *cy)
{
    double scale = 3.5 / width;
    *cx = -2.5 + col * scale;
    *cy = (height / 2.0 - row) * scale;
}

/* A smooth colour: dark blue for points that escape quickly, then
 * light blue, yellow and red for points that take longer. t goes from
 * 0 (escaped at once) to 1 (took the most steps). */
void colour_for(int steps, int max_steps, unsigned char rgb[3])
{
    if (steps == max_steps) {
        rgb[0] = rgb[1] = rgb[2] = 0;          /* in the set: black */
        return;
    }
    double t = (double)steps / max_steps;
    double s = 1.0 - t;
    rgb[0] = (unsigned char)(9.0 * s * t * t * t * 255.0);
    rgb[1] = (unsigned char)(15.0 * s * s * t * t * 255.0);
    rgb[2] = (unsigned char)(8.5 * s * s * s * t * 255.0);
}

/* Returns 1 if the whole file was written. */
int write_bmp(const char *name, int width, int height, int max_steps)
{
    int row_bytes = width * 3;
    int padding = (4 - row_bytes % 4) % 4;
    uint32_t pixel_bytes = (uint32_t)(row_bytes + padding) * (uint32_t)height;

    FILE *f = fopen(name, "wb");    /* "b": no \n to \r\n changes on Windows */
    if (f == NULL) {
        printf("  Could not create %s.\n", name);
        return 0;
    }

    /* File header (14 bytes) */
    fputc('B', f);
    fputc('M', f);
    put_u32(f, HEADER_SIZE + pixel_bytes);   /* size of the whole file */
    put_u32(f, 0);                           /* two unused 16-bit fields */
    put_u32(f, HEADER_SIZE);                 /* where the pixels start */

    /* Info header (40 bytes) */
    put_u32(f, 40);
    put_u32(f, (uint32_t)width);
    put_u32(f, (uint32_t)height);            /* positive: rows go bottom up */
    put_u16(f, 1);                           /* one colour plane */
    put_u16(f, 24);                          /* bits per pixel */
    put_u32(f, 0);                           /* no compression */
    put_u32(f, pixel_bytes);
    put_u32(f, 2835);                        /* 72 dots per inch, in dots per metre */
    put_u32(f, 2835);
    put_u32(f, 0);                           /* colours in a palette: none */
    put_u32(f, 0);

    /* Pixels: the bottom row of the picture comes first. */
    long inside = 0;
    for (int row = height - 1; row >= 0; row--) {
        for (int col = 0; col < width; col++) {
            double cx, cy;
            unsigned char rgb[3];
            pixel_to_point(col, row, width, height, &cx, &cy);
            int steps = mandelbrot_steps(cx, cy, max_steps);
            inside += steps == max_steps;
            colour_for(steps, max_steps, rgb);
            fputc(rgb[2], f);                /* blue, green, red */
            fputc(rgb[1], f);
            fputc(rgb[0], f);
        }
        for (int p = 0; p < padding; p++) {
            fputc(0, f);
        }
    }

    int ok = !ferror(f);
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok) {
        printf("  Something went wrong while writing %s.\n", name);
        return 0;
    }
    printf("  Wrote %s: %d x %d pixels, %d padding byte%s per row, %lu bytes.\n",
           name, width, height, padding, padding == 1 ? "" : "s",
           (unsigned long)(HEADER_SIZE + pixel_bytes));
    printf("  %.1f%% of the pixels are in the set.\n", 100.0 * inside / ((double)width * height));
    return 1;
}

/* Read the header back and check it against the real size of the file. */
void check_bmp(const char *name, int width, int height)
{
    unsigned char header[HEADER_SIZE];
    FILE *f = fopen(name, "rb");
    if (f == NULL) {
        printf("  Could not open %s again.\n", name);
        return;
    }
    size_t got = fread(header, 1, HEADER_SIZE, f);
    fseek(f, 0, SEEK_END);
    long real_size = ftell(f);
    fclose(f);

    if (got != HEADER_SIZE || header[0] != 'B' || header[1] != 'M') {
        printf("  The file does not start like a BMP file.\n");
        return;
    }
    uint32_t size = get_u32(header + 2);
    uint32_t w = get_u32(header + 18);
    uint32_t h = get_u32(header + 22);
    printf("  Read back: starts with BM, says %lu bytes (the file has %ld), %lu x %lu, %d bits per pixel.\n",
           (unsigned long)size, real_size, (unsigned long)w, (unsigned long)h,
           header[28] | header[29] << 8);
    if ((long)size == real_size && w == (uint32_t)width && h == (uint32_t)height) {
        printf("  The header matches. Open the file in any picture viewer.\n");
    } else {
        printf("  THE HEADER DOES NOT MATCH.\n");
    }
}

/* A small preview in the terminal with the same maths. */
void preview(int max_steps)
{
    const char shades[] = " .:-=+*%#";
    int width = 70, height = 24;
    printf("\n");
    for (int row = 0; row < height; row++) {
        printf("  ");
        for (int col = 0; col < width; col++) {
            /* Characters are about twice as tall as wide, so step y twice as far. */
            double cx, cy;
            pixel_to_point(col, row * 2, width, height * 2, &cx, &cy);
            int steps = mandelbrot_steps(cx, cy, max_steps);
            if (steps == max_steps) {
                putchar('@');
            } else {
                /* Most points escape in a few steps, so shade by the
                 * step count itself: 0 is a space, 8 or more is #. */
                putchar(shades[steps < 8 ? steps : 8]);
            }
        }
        printf("\n");
    }
}

int main(void)
{
    char name[100];

    printf("The Mandelbrot set as a BMP picture\n\n");
    int width = ask_whole("Width in pixels (16 to 4000, Enter for 800): ", 16, 4000, 800);
    int height = ask_whole("Height in pixels (16 to 4000, Enter for 600): ", 16, 4000, 600);
    int max_steps = ask_whole("Most steps per pixel (10 to 2000, Enter for 200): ", 10, 2000, 200);

    preview(max_steps);
    printf("\n");

    while (1) {
        read_line("File name (Enter for " DEFAULT_FILE "): ", name, sizeof name);
        if (name[0] == '\0') {
            strcpy(name, DEFAULT_FILE);
        }
        if (write_bmp(name, width, height, max_steps)) {
            break;
        }
        printf("  Try another name.\n");
    }
    check_bmp(name, width, height);
    return 0;
}
