# Standard workflow

This page explains the `_std` workflow and how to configure the standard solution, validator, checker, and judger.

The standard workflow is enabled by:

```cpp
problem("name", _std);
```

It is intended for ordinary problem data generation:

1. Generate input.
2. Optionally validate input.
3. Run the standard solution.
4. Optionally check the standard output.
5. Optionally run known alternative or wrong solutions.
6. Optionally use a judger/checker to verify generated outputs.

## Configuring components

Use:

```cpp
std_config(type, value);
```

where `type` is one of:

```cpp
PT_STD
PT_VALIDATOR
PT_CHECKER
PT_JUDGER
PT_SOLUTION
PT_HELPER
PT_INTERACTOR
OP_CHECKER_COMPATIBLE
OP_VALIDATOR_BY_ARG
```

Notes:

- `PT_*` configures standard workflow components.
- `OP_*` configures standard workflow behavior switches.
- `OP_CHECKER_COMPATIBLE` defaults to `true` and controls whether program checkers use the testlib-compatible 3-argument call.
- `OP_VALIDATOR_BY_ARG` defaults to `false` and controls whether program validators receive input via stdin or argv.
## Standard solution

Program standard solution:

```cpp
std_config(PT_STD, execname("std"));
```

Function standard solution:

```cpp
std_config(PT_STD, [](testreader& in, testdata& out) {
    long long a, b;
    in.get(a, b);
    out.line(a + b);
});
```

`PT_STD` is the answer generator for the rest of the workflow. It may be a program or a function, and it does not have to be the full reference implementation, but it cannot be `_none` if you want to run later steps such as checker, judger, or additional solutions. Even if the standard-answer step does nothing, `PT_STD` still needs to be present.

Disable standard solution:

```cpp
std_config(PT_STD, _none);
```

If `PT_STD` is not configured, `_std` tries to use the default executable:

```cpp
execname(problemName)
```
## Validator

Program validator:

```cpp
std_config(PT_VALIDATOR, execname("validator"));
```

Function validator:

```cpp
std_config(PT_VALIDATOR, [](testreader& in) -> bool {
    int n;
    in.get(n);
    return 1 <= n && n <= 100000;
});
```

Program validator ABI:

```text
validator < input.in
```

You can switch validator input passing to argv with:

```cpp
std_config(OP_VALIDATOR_BY_ARG, true);
```

Then the program validator ABI becomes:

```text
validator input.in
```

Exit code `0` means valid. Nonzero means invalid or validator failure.
## Checker

Program checker:

```cpp
std_config(PT_CHECKER, execname("checker"));
```

Function checker:

```cpp
std_config(PT_CHECKER, [](testreader& in, testreader& out) -> bool {
    // Return true if the generated answer is accepted.
    return true;
});
```

Program checker ABI:

```text
checker input.in output.out output.out
```

This matches the typical testlib checker call style (`checker input output answer`), but mugen always passes the same file as the second and third arguments. If you write your own checker, you may ignore the third argument.

You can disable testlib-compatible checker calling with:

```cpp
std_config(OP_CHECKER_COMPATIBLE, false);
```

Then the program checker ABI becomes:

```text
checker input.in output.out
```

Exit code `0` means accepted. Nonzero means rejected.
## Judger

Program judger:

```cpp
std_config(PT_JUDGER, execname("checker"));
```

Function judger:

```cpp
std_config(PT_JUDGER, [](testreader& in, testreader& out, testreader& ans) -> bool {
    // Return true if out is accepted compared with ans.
    return false;
});
```

Program judger ABI:

```text
judger input.in output.out answer.out
```

This is compatible with the common testlib checker argument order:

```text
checker input output answer
```

In the standard workflow, a judger is commonly used to test additional solutions. For example, when the output comes from a known wrong solution, exit code `0` means the output was accepted by the judger and should usually be investigated.
