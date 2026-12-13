#include <iostream>
using namespace std;

void greet() {
    cout << "Hello from a function" << endl;
}

int square(int n) {
    return n * n;
}

int main() {
    greet();
    cout << "square(7): " << square(7) << endl;
    return 0;
}
