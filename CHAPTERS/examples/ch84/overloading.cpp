#include <iostream>
#include <string>
using namespace std;

void show(int value) {
    cout << "int: " << value << endl;
}

void show(double value) {
    cout << "double: " << value << endl;
}

void show(string value) {
    cout << "string: " << value << endl;
}

int main() {
    show(7);
    show(2.5);
    show("hello");
    return 0;
}
