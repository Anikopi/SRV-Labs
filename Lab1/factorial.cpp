#include <ctime>
#include <iostream>
#include <string>

static unsigned long long calc_factorial(unsigned int limit) {
    unsigned long long number = 1;
    unsigned int n = 2;
    while (n <= limit) {
        number *= n;
        ++n;
    }
    return number;
}

static void work(int amount, unsigned int limit, unsigned long long& save) {
    volatile unsigned long long temp = 0;
    for (int n = 0; n < amount; ++n) {
        temp = calc_factorial(limit);
    }
    save = temp;
}

int main(int argc, char** argv) {
    const unsigned int limit = argc > 1 ? std::stoul(argv[1]) : 10;
    const int attempts = 10000000;
    unsigned long long answer = 0;

    std::clock_t c1 = std::clock();
    work(attempts, limit, answer);
    std::clock_t c2 = std::clock();

    std::cout << "Result: " << limit << "! = " << answer << '\n';
    std::cout << "Attempts: " << attempts << '\n';
    std::cout << "Elapsed time: "
              << static_cast<double>(c2 - c1) / CLOCKS_PER_SEC << " sec\n";
    return 0;
}
