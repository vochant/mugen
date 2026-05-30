#include "gen-control.h"

void std1(testreader&, testdata&) {}

int main() {
    problem("problem", _std);
    std_config(PT_STD, std1);
    std_config(PT_SOLUTION, std::make_pair(_suf("out.tle"), "tle"));
    timelimit(5000);

    testconfig C(_config);
    each_eval_with(C, _in, _ans, [](testconfig&, testdata&) {});
}