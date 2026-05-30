# Custom and manual workflows

When the standard workflow does not fit a problem, provide a custom workflow. If you only need IO, config, and random utilities, manage the process manually.

## Custom workflow

A workflow is a function with this form:

```cpp
bool workflow(const std::string& in, const std::string& out, int id);
```

It receives the input file path, output file path, and case id. It returns whether the case is considered successful.

Example:

```cpp
#include "gen-control.h"

bool my_workflow(const std::string& in, const std::string& out, int id) {
    std::cerr << "case #" << id << ": " << in << " -> " << out << '\n';

    // Run any program you want.
    // This example runs ./std with stdin = in and stdout = out.
    return eval(execname("std"), {}, in, out);
}

void gen_case(testconfig& c, testdata& d) {
    int n;
    c.get(n);
    d.line(n);
}

int main() {
    problem("sample", my_workflow);

    testconfig c(_config);
    each_eval_with(c, _in, _ans, gen_case);
}
```

Use a custom workflow when the standard workflow is too restrictive, for example when a problem needs multiple output files, special post-processing, or a nonstandard answer-generation process.
## No workflow: manually manage the process

A program may use mugen only for config parsing, data writing, random numbers, and utility helpers. In this mode, call only:

```cpp
problem("name");
```

Do not call `eval_with` or `each_eval_with`, because those require an enabled workflow.

Example:

```cpp
#include "gen-io.h"
#include "gen-random.h"

int main() {
    problem("manual");

    testconfig c(_config);

    eachconfig(c, [](testconfig& c, int id) {
        int l, r;
        c.get(l, r);

        testdata d(_in(id));
        d.line(randInt(l, r), randInt(l, r));
    });
}
```

This mode is useful when you want to manage answer generation yourself, or when the current program only writes input files.
