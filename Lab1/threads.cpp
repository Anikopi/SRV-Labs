#include "factorial_value.h"

#include <time.h>
#include <iostream>
#include <functional>
#include <string>
#include <thread>

static void Func(std::string name, int amount, unsigned long long& save) {
    (void)name;  // Keep console output outside the timed section.
    const unsigned int limit = 10;
    unsigned long long temp = 0;
    for (int n = 0; n < amount; ++n) {
        temp = calc_factorial(limit);
    }
    save = temp;
}

int main() {
    int mode = 0;
    std::cout << "0 - both, 1 - sequential, 2 - parallel\n";
    std::cin >> std::ws;
    if (!std::cin.eof() && !(std::cin >> mode)) return 1;
    if (mode < 0 || mode > 2) return 1;

    const int attempts = 10000000;
    unsigned long long answer1 = 0;
    unsigned long long answer2 = 0;

    if (mode != 2) {
        std::cout << "One after another\n";
        const clock_t begin = clock();
        Func("t1", attempts, answer1);
        Func("t2", attempts, answer2);
        const double sequential = double(clock() - begin) / CLOCKS_PER_SEC;
        std::cout << "Answers: " << answer1 << ", " << answer2
                  << "\nSequential elapsed: " << sequential << " sec\n";
    }

    if (mode != 1) {
        std::cout << "Two std::thread objects\n";
        const clock_t begin = clock();
        std::thread first(Func, "t1", attempts, std::ref(answer1));
        std::thread second(Func, "t2", attempts, std::ref(answer2));
        first.join();
        second.join();
        const double parallel = double(clock() - begin) / CLOCKS_PER_SEC;
        std::cout << "Answers: " << answer1 << ", " << answer2
                  << "\nParallel elapsed: " << parallel << " sec\n";
    }
    return 0;
}
