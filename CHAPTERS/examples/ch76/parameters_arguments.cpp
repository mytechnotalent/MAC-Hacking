#include <iostream>
using namespace std;

int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 4;
    int y = 6;
    cout << "add(x, y): " << add(x, y) << endl;
    cout << "add(10, 20): " << add(10, 20) << endl;
    return 0;
}
