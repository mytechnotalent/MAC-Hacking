#include <iostream>
using namespace std;

void boost(int &value) {
    value += 10;
}

int main() {
    int score = 50;
    boost(score);
    cout << "score: " << score << endl;
    return 0;
}
