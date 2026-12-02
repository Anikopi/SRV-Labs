#include <chrono>
#include <ctime>
#include <iostream>
#include <thread>

static unsigned long long calc_factorial() {
    unsigned long long number = 1;
    unsigned int n = 2;
    while (n <= 10) {
        number *= n;
        ++n;
    }
    return number;
}

static void work(int amount, unsigned long long& save) {
    volatile unsigned long long temp = 0;
    for (int n = 0; n < amount; ++n) {
        temp = calc_factorial();
    }
    save = temp;
}

static double seconds_since(std::chrono::steady_clock::time_point begin) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
}

int main() {
    std::string text = "01234";
    std::cout << "Task 1.1, fixed cycle\n";
    for (int pos = static_cast<int>(text.length()) - 1; pos >= 0; --pos) {
        std::cout << text[pos] << std::endl;
    }

    const int attempts = 10000000;
    std::cout << "\nTask 1.2\n";
    std::clock_t c1 = std::clock();
    unsigned long long answer1 = 0;
    work(attempts, answer1);
    std::clock_t c2 = std::clock();
    std::cout << "Result: " << answer1 << "\nCPU time: "
              << static_cast<double>(c2 - c1) / CLOCKS_PER_SEC << " sec\n";

    std::cout << "\nTask 1.3, one after another\n";
    unsigned long long answer2 = 0;
    auto begin = std::chrono::steady_clock::now();
    work(attempts, answer1);
    work(attempts, answer2);
    std::cout << "Answers: " << answer1 << ", " << answer2
              << "\nElapsed: " << seconds_since(begin) << " sec\n";

    std::cout << "Task 1.3, std::thread\n";
    begin = std::chrono::steady_clock::now();
    std::thread first(work, attempts, std::ref(answer1));
    std::thread second(work, attempts, std::ref(answer2));
    first.join();
    second.join();
    std::cout << "Answers: " << answer1 << ", " << answer2
              << "\nElapsed: " << seconds_since(begin) << " sec\n";
}
