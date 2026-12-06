#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <string_view>
#include <thread>

std::mutex output_mutex;

void count_for_second(const char* tag, bool lock_output) {
    const long double addition = 1e-9L;
    long double counter = 0.0L;
    const auto stop_at = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    do {
        counter += addition;
    } while (std::chrono::steady_clock::now() < stop_at);

    if (lock_output) {
        std::lock_guard<std::mutex> guard(output_mutex);
        std::cout << tag << " -> " << counter << '\n';
    } else {
        std::cout << tag << " -> " << counter << '\n';
    }
}

int main(int argc, char* argv[]) {
    const bool use_mutex = !(argc > 1 && std::string_view(argv[1]) == "--no-mutex");
    std::cout << std::fixed << std::setprecision(12);
    std::cout << (use_mutex ? "Mutex is enabled" : "Mutex is disabled") << '\n';
    std::thread t1(count_for_second, "thread 1", use_mutex);
    std::thread t2(count_for_second, "thread 2", use_mutex);
    std::thread t3(count_for_second, "thread 3", use_mutex);
    t1.join();
    t2.join();
    t3.join();
}
