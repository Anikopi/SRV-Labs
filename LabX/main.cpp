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
class VersionedStack {
    using Node = StackNode<T>;
    std::atomic<Node*> first{nullptr};
    std::atomic<unsigned long long> revision{0};
    std::vector<Node*> retired;
public:
    void change(const std::vector<T>& fresh, int pops) {
        Node* base = first.load(std::memory_order_relaxed);
        while (pops-- > 0 && base != nullptr) {
            retired.push_back(base);
            base = base->next;
        }
        const unsigned long long version = revision.load(std::memory_order_relaxed) + 1;
        for (const auto& item : fresh) {
            base = new Node{item, base, version};
        }
        first.store(base, std::memory_order_release);
        revision.store(version, std::memory_order_release);
    }
    Node* read() const { return first.load(std::memory_order_acquire); }
    unsigned long long versions() const { return revision.load(); }
    void destroy_all() {
        Node* p = first.load();
        while (p) { Node* n = p->next; delete p; p = n; }
        for (Node* n : retired) delete n;
        retired.clear();
        first.store(nullptr);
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

std::size_t working_set_kb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters));
    return counters.WorkingSetSize / 1024;
#else
    return 0;
#endif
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

    std::thread producer([&]() {
        std::mt19937 gen(seed);
        while (active) {
            auto* top = stack.read();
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
                if (!consistent(version, h)) bad.fetch_add(1);
                ++read_total[i];
            }
        });
    }

    std::size_t sum = 0;
    std::size_t maximum = 0;
    int measurements = 0;
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(seconds)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        auto value = working_set_kb();
        sum += value;
        if (value > maximum) maximum = value;
        ++measurements;
    }
    active = false;
    producer.join();
    for (auto& consumer : consumers) consumer.join();

    std::cout << "Stress test: N=" << n << ", step=" << h << ", seed=" << seed << ", time=" << seconds << " sec\n";
    std::cout << "Published versions: " << stack.versions() << '\n';
    for (int i = 0; i < readers_count; ++i) std::cout << "Reader #" << i + 1 << " reads: " << read_total[i] << '\n';
    std::cout << "Bad snapshots: " << bad << '\n';
    if (measurements) std::cout << "Memory average/peak: " << sum / measurements << "/" << maximum << " KB\n";
    stack.destroy_all();
}
