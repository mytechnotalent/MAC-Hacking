#include <iostream>
using namespace std;

int main() {
    int age = 25;
    cout << "Age: " << age << endl;

    {
        int inner = 42;
        cout << "Inner: " << inner << endl;
    }

    return 0;
}
