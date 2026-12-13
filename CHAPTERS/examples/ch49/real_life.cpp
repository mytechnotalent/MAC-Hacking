#include <iostream>
using namespace std;

int main() {
    int age = 65;
    int price;
    if (age < 12) {
        price = 5;
    } else if (age < 65) {
        price = 20;
    } else {
        price = 15;
    }
    cout << "Age: " << age << endl;
    cout << "Ticket price: " << price << endl;
    return 0;
}
