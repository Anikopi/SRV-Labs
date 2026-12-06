#include <exception>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

std::mutex bag_mutex;
int coins;
int Bob_coins;
int Tom_coins;
int grave_coins;
int start_amount;
int turn;

void coin_sharing(const std::string& name, int& pocket, int& friend_pocket, int id) {
    for (;;) {
        std::unique_lock<std::mutex> guard(bag_mutex);
        if (coins <= 0) return;

        if (turn != id) {
            guard.unlock();
            std::this_thread::yield();
            continue;
        }

        if (coins == 1 && start_amount % 2 != 0) {
            --coins;
            ++grave_coins;
        } else {
            --coins;
            ++pocket;
        }
        turn = 1 - turn;
        std::cout << name << " | own=" << pocket << " other=" << friend_pocket
                  << " bag=" << coins << " grave=" << grave_coins << std::endl;
    }
}

void divide_coins(int number) {
    coins = start_amount = number;
    Bob_coins = Tom_coins = grave_coins = 0;
    turn = 0;
    std::thread bob(coin_sharing, "Bob", std::ref(Bob_coins), std::ref(Tom_coins), 0);
    std::thread tom(coin_sharing, "Tom", std::ref(Tom_coins), std::ref(Bob_coins), 1);
    bob.join();
    tom.join();
    std::cout << "Result for " << number << ": Bob=" << Bob_coins << ", Tom=" << Tom_coins
              << ", grave=" << grave_coins << ", total="
              << Bob_coins + Tom_coins + grave_coins << "\n---\n";
}

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: main.exe [number of coins]\n";
        return 1;
    }
    if (argc == 2) {
        int number = 0;
        try {
            std::string argument = argv[1];
            std::size_t position = 0;
            number = std::stoi(argument, &position);
            if (position != argument.size() || number < 0) {
                std::cerr << "Enter a non-negative integer\n";
                return 1;
            }
        } catch (const std::exception&) {
            std::cerr << "Enter a non-negative integer\n";
            return 1;
        }
        divide_coins(number);
        return 0;
    }
    const int tests[] = {0, 1, 2, 5, 100, 101};
    for (int test : tests) divide_coins(test);
}
