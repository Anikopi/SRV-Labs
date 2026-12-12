#include "factorial_value.h"

#include <time.h>
#include <iostream>

int main() {
    const int attempts = 10000000;
    unsigned long long answer = 0;

    clock_t c1 = clock();
    for (int i = 0; i < attempts; ++i) {
        answer = calc_factorial(10);
    }
    clock_t c2 = clock();

    std::cout << "Result: 10! = " << answer << '\n';
    std::cout << "Attempts: " << attempts << '\n';
    std::cout << "Elapsed time: "
              << double(c2 - c1) / CLOCKS_PER_SEC << " sec\n";
    return 0;
}
