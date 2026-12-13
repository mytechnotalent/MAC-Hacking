#include <iostream>
#include <string>
using namespace std;

struct Car {
    string brand;
    int year;
};

int main() {
    Car myCar;
    myCar.brand = "BMW";
    myCar.year = 1999;
    cout << myCar.brand << " " << myCar.year << endl;
    return 0;
}
