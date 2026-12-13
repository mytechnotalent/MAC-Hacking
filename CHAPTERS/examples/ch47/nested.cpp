#include <iostream>
using namespace std;

int main() {
    int x = 20;
    int y = 30;
    if (x > 10) {
        if (y > 25) {
            cout << "Both conditions are true" << endl;
        } else {
            cout << "x > 10 but y <= 25" << endl;
        }
    } else {
        cout << "x <= 10" << endl;
    }
    return 0;
}
