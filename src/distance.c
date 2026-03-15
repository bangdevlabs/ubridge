#include <string.h>
#include "conv.h"

/*
 * distance_try_convert
 *
 * Attempts to convert between distance units.
 * Supported:
 *   m  <-> ft
 *   in <-> m
 *   in <-> ft
 *   in <-> cm
 *   m  <-> cm
 *   ft <-> cm
 *
 * Returns 1 if the conversion was handled, 0 otherwise.
 */
int distance_try_convert(double input, const char *from, const char *to, double *out) {

    if (strcmp(from, "m") == 0 && strcmp(to, "ft") == 0) {
        *out = m_to_ft(input);
        return 1;
    }

    if (strcmp(from, "ft") == 0 && strcmp(to, "m") == 0) {
        *out = ft_to_m(input);
        return 1;
    }

    if (strcmp(from, "in") == 0 && strcmp(to, "m") == 0) {
        *out = in_to_m(input);
        return 1;
    }

    if (strcmp(from, "m") == 0 && strcmp(to, "in") == 0) {
        *out = m_to_in(input);
        return 1;
    }

    if (strcmp(from, "in") == 0 && strcmp(to, "ft") == 0) {
        *out = in_to_ft(input);
        return 1;
    }

    if (strcmp(from, "ft") == 0 && strcmp(to, "in") == 0) {
        *out = ft_to_in(input);
        return 1;
    }

    if (strcmp(from, "in") == 0 && strcmp(to, "cm") == 0) {
        *out = in_to_cm(input);
        return 1;
    }

    if (strcmp(from, "cm") == 0 && strcmp(to, "in") == 0) {
        *out = cm_to_in(input);
        return 1;
    }

    if (strcmp(from, "m") == 0 && strcmp(to, "cm") == 0) {
        *out = m_to_cm(input);
        return 1;
    }

    if (strcmp(from, "cm") == 0 && strcmp(to, "m") == 0) {
        *out = cm_to_m(input);
        return 1;
    }

    if (strcmp(from, "ft") == 0 && strcmp(to, "cm") == 0) {
        *out = ft_to_cm(input);
        return 1;
    }

    if (strcmp(from, "cm") == 0 && strcmp(to, "ft") == 0) {
        *out = cm_to_ft(input);
        return 1;
    }

    return 0;
}
