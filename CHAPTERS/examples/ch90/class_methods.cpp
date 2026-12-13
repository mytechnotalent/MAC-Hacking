#include <iostream>
using namespace std;

class Car {
public:
    string brand;
    int speed;

    void show();
    void accelerate(int amount);
};

void Car::show() {
    cout << brand << " speed: " << speed << endl;
}

void Car::accelerate(int amount) {
    speed += amount;
}

int main() {
    Car c;
    c.brand = "Volvo";
    c.speed = 60;
    c.accelerate(20);
    c.show();
    return 0;
}
