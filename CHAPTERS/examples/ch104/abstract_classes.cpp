#include <iostream>
using namespace std;

class Shape {
public:
    virtual double area() const = 0;
    virtual ~Shape() {}
};

class Rect : public Shape {
    double w;
    double h;

public:
    Rect(double w, double h) : w(w), h(h) {}

    double area() const override {
        return w * h;
    }
};

int main() {
    Rect r(3, 4);
    Shape* s = &r;
    cout << "Area: " << s->area() << endl;
    return 0;
}
