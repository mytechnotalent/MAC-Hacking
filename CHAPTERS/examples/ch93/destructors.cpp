#include <iostream>
using namespace std;

class File {
public:
    const char* name;

    File(const char* n) {
        name = n;
        cout << "Open " << name << endl;
    }

    ~File() {
        cout << "Close " << name << endl;
    }
};

int main() {
    File f("data.txt");
    cout << "Working" << endl;
    return 0;
}
