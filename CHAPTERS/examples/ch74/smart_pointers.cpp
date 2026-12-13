#include <iostream>
#include <memory>
using namespace std;

int main() {
    unique_ptr<int> value = make_unique<int>(7);
    cout << "value: " << *value << endl;
    return 0;
}
