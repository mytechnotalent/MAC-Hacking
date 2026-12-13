#include <iostream>
using namespace std;

int main() {
    int x = 10;
    int *ptr = &x;
    *ptr = 25;
    cout << "x: " << x << endl;
    cout << "*ptr: " << *ptr << endl;
    return 0;
}
