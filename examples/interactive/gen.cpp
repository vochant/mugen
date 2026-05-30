#include "gen-control.h"

void get_answer(testreader& R, testdata& D) {
    int n, m;
    R.get(n, m);
    D.put(n * m);
}

int main() {
    problem("problem", _std);
    std_config(PT_STD, get_answer);
    std_config(PT_INTERACTOR, execname("interactor"));
    std_config(PT_SOLUTION, std::make_pair(_out, execname("std")));
    std_config(PT_SOLUTION, std::make_pair(_suf("out.wa"), execname("wrong")));
    testconfig C(_config);
    each_eval_with(C, _in, _ans, [](testconfig& C, testdata& D) {
        int n, m;
        C.get(n, m);
        D.put(n, m);
    });
    return 0;
}