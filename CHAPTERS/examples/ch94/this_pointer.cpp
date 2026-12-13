#include <iostream>
using namespace std;

class Player {
public:
    int score;

    Player(int score) {
        this->score = score;
    }

    Player& add(int n) {
        this->score += n;
        return *this;
    }

    void show() {
        cout << "Score: " << score << endl;
    }
};

int main() {
    Player p(10);
    p.add(5).add(5);
    p.show();
    return 0;
}
