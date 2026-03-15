/*
 * temperature_try_convert
 *
 * Attempts to convert between temperature units.
 * Supported:
 *   C -> F
 *   F -> C
 *
 * Returns 1 if the conversion was handled, 0 otherwise.
 */
#include <string.h>
#include "conv.h"

int temperature_try_convert(double input, const char *from, const char *to, double *out) {

    if ((strcmp(from, "C") == 0 || strcmp(from, "c") == 0) &&
        (strcmp(to, "F") == 0 || strcmp(to, "f") == 0)) {

        *out = c_to_f(input);
        return 1;
    }

    if ((strcmp(from, "F") == 0 || strcmp(from, "f") == 0) &&
        (strcmp(to, "C") == 0 || strcmp(to, "c") == 0)) {

        *out = f_to_c(input);
        return 1;
    }

    return 0;
}
