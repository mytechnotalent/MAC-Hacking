#include <iostream>
using namespace std;

int main() {
    int x = 10;
    int *ptr = &x;
    cout << "x: " << x << endl;
    cout << "*ptr: " << *ptr << endl;
    return 0;
}
