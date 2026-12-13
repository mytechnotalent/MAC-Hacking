#include <iostream>
using namespace std;

class Complex {
public:
    int re;
    int im;

    Complex(int r, int i) : re(r), im(i) {}

    Complex operator+(const Complex& o) {
        return Complex(re + o.re, im + o.im);
    }

    void show() {
        cout << re << "+" << im << "i" << endl;
    }
};

int main() {
    Complex a(2, 3);
    Complex b(4, 5);
    Complex c = a + b;
    c.show();
    return 0;
}
