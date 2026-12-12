#include "factorial_value.h"

unsigned long long calc_factorial(unsigned int limit) {
    unsigned long long number = 1;
    unsigned int n = 2;
    while (n <= limit) {
        number *= n;
        ++n;
    }
    return number;
}
