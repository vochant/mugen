#include "gen-control.h"
#include "gen-random.h"
#include "gen-vector.h"

typedef std::pair<int, int> pii;
typedef std::vector<pii> graph;

std::vector<std::string> dump_tree_argv(int id) {
    return {
        _in(id),
        _suf("txt")(id)
    };
}

graph gen_random(int n) {
    return gvec::make<pii>(n - 1, [](int x) -> pii { return {randInt(1, x + 1), x + 2}; });
}

graph gen_chain(int n) {
    return gvec::make<pii>(n - 1, [](int x) -> pii { return {x + 1, x + 2}; });
}

graph gen_star(int n) {
    return gvec::make<pii>(n - 1, [](int x) -> pii { return {1, x + 2}; });
}

int main() {
    problem("problem", _std);
    std_config(PT_HELPER, make_pair(dump_tree_argv, execname("dump_tree")));
    testconfig C(_config);
    each_eval_with(C, _in, _ans, [](testconfig& C, testdata& D) {
        int n;
        options opt;
        C.get(n, opt);
        D.line(n);
        std::string pattern = opt.get("pattern", "random");
        if (pattern == "chain") D.put(gen_chain(n));
        else if (pattern == "star") D.put(gen_star(n));
        else D.put(gen_random(n));
    });
    return 0;
}