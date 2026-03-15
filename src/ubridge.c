//
//  ubridge.c
// src/ubridge.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// These are implemented in your modules (temp.c and distance.c)
int temperature_try_convert(double input, const char *from, const char *to, double *out);
int distance_try_convert(double input, const char *from, const char *to, double *out);

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s <value> <from> <to>\n", prog);
    fprintf(stderr, "Examples:\n");
    fprintf(stderr, "  %s 33 C F\n", prog);
    fprintf(stderr, "  %s 91 F C\n", prog);
    fprintf(stderr, "  %s 10 cm ft\n", prog);
    fprintf(stderr, "  %s 10 ft cm\n", prog);
}

static int parse_double(const char *s, double *out) {
    if (!s || !out) return 0;

    errno = 0;
    char *end = NULL;
    double v = strtod(s, &end);

    // end == s  -> no conversion happened
    // *end != 0 -> trailing junk like "33cm"
    // errno != 0 -> overflow/underflow etc
    if (end == s || (end && *end != '\0') || errno != 0) {
        return 0;
    }

    *out = v;
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    double input = 0.0;
    if (!parse_double(argv[1], &input)) {
        fprintf(stderr, "Invalid number: %s\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }

    const char *from = argv[2];
    const char *to   = argv[3];

    double out = 0.0;

    if (temperature_try_convert(input, from, to, &out) ||
        distance_try_convert(input, from, to, &out)) {

        printf("%.2f %s = %.2f %s\n", input, from, out, to);
        return 0;
    }

    fprintf(stderr, "Unsupported conversion: %s -> %s\n", from, to);
    print_usage(argv[0]);
    return 1;
}
