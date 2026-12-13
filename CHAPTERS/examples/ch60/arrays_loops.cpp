#include <iostream>
using namespace std;

int main() {
    int nums[5] = {3, 6, 9, 12, 15};
    int sum = 0;
    for (int i = 0; i < 5; i++) {
        cout << nums[i] << " ";
        sum += nums[i];
    }
    cout << endl;
    cout << "Sum: " << sum << endl;
    return 0;
}
