#include <iostream>
using namespace std;

int main() {
    int stackValue = 7;
    int *heapValue = new int(42);
    cout << "stack: " << stackValue << endl;
    cout << "heap: " << *heapValue << endl;
    delete heapValue;
    return 0;
}
