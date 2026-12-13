#include <iostream>
using namespace std;

class Animal {
public:
    int age = 3;

    void eat() {
        cout << "Animal eats" << endl;
    }
};

class Dog : public Animal {
public:
    void bark() {
        cout << "Dog barks" << endl;
    }
};

class Puppy : public Dog {
public:
    void play() {
        cout << "Puppy plays" << endl;
    }
};

int main() {
    Puppy p;
    cout << "Age: " << p.age << endl;
    p.eat();
    p.bark();
    p.play();
    return 0;
}
