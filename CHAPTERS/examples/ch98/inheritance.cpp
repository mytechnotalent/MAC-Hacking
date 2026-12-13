#include <iostream>
using namespace std;

class Animal {
public:
    int age = 3;

    void eat() {
        cout << "Eating" << endl;
    }
};

class Dog : public Animal {
public:
    void bark() {
        cout << "Woof" << endl;
    }
};

int main() {
    Dog d;
    cout << "Age: " << d.age << endl;
    d.eat();
    d.bark();
    return 0;
}
