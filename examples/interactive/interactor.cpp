#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

int main(int argc, char** argv) {
    assert(argc == 4);
    ifstream in(argv[1]), ans(argv[3]);
    ofstream out(argv[2]);
    assert(in.good() && out.good() && ans.good());
    int n, m, a;
    in >> n >> m;
    ans >> a;
    cout << n << '\n';
    cout.flush();
    for (;;) {
        string op;
        cin >> op;
        if (op == "?") {
            int x;
            cin >> x;
            if (x == m) cout << "1\n";
            else cout << "0\n";
            cout.flush();
        }
        else if (op == "!") {
            int x;
            cin >> x;
            if (x == a) {
                out << "ok accepted";
                return 0;
            }
            else {
                out << "wa expected " << a << " but found " << x;
                return 1;
            }
        }
        else {
            cout << "-1\n";
            cout.flush();
            out << "wa illegal operation";
            return 1;
        }
    }
    out << "fail reached unreachable code";
    return 3;
}