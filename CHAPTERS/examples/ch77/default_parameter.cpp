#include <iostream>
#include <string>
using namespace std;

void banner(string title, int width = 12) {
    cout << title << " [" << width << "]" << endl;
}

int main() {
    banner("Default");
    banner("Custom", 4);
    return 0;
}
