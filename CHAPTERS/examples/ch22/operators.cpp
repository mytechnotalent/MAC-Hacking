#include <iostream>
using namespace std;

int main() {
    int x = 10, y = 3;
    cout << "x + y = " << x + y << endl;
    cout << "x - y = " << x - y << endl;
    cout << "x * y = " << x * y << endl;
    cout << "x / y = " << x / y << endl;
    cout << "x % y = " << x % y << endl;

    int z = 5;
    z += 2;
    z *= 3;
    cout << "z = " << z << endl;

    cout << "x > y: " << (x > y) << endl;
    cout << "x == y: " << (x == y) << endl;

    bool cond = (x > 5) && (y < 5);
    cout << "cond: " << cond << endl;
    return 0;
}
