#include <iostream>
using namespace std;

class Account {
private:
    int balance;

public:
    Account() {
        balance = 100;
    }

    int getBalance() {
        return balance;
    }
};

int main() {
    Account a;
    cout << "Balance: " << a.getBalance() << endl;
    return 0;
}
