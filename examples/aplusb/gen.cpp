#include "gen-random.h"
#include "gen-control.h"

bool validate(testreader& in) {
    int a, b;
    in.get(a, b);
    return a != b; // for test only
}

bool check(testreader& in, testreader& out) {
    int a, b, c;
    in.get(a, b);
    out.get(c);
    return a + b == c;
}

bool judge(testreader&, testreader& out, testreader& ans) {
    int c1, c2;
    out.get(c1);
    ans.get(c2);
    return c1 == c2;
}

void wrong_answer(testreader& in, testdata& out) {
    int a, b;
    in.get(a, b);
    out.put(a ^ b);
}

int main() {
    problem("problem", _std);
    std_config(PT_VALIDATOR, validate);
    std_config(PT_CHECKER, check);
    std_config(PT_JUDGER, judge);
    std_config(PT_SOLUTION, std::make_pair(_suf("out.wa"), wrong_answer));
    testconfig C(_config);
    each_eval_with(C, _in, _ans, [](testconfig& C, testdata& D) {
        int A, B;
        C.get(A, B);
        D.put(randInt(1, A), randInt(1, B));
    });
    return 0;
}
