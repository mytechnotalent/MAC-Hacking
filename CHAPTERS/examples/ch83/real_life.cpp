#include <iostream>
using namespace std;

int tax(int amount, int percent) {
    return amount * percent / 100;
}

int main() {
    int price = 200;
    int rate = 8;
    cout << "Tax: " << tax(price, rate) << endl;
    cout << "Total: " << price + tax(price, rate) << endl;
    return 0;
}
