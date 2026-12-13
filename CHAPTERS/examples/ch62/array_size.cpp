#include <iostream>
using namespace std;

int main() {
    int data[] = {1, 2, 3, 4, 5, 6};
    int count = sizeof(data) / sizeof(data[0]);
    cout << "Count: " << count << endl;
    return 0;
}
