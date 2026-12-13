#include <iostream>
#include <string>
using namespace std;

int main() {
    int age = 25;
    double price = 19.99;
    char grade = 'A';
    string name = "Cora";
    bool isStudent = true;
    const int minutesPerHour = 60;

    cout << "Name: " << name << endl;
    cout << "Age: " << age << endl;
    cout << "Price: " << price << endl;
    cout << "Grade: " << grade << endl;
    cout << "Student: " << isStudent << endl;
    cout << "Minutes per hour: " << minutesPerHour << endl;

    age = 30;
    cout << "New age: " << age << endl;

    return 0;
}
