#include <iostream>
using namespace std;

int main() {
    int ages[5] = {12, 15, 18, 21, 30};
    int sum = 0;
    for (int i = 0; i < 5; i++) {
        sum += ages[i];
    }
    cout << "Average age: " << sum / 5 << endl;
    return 0;
}
