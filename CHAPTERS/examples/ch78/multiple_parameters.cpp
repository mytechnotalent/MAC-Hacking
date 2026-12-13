#include <iostream>
using namespace std;

int boxVolume(int length, int width, int height) {
    return length * width * height;
}

int main() {
    cout << "boxVolume(2, 3, 4): " << boxVolume(2, 3, 4) << endl;
    return 0;
}
