#include "conv.h"

double c_to_f(double c) {
    return (9.0/5.0) * c + 32.0;
}

double f_to_c(double f) {
    return (5.0/9.0) * (f - 32.0);
}

double m_to_ft(double m) {
    return m * 3.28084;
}

double ft_to_m(double ft) {
    return ft * 0.3048;
}

double in_to_m(double in) {
    return in * 0.0254;
}

double m_to_in(double m) {
    return m / 0.0254;
}

double in_to_ft(double in) {
    return in / 12.0;
}

double ft_to_in(double ft) {
    return ft * 12.0;
}

double in_to_cm(double in) {
    return in * 2.54;
}

double cm_to_in(double cm) {
    return cm / 2.54;
}

double m_to_cm(double m) {
    return m * 100.0;
}

double cm_to_m(double cm) {
    return cm / 100.0;
}

double ft_to_cm(double ft) {
    return ft * 30.48;
}

double cm_to_ft(double cm) {
    return cm / 30.48;
}
