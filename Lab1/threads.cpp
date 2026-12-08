#include <chrono>
#include <iostream>
#include <functional>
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

static double seconds_since(std::chrono::steady_clock::time_point begin) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
}

int main() {
    const int attempts = 10000000;
    unsigned long long answer1 = 0;
    unsigned long long answer2 = 0;

    std::cout << "One after another\n";
    auto begin = std::chrono::steady_clock::now();
    work(attempts, answer1);
    work(attempts, answer2);
    const double sequential = seconds_since(begin);
    std::cout << "Answers: " << answer1 << ", " << answer2
              << "\nSequential elapsed: " << sequential << " sec\n";

    std::cout << "Two std::thread objects\n";
    begin = std::chrono::steady_clock::now();
    std::thread first(work, attempts, std::ref(answer1));
    std::thread second(work, attempts, std::ref(answer2));
    first.join();
    second.join();
    const double parallel = seconds_since(begin);
    std::cout << "Answers: " << answer1 << ", " << answer2
              << "\nParallel elapsed: " << parallel << " sec\n";
    return 0;
}
