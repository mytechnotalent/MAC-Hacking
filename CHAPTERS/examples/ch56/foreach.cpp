#include <iostream>
using namespace std;

int main() {
    int numbers[5] = {10, 20, 30, 40, 50};
    for (int n : numbers) {
        cout << n << " ";
    }
    cout << endl;
    return 0;
}
