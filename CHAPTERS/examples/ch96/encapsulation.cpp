#include <iostream>
using namespace std;

class Account {
private:
    int balance;

public:
    Account() {
        balance = 0;
    }

    void deposit(int amount) {
        if (amount < 0) {
            cout << "Rejected" << endl;
            return;
        }
        balance += amount;
        cout << "Balance: " << balance << endl;
    }
};

int main() {
    Account a;
    a.deposit(50);
    a.deposit(-20);
    return 0;
}
