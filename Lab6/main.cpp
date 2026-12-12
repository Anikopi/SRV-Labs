#include <coroutine>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <windows.h>

class Coro {
public:
    struct promise_type {
        int progress = 0;
        Coro get_return_object() {
            return Coro(std::coroutine_handle<promise_type>::from_promise(*this));
        }
        auto initial_suspend() noexcept { return std::suspend_always{}; }
        auto final_suspend() noexcept { return std::suspend_always{}; }
        auto yield_value(int value) { progress = value; return std::suspend_always{}; }
        void return_void() noexcept {}
        void unhandled_exception() { std::terminate(); }
    };

    explicit Coro(std::coroutine_handle<promise_type> handle) : h(handle) {}
    Coro(const Coro&) = delete;
    Coro(Coro&& other) noexcept : h(other.h) { other.h = nullptr; }
    ~Coro() { if (h) h.destroy(); }
    void next() { h.resume(); }
    bool finished() const { return h.done(); }
    int current() const { return h.promise().progress; }
private:
    std::coroutine_handle<promise_type> h;
};

Coro progress_work(int steps) {
    int stage = 0;
    while (stage < steps) {
        Sleep(25);
        ++stage;
        co_yield stage;
    }
    co_return;
}

void draw_bar(int stage, int steps, std::string_view name) {
    const int length = static_cast<int>(name.length()) * 5;
    const int done = stage * length / steps;
    std::cout << '\r' << '[';
    for (int i = 0; i < length; ++i) {
        if (i < done) std::cout << name[i % name.length()];
        else std::cout << ' ';
    }
    std::cout << "] " << std::setw(5) << std::fixed << std::setprecision(1)
              << (100.0 * stage / steps) << '%' << std::flush;
}

int main(int argc, char* argv[]) {
    const std::string_view name = argc > 1 ? argv[1] : "STEFANIA";
    if (name.empty()) {
        std::cerr << "Name must not be empty.\n";
        return 1;
    }
    auto number_example = [](int number) -> Coro {
        std::cout << "Number from coroutine: " << number << std::endl;
        co_return;
    };
    auto example = number_example(5207);
    example.next();
    constexpr int steps = 32;
    auto task = progress_work(steps);
    while (!task.finished()) {
        task.next();
        if (task.finished()) break;
        draw_bar(task.current(), steps, name);
    }
    std::cout << "\nCompleted!" << std::endl;
}
