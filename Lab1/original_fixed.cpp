#include <iostream>
#include <string>

int main() {
    const std::string s = "01234";
    for (auto i = s.size(); i > 0; --i) {
        std::cout << s[i - 1] << '\n';
    }
}
