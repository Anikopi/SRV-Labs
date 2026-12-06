#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

struct Position {
    double x;
    double y;
};

template<typename T>
struct StackNode {
    T position;
    StackNode* next{nullptr};
    unsigned long long revision{0};
};

template<typename T>
struct StackVersion {
    StackNode<T>* top;
    unsigned long long number;
};

template<typename T>
class VersionedStack {
    using Node = StackNode<T>;
    using Version = StackVersion<T>;
    Version initial{nullptr, 0};
    std::atomic<Version*> current{&initial};
    std::vector<Node*> retired;
    std::vector<Version*> history;
public:
    void change(const std::vector<T>& fresh, int pops) {
        Version* old = current.load(std::memory_order_relaxed);
        Node* base = old->top;
        while (pops-- > 0 && base != nullptr) {
            retired.push_back(base);
            base = base->next;
        }
        const unsigned long long version = old->number + 1;
        for (const auto& item : fresh) {
            base = new Node{item, base, version};
        }
        Version* next = new Version{base, version};
        history.push_back(next);
        current.store(next, std::memory_order_release);
    }
    const Version* read() const { return current.load(std::memory_order_acquire); }
    unsigned long long versions() const { return current.load(std::memory_order_acquire)->number; }
    void destroy_all() {
        Node* p = current.load()->top;
        while (p) { Node* n = p->next; delete p; p = n; }
        for (Node* n : retired) delete n;
        for (Version* v : history) delete v;
        retired.clear();
        history.clear();
        current.store(&initial);
    }
};

bool consistent(const StackNode<Position>* head, double h) {
    const double tolerance = 1e-9;
    const StackNode<Position>* prev = nullptr;
    while (head) {
        const double x = head->position.x;
        const double y = head->position.y;
        if (!std::isfinite(x) || !std::isfinite(y) || x < -tolerance || x > 4.0 + tolerance) return false;
        if (std::fabs(y + x * x - 4.0 * x) > tolerance) return false;
        if (prev && std::fabs(prev->position.x - x - h) > tolerance) return false;
        prev = head;
        head = head->next;
    }
    return true;
}

bool working_set_kb(std::size_t& result) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
        result = counters.WorkingSetSize / 1024;
        return true;
    }
#endif
    return false;
}

int main() {
    const int n = 100;
    const double h = 4.0 / n;
    const int seed = 5207;
    const int seconds = 5;
    const int readers_count = 4;
    VersionedStack<Position> stack;
    std::atomic<bool> active{true};
    std::atomic<int> bad{0};
    unsigned long long read_total[readers_count]{};
    unsigned long long version_total[readers_count]{};
    unsigned long long last_read[readers_count]{};

    std::thread producer([&]() {
        std::mt19937 gen(seed);
        while (active) {
            auto* state = stack.read();
            auto* top = state->top;
            const double old_x = top ? top->position.x : -h;
            int additions = 0;
            int removals = 0;
            if (old_x >= 4.0 - 1e-9) {
                removals = static_cast<int>(gen() % 4) + 1;
            } else {
                additions = static_cast<int>(gen() % 4) + 1;
                removals = static_cast<int>(gen() % 3);
            }
            auto* base = top;
            for (int i = 0; i < removals && base; ++i) base = base->next;
            double last_x = base ? base->position.x : -h;
            if (old_x < 4.0 - 1e-9) {
                int possible = static_cast<int>((4.0 - last_x) / h + 1e-9);
                if (additions > possible) additions = possible;
                std::vector<Position> points;
                for (int i = 0; i < additions; ++i) {
                    last_x += h;
                    points.push_back({last_x, 4.0 * last_x - last_x * last_x});
                }
                stack.change(points, removals);
            } else {
                stack.change({}, removals);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });

    std::vector<std::thread> consumers;
    for (int i = 0; i < readers_count; ++i) {
        consumers.emplace_back([&, i]() {
            while (active) {
                auto* version = stack.read();
                if (!consistent(version->top, h)) bad.fetch_add(1);
                ++read_total[i];
                if (version->number != last_read[i]) {
                    ++version_total[i];
                    last_read[i] = version->number;
                }
            }
        });
    }

    std::size_t sum = 0;
    std::size_t maximum = 0;
    int measurements = 0;
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(seconds)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        std::size_t value = 0;
        if (working_set_kb(value)) {
            sum += value;
            if (value > maximum) maximum = value;
            ++measurements;
        }
    }
    active = false;
    producer.join();
    for (auto& consumer : consumers) consumer.join();

    std::cout << "Stress test: N=" << n << ", step=" << h << ", seed=" << seed << ", time=" << seconds << " sec\n";
    std::cout << "Published versions: " << stack.versions() << '\n';
    for (int i = 0; i < readers_count; ++i) {
        std::cout << "Reader #" << i + 1 << ": " << version_total[i]
                  << " different versions, " << read_total[i] << " checks\n";
    }
    std::cout << "Bad snapshots: " << bad << '\n';
    if (measurements) {
        std::cout << "Memory average/peak: " << sum / measurements << "/" << maximum << " KB\n";
    } else {
        std::cout << "Memory: no successful measurements\n";
    }
    stack.destroy_all();
}
