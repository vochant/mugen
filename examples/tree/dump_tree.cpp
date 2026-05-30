#include <cassert>
#include <vector>
#include <fstream>
using namespace std;

int n, cnt_deg[1024], max_deg, sum_deg;
vector<int> G[1024];

int main(int argc, char** argv) {
    assert(argc == 3);
    ifstream in(argv[1]);
    ofstream out(argv[2]);
    assert(in.good() && out.good());
    in >> n;
    for (int i = 1; i < n; i++) {
        int u, v;
        in >> u >> v;
        G[u].push_back(v);
        G[v].push_back(u);
    }
    for (int i = 1; i <= n; i++) {
        max_deg = max<int>(max_deg, G[i].size());
        sum_deg += G[i].size();
        cnt_deg[G[i].size()]++;
    }
    out << "n = " << n << ", sum_deg = " << sum_deg << ", max_deg = " << max_deg << '\n';
    for (int i = 0; i <= max_deg; i++) {
        if (cnt_deg[i] != 0) out << i << ": " << cnt_deg[i] << " nodes\n";
    }
    return 0;
}