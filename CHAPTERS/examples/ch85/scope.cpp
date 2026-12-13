#include <iostream>
using namespace std;

int score = 100;

int main() {
    cout << "global: " << score << endl;

    int score = 5;
    cout << "local: " << score << endl;

    {
        int score = 9;
        cout << "block: " << score << endl;
    }

    cout << "local after: " << score << endl;
    return 0;
}
