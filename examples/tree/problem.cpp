#include <bits/stdc++.h>
using namespace std;

int n;
vector<int> G[1024];

int dfs(int u, int f) {
    int ans = 1;
    for (auto v : G[u]) {
        if (v != f) ans = max(ans, dfs(v, u) + 1);
    }
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> n;
    for (int i = 1; i < n; i++) {
        int u, v;
        cin >> u >> v;
        G[u].push_back(v);
        G[v].push_back(u);
    }
    cout << dfs(1, 0);
    return 0;
}