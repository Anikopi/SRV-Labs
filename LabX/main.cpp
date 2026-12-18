#include <atomic>
#include <cmath>
#include <deque>
#include <iostream>
#include <memory>
#include <random>
#include <thread>
#include <utility>
#include <vector>
#include <windows.h>
#include <psapi.h>

constexpr int readers_count = 4;

struct Position {
    double x;
    double y;
};

struct Node {
    Position data;
    const Node* next;
};

struct VersionedHead {
    const Node* head;
    unsigned number;
    std::vector<std::unique_ptr<Node>> trash;
};

// Один писатель и несколько читателей. Лекция 8, слайды 19–22, 41–45.
class LockFreeVersionedStack {
    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<std::unique_ptr<Node>> removed;
    std::deque<VersionedHead> snapshots;
    const VersionedHead empty{nullptr, 0, {}};
    std::atomic<const VersionedHead*> current{&empty};
    // 0 означает, что читатель не использует узлы стека.
    std::atomic<unsigned> subscribers[readers_count]{};

    const Node* top() const {
        return nodes.empty() ? nullptr : nodes.back().get();
    }

    void update_trash() {
        unsigned oldest = versions();
        for (const auto& reader : subscribers) {
            unsigned v = reader.load();
            if (v != 0 && v < oldest) oldest = v;
        }
        // Вместе со старой версией освобождаются снятые при её создании узлы.
        while (snapshots.front().number < oldest) {
            snapshots.pop_front();
        }
    }

public:
    // Только писатель меняет стек. Читатели видят результат после publish().
    int size() const { return static_cast<int>(nodes.size()); }

    void push(Position p) {
        nodes.push_back(std::make_unique<Node>(p, top()));
    }

    bool pop() {
        if (nodes.empty()) return false;
        removed.push_back(std::move(nodes.back()));
        nodes.pop_back();
        return true;
    }

    void publish() {
        // При добавлении в конец deque адреса старых снимков сохраняются.
        snapshots.push_back({top(), versions() + 1, std::move(removed)});
        current.store(&snapshots.back());
        update_trash();
    }

    const VersionedHead* subscribe(int id) {
        // Пока номер неизвестен, защищаем все версии начиная с первой.
        subscribers[id].store(1);
        const auto* snapshot = current.load();
        subscribers[id].store(snapshot->number);
        return snapshot;
    }

    void unsubscribe(int id) { subscribers[id].store(0); }
    unsigned versions() const { return current.load()->number; }
};

Position point(int i, int n) {
    double x = 4.0 * i / n;
    return {x, 4.0 * x - x * x};
}

bool consistent(const Node* node, double h) {
    const double eps = 1e-9;
    while (node) {
        double x = node->data.x;
        double y = node->data.y;
        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        if (x < -eps || x > 4.0 + eps) return false;
        if (std::fabs(y - (4.0 * x - x * x)) > eps) return false;
        if (node->next && std::fabs(x - node->next->data.x - h) > eps) return false;
        node = node->next;
    }
    return true;
}

int main() {
    const int n = 100;
    const double h = 4.0 / n;
    const int seed = 5207;
    const int seconds = 5;
    LockFreeVersionedStack stack;
    std::atomic<bool> active{true};
    std::atomic<int> bad{0};
    unsigned long long checks[readers_count]{};
    unsigned seen[readers_count]{};

    std::thread producer([&]() {
        std::mt19937 gen(seed);
        while (active) {
            // В полной сетке N + 1 точек, включая обе границы.
            bool full = stack.size() == n + 1;
            int pops = full ? 1 + gen() % 4 : gen() % 3;
            int pushes = full ? 0 : 1 + gen() % 4;
            for (int i = 0; i < pops; ++i) stack.pop();
            for (int i = 0; i < pushes && stack.size() <= n; ++i) {
                // После снятия узлов размер стека равен индексу следующей точки.
                stack.push(point(stack.size(), n));
            }
            stack.publish();
            Sleep(1);
        }
    });

    std::thread readers[readers_count];
    for (int id = 0; id < readers_count; ++id) {
        readers[id] = std::thread([&, id]() {
            unsigned last = 0;
            while (active) {
                const auto* snapshot = stack.subscribe(id);
                if (!consistent(snapshot->head, h)) ++bad;
                ++checks[id];
                if (snapshot->number != last) {
                    ++seen[id];
                    last = snapshot->number;
                }
                stack.unsubscribe(id);
            }
        });
    }

    std::size_t sum = 0, peak = 0;
    int measurements = 0;
    const auto start = GetTickCount64();
    while (GetTickCount64() - start < seconds * 1000ULL) {
        Sleep(50);
        PROCESS_MEMORY_COUNTERS counters{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
            std::size_t kb = counters.WorkingSetSize / 1024;
            sum += kb;
            if (kb > peak) peak = kb;
            ++measurements;
        }
    }
    active = false;
    producer.join();
    for (auto& reader : readers) reader.join();

    std::cout << "Stress test: N=" << n << ", step=" << h << ", seed=" << seed << ", time=" << seconds << " sec\n";
    std::cout << "Published versions: " << stack.versions() << '\n';
    for (int i = 0; i < readers_count; ++i) {
        std::cout << "Reader #" << i + 1 << ": " << seen[i]
                  << " different versions, " << checks[i] << " checks\n";
    }
    std::cout << "Bad snapshots: " << bad << '\n';
    if (measurements) {
        std::cout << "Memory average/peak: " << sum / measurements << "/" << peak << " KiB\n";
    } else {
        std::cout << "Memory: no successful measurements\n";
    }
    return 0;
}
