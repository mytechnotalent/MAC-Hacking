#include <iostream>
using namespace std;

class Swimmer {
public:
    void swim() {
        cout << "Swimming" << endl;
    }
};

class Flyer {
public:
    int wings = 2;

    void fly() {
        cout << "Flying" << endl;
    }
};

class Duck : public Swimmer, public Flyer {
public:
    void quack() {
        cout << "Quack" << endl;
    }
};

int main() {
    Duck d;
    cout << "Wings: " << d.wings << endl;
    d.swim();
    d.fly();
    d.quack();
    return 0;
}
