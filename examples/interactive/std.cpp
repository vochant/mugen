#include <bits/stdc++.h>
using namespace std;

int n;

int main() {
    cin >> n;
    for (int i = 1; i <= 3; i++) {
        cout << "? " << i << '\n';
        cout.flush();
        int ok;
        cin >> ok;
        if (ok) {
            cout << "! " << n * i << '\n';
            cout.flush();
            return 0;
        }
    }
    cout << "! -1\n";
    cout.flush();
    return 0;
}