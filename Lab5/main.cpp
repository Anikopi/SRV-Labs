#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <semaphore>
#include <iostream>
#include <mutex>
#include <thread>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

class SemaphoreMutex {
    std::counting_semaphore<1> semaphore{1};
public:
    void lock() { semaphore.acquire(); }
    void unlock() { semaphore.release(); }
};

struct TableState {
    SemaphoreMutex access;
    std::condition_variable_any changed;
    int plates[3]{3000, 3000, 3000};
    int total_eaten[3]{0, 0, 0};
    bool is_eating[3]{true, true, true};
    int eaters_left = 3;
    int answers = 0;
    bool food_ready = false;
    bool has_turn[3]{false, false, false};
    bool finish = false;
    const char* reason = "";
};

static void eater(TableState& state, int index, int portion) {
    for (;;) {
        std::unique_lock<SemaphoreMutex> lock(state.access);
        state.changed.wait(lock, [&] {
            return state.finish || !state.is_eating[index] ||
                   (state.food_ready && state.has_turn[index]);
        });
        if (state.finish || !state.is_eating[index]) break;
        if (state.plates[index] <= 0) {
            state.finish = true;
            state.reason = "Кука уволили";
            state.changed.notify_all();
            break;
        }
        int current = std::min(portion, state.plates[index]);
        state.plates[index] -= current;
        state.total_eaten[index] += current;
        state.has_turn[index] = false;
        --state.answers;
        if (state.total_eaten[index] > 10000) {
            state.is_eating[index] = false;
            --state.eaters_left;
        }
        if (state.plates[index] == 0) {
            state.finish = true;
            state.reason = "Кука уволили";
            state.changed.notify_all();
            break;
        }
        if (state.eaters_left == 0) {
            state.finish = true;
            state.reason = "Кук не получил зарплату.";
            state.changed.notify_all();
            break;
        }
        if (state.answers == 0) {
            state.food_ready = false;
            state.changed.notify_all();
        }
    }
}

static void cook(TableState& state, int production) {
    for (;;) {
        std::unique_lock<SemaphoreMutex> lock(state.access);
        state.changed.wait(lock, [&] { return state.finish || !state.food_ready; });
        if (state.finish) return;
        for (int i = 0; i < 3; ++i) {
            state.plates[i] += production;
            if (state.is_eating[i]) state.has_turn[i] = true;
        }
        state.answers = state.eaters_left;
        state.food_ready = true;
        lock.unlock();
        state.changed.notify_all();
        Sleep(10);
    }
}

static void experiment(int portion, int production, int number) {
    std::cout << "Test " << number << ": portion=" << portion << ", production=" << production << '\n';
    TableState state;
    std::thread kitchen(cook, std::ref(state), production);
    std::thread people[3];
    for (int i = 0; i < 3; ++i) people[i] = std::thread(eater, std::ref(state), i, portion);
    {
        std::unique_lock<SemaphoreMutex> lock(state.access);
        state.changed.wait_for(lock, std::chrono::seconds(5), [&] { return state.finish; });
        if (!state.finish) {
            state.finish = true;
            state.reason = "Кук уволился сам!";
        }
    }
    state.changed.notify_all();
    kitchen.join();
    for (auto& person : people) person.join();
    std::cout << state.reason << "\nAte:";
    for (int value : state.total_eaten) std::cout << ' ' << value;
    std::cout << "\nPlates:";
    for (int value : state.plates) std::cout << ' ' << value;
    std::cout << "\n\n";
}

int main() {
    experiment(3001, 1, 1);
    experiment(10100, 10100, 2);
    experiment(3, 3, 3);
}
