#include <iostream>
using namespace std;

class Car {
public:
    string brand;
    int year;

    Car() {
        brand = "Generic";
        year = 2000;
    }

    Car(string b, int y) {
        brand = b;
        year = y;
    }

    void show() {
        cout << brand << " " << year << endl;
    }
};

int main() {
    Car a;
    Car b("BMW", 1999);
    a.show();
    b.show();
    return 0;
}
