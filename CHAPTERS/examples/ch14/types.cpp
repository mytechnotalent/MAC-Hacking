#include <iostream>
#include <string>
using namespace std;

int main() {
    int myNum = 1000;
    float myFloat = 5.75f;
    double myDouble = 19.99;
    char myLetter = 'D';
    bool myBoolean = true;
    string myText = "Hello";
    auto autoNum = 42;
    auto autoText = "Cora";

    cout << "int: " << myNum << " (size " << sizeof(int) << ")" << endl;
    cout << "float: " << myFloat << " (size " << sizeof(float) << ")" << endl;
    cout << "double: " << myDouble << " (size " << sizeof(double) << ")" << endl;
    cout << "char: " << myLetter << " (size " << sizeof(char) << ")" << endl;
    cout << "bool: " << myBoolean << " (size " << sizeof(bool) << ")" << endl;
    cout << "string: " << myText << " (size " << sizeof(string) << ")" << endl;
    cout << "auto int: " << autoNum << endl;
    cout << "auto text: " << autoText << endl;

    return 0;
}
