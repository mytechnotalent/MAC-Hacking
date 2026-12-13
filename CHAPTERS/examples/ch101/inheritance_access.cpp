#include <iostream>
using namespace std;

class A {
public:
    int pub = 1;

protected:
    int prot = 2;

private:
    int priv = 3;
};

class B : protected A {
public:
    int getPub() {
        return pub;
    }

    int getProt() {
        return prot;
    }
};

int main() {
    B b;
    cout << "pub: " << b.getPub() << endl;
    cout << "prot: " << b.getProt() << endl;
    return 0;
}
