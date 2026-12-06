#include <algorithm>
#include <atomic>
#include <chrono>
#include <semaphore>
#include <iostream>
#include <mutex>
#include <thread>

class SemaphoreMutex {
    std::counting_semaphore<1> semaphore{1};
public:
    void lock() { semaphore.acquire(); }
    void unlock() { semaphore.release(); }
};

struct TableState {
    SemaphoreMutex access;
    int plates[3]{3000, 3000, 3000};
    int total_eaten[3]{0, 0, 0};
    bool is_eating[3]{true, true, true};
    int eaters_left = 3;
    int answers = 0;
    bool food_ready = false;
    bool has_turn[3]{false, false, false};
    std::atomic<bool> finish{false};
    const char* reason = "";
};

static void eater(TableState& state, int index, int portion) {
    for (;;) {
        std::unique_lock<SemaphoreMutex> lock(state.access);
        if (state.finish || !state.is_eating[index]) break;
        if (!state.food_ready || !state.has_turn[index]) {
            lock.unlock();
            std::this_thread::yield();
            continue;
        }
        if (state.plates[index] <= 0) {
            state.finish = true;
            state.reason = "Кука уволили";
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
            break;
        }
        if (state.eaters_left == 0) {
            state.finish = true;
            state.reason = "Кук не получил зарплату.";
            break;
        }
        if (state.answers == 0) {
            state.food_ready = false;
        }
    }
}

static void cook(TableState& state, int production) {
    while (!state.finish) {
        {
            std::lock_guard<SemaphoreMutex> lock(state.access);
            if (state.finish) return;
            if (!state.food_ready && state.eaters_left > 0) {
                for (int i = 0; i < 3; ++i) {
                    state.plates[i] += production;
                    if (state.is_eating[i]) state.has_turn[i] = true;
                }
                state.answers = state.eaters_left;
                state.food_ready = true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

static void experiment(int portion, int production, int number) {
    std::cout << "Test " << number << ": portion=" << portion << ", production=" << production << '\n';
    TableState state;
    std::thread kitchen(cook, std::ref(state), production);
    std::thread people[3];
    for (int i = 0; i < 3; ++i) people[i] = std::thread(eater, std::ref(state), i, portion);
    std::this_thread::sleep_for(std::chrono::seconds(5));
    {
        std::lock_guard<SemaphoreMutex> lock(state.access);
        if (!state.finish) {
            state.finish = true;
            state.reason = "Кук уволился сам!";
        }
    }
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
