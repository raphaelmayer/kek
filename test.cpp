#include <iostream>

extern "C" double add(double, double);

int main() {
    double res = add(1.0, 2.0);
    std::cout << res << "\n";
    return 0;
}