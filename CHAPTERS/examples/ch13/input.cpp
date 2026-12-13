#include <iostream>
#include <string>
using namespace std;

int main() {
    int age;
    cout << "Enter your age: ";
    cin >> age;
    cout << "You are " << age << " years old." << endl;

    string name;
    cout << "Enter your name: ";
    cin >> name;
    cout << "Hello " << name << endl;

    cin.ignore();
    string fullName;
    cout << "Enter your full name: ";
    getline(cin, fullName);
    cout << "Full name: " << fullName << endl;

    return 0;
}
