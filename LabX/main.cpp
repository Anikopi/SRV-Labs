#include "lock_free_versioned_stack.hpp"
#include <cmath>
#include <iostream>
#include <random>
#include <thread>
#include <windows.h>
#include <psapi.h>

struct Position {
    double x;
    double y;
};

Position point(int i, int n) {
    double x = 4.0 * i / n;
    return {x, 4.0 * x - x * x};
}

bool consistent(const lf::Node<Position>* node, double h) {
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
    const unsigned readers_count = 4;
    lf::LockFreeVersionedStack<Position> stack(readers_count);
    unsigned seen[readers_count]{};
    std::atomic<unsigned> bad{0};

    std::thread producer([&]() {
        std::mt19937 gen(seed);
        int size = 0;
        while (!stack.is_stopped()) {
            bool full = size == n + 1;
            int pops = full ? 1 + gen() % 4 : gen() % 3;
            int pushes = full ? 0 : 1 + gen() % 4;
            for (int i = 0; i < pops; ++i) {
                if (stack.pop()) --size;
            }
            // Число оставшихся точек равно индексу следующей.
            for (int i = 0; i < pushes && size <= n; ++i) {
                stack.push(point(size, n));
                ++size;
            }
        }
    });

    std::thread readers[readers_count];
    for (unsigned id = 0; id < readers_count; ++id) {
        readers[id] = std::thread([&, id]() {
            lf::Node<Position>* head = nullptr;
            while (stack.subscribe(id, head)) {
                if (!consistent(head, h)) ++bad;
                ++seen[id];
            }
            stack.unsubscribe(id);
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
    stack.stop();
    producer.join();
    for (auto& reader : readers) reader.join();

    std::cout << "Stress test: N=" << n << ", step=" << h << ", seed=" << seed << ", time=" << seconds << " sec\n";
    std::cout << "Published versions: " << stack.last_version() << '\n';
    for (unsigned i = 0; i < readers_count; ++i) {
        std::cout << "Reader #" << i + 1 << ": " << seen[i] << " versions\n";
    }
    std::cout << "Bad snapshots: " << bad << '\n';
    if (measurements) {
        std::cout << "Memory average/peak: " << sum / measurements << "/" << peak << " KiB\n";
    } else {
        std::cout << "Memory: no successful measurements\n";
    }
    return 0;
}
