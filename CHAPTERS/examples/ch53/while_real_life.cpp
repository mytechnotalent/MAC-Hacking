#include <iostream>
using namespace std;

int main() {
    int n = 5;
    int sum = 0;
    int i = 1;
    while (i <= n) {
        sum += i;
        i++;
    }
    cout << "Sum 1 to " << n << ": " << sum << endl;
    return 0;
}
