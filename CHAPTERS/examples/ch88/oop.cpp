#include <iostream>
using namespace std;

class Player {
public:
    string name;
    int score;

    void show() {
        cout << name << " scored " << score << endl;
    }
};

int main() {
    Player p;
    p.name = "Ada";
    p.score = 42;
    p.show();
    cout << "Objects: 1" << endl;
    return 0;
}
