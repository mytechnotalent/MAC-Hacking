#include <iostream>
using namespace std;

int main() {
    int x = 5;
    int y = 9;
    int *ptr = &x;
    cout << "*ptr: " << *ptr << endl;
    ptr = &y;
    cout << "*ptr: " << *ptr << endl;
    return 0;
}
