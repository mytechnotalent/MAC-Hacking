#include <iostream>
using namespace std;

class Car {
public:
    string brand;
    int year;

    Car() {
        brand = "Unknown";
        year = 2000;
    }

    void show() {
        cout << brand << " " << year << endl;
    }
};

int main() {
    Car c;
    c.show();
    return 0;
}
