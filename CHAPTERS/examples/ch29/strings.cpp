#include <iostream>
#include <string>
using namespace std;

int main() {
    string greeting = "Hello";
    string name = "Cora";
    string message = greeting + " " + name + "!";
    cout << message << endl;

    cout << "Length: " << message.length() << endl;
    cout << "First: " << message[0] << endl;
    cout << "Last: " << message[message.length() - 1] << endl;

    string special = "Line1\nLine2";
    cout << special << endl;

    string input = "42";
    int number = stoi(input);
    cout << "Number + 1: " << number + 1 << endl;

    const char* cstr = "C-style";
    cout << cstr << endl;

    string converted = to_string(99);
    cout << converted << endl;
    return 0;
}
