#include <iostream>
using namespace std;

int sumArray(int values[], int size) {
    int total = 0;
    for (int i = 0; i < size; i++) {
        total += values[i];
    }
    return total;
}

int main() {
    int data[5] = {1, 2, 3, 4, 5};
    cout << "sumArray(data, 5): " << sumArray(data, 5) << endl;
    return 0;
}
