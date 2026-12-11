#include <ctime>
#include <iostream>
#include <functional>
#include <string_view>
#include <thread>

static unsigned long long calc_factorial(unsigned int limit) {
    unsigned long long number = 1;
    unsigned int n = 2;
    while (n <= limit) {
        number *= n;
        ++n;
    }
    return number;
}

static void work(int amount, unsigned long long& save) {
    const volatile unsigned int limit = 10;
    volatile unsigned long long temp = 0;
    for (int n = 0; n < amount; ++n) {
        temp = calc_factorial(limit);
    }
    save = temp;
}

static double seconds_since(std::clock_t begin) {
    return static_cast<double>(std::clock() - begin) / CLOCKS_PER_SEC;
}

int main(int argc, char* argv[]) {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if (argc > 2 || (argc == 2 && mode != "--sequential" && mode != "--parallel")) {
        std::cerr << "Usage: threads [--sequential | --parallel]\n";
        return 1;
    }

    const int attempts = 10000000;
    unsigned long long answer1 = 0;
    unsigned long long answer2 = 0;

    if (mode != "--parallel") {
        std::cout << "One after another\n";
        const std::clock_t begin = std::clock();
        work(attempts, answer1);
        work(attempts, answer2);
        const double sequential = seconds_since(begin);
        std::cout << "Answers: " << answer1 << ", " << answer2
                  << "\nSequential elapsed: " << sequential << " sec\n";
    }

    if (mode != "--sequential") {
        std::cout << "Two std::thread objects\n";
        const std::clock_t begin = std::clock();
        std::thread first(work, attempts, std::ref(answer1));
        std::thread second(work, attempts, std::ref(answer2));
        first.join();
        second.join();
        const double parallel = seconds_since(begin);
        std::cout << "Answers: " << answer1 << ", " << answer2
                  << "\nParallel elapsed: " << parallel << " sec\n";
    }
    return 0;
}
