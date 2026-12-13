#include <iostream>
using namespace std;

int main() {
    int base = 10;
    auto addBase = [base](int x) {
        return x + base;
    };
    cout << "addBase(5): " << addBase(5) << endl;
    return 0;
}
