#include <iostream>
using namespace std;

enum Level {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3
};

int main() {
    Level myLevel = MEDIUM;
    cout << "Level: " << myLevel << endl;
    if (myLevel == HIGH) {
        cout << "High priority" << endl;
    } else {
        cout << "Normal priority" << endl;
    }
    return 0;
}
