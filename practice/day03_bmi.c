/* Day 3: BMI (body mass index) and its category
 *
 * BMI = weight in kg / (height in metres * height in metres)
 * Categories (adult values from the WHO):
 *   below 18.5   underweight
 *   18.5 - 24.9  normal weight
 *   25 - 29.9    overweight
 *   30 or more   obese
 *
 * Shows: if / else if chains, a function that returns text,
 *        and converting centimetres to metres.
 * This is only a rough guide, not medical advice.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

/* Ask for a decimal number between min and max. Asks again if the
 * input is not a number, has extra text, or is out of range.      */
double ask_number(const char *question, double min, double max)
{
    char line[100];
    double value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        /* We want exactly 1 thing read, so "50abc" is not accepted. */
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

/* Return the category name for a BMI value. */
const char *bmi_category(double bmi)
{
    if (bmi < 18.5) {
        return "Underweight";
    } else if (bmi < 25) {
        return "Normal weight";
    } else if (bmi < 30) {
        return "Overweight";
    }
    return "Obese";
}

int main(void)
{
    double weight = ask_number("Weight in kg (for example 62.5): ", 1, 500);
    double height_cm = ask_number("Height in cm (for example 170): ", 50, 272);

    double height_m = height_cm / 100;
    double bmi = weight / (height_m * height_m);

    printf("\nYour BMI is %.1f\n", bmi);
    printf("Category: %s\n", bmi_category(bmi));
    printf("(A rough guide only. It does not replace advice from a doctor.)\n");
    return 0;
}
