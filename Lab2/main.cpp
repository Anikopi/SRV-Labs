#include <ctime>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

std::mutex m;

void Func(std::string name) {
    long double i = 0;
    const std::clock_t start = std::clock();
    do {
        i += 1e-9L;
    } while (std::clock() - start < CLOCKS_PER_SEC);

    m.lock();
    std::cout << name << ": " << i << std::endl;
    m.unlock();
}

int main() {
    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    std::thread thread3(Func, "t3");
    thread1.join();
    thread2.join();
    thread3.join();
}
