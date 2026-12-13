#include <iostream>
using namespace std;

struct Point {
    int x;
    int y;
};

int manhattan(Point p) {
    return p.x + p.y;
}

int main() {
    Point p = {3, 4};
    cout << "manhattan(p): " << manhattan(p) << endl;
    return 0;
}
