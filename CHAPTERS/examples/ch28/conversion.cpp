#include <iostream>
using namespace std;

int main() {
    int i = 10;
    double d = i;
    cout << "d = " << d << endl;

    double pi = 3.99;
    int truncated = pi;
    cout << "truncated = " << truncated << endl;

    int explicitInt = static_cast<int>(pi);
    cout << "explicitInt = " << explicitInt << endl;

    char c = 'A';
    int ascii = c;
    cout << "ascii = " << ascii << endl;

    int code = 66;
    char letter = static_cast<char>(code);
    cout << "letter = " << letter << endl;

    float f = 3.5f;
    double promoted = f;
    cout << "promoted = " << promoted << endl;
    return 0;
}
