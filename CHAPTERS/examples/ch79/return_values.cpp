#include <iostream>
using namespace std;

int clampScore(int score) {
    if (score > 100) {
        return 100;
    }
    return score;
}

int main() {
    cout << "clampScore(120): " << clampScore(120) << endl;
    cout << "clampScore(80): " << clampScore(80) << endl;
    return 0;
}
