# Other solutions, helpers, and interactors

This page groups `PT_SOLUTION`, `PT_HELPER`, and `PT_INTERACTOR` so the main workflow page stays focused.

## Other solutions

Add another solution with:

```cpp
std_config(PT_SOLUTION, std::pair{file_name_func, execname("other")});
```

Example:

```cpp
std_config(PT_SOLUTION, std::pair{
    _suf("out.other"),
    execname("other")
});
```

Function solution:

```cpp
std_config(PT_SOLUTION, std::pair{
    _suf("out.other"),
    [](testreader& in, testdata& out) {
        long long a, b;
        in.get(a, b);
        out.line(a + b + 1);
    }
});
```
## Helpers

Helpers are auxiliary programs or callbacks for problem-setting tasks that are not part of the standard solution/checker flow. Typical uses include generating summaries, formatting reports, converting data, or producing other helper outputs.

Program helpers are configured with `PT_HELPER` and receive only command-line arguments. mugen does not redirect stdin/stdout for them; if they need files, they should open and manage those files themselves.

Example:

```cpp
std_config(PT_HELPER, std::pair{
    [](int id) { return std::vector<std::string>{"--case", std::to_string(id)}; },
    execname("summary")
});
```

Function helpers are local callbacks that receive the argument vector directly:

```cpp
std_config(PT_HELPER, std::pair{
    [](int id) { return std::vector<std::string>{"--case", std::to_string(id)}; },
    [](std::vector<std::string> args) {
        // Handle args yourself.
    }
});
```
## Interactors

Interactors are IO interaction programs. Configure them with `PT_INTERACTOR`:

```cpp
std_config(PT_INTERACTOR, execname("interactor"));
```

An interactor talks to the candidate program through stdin/stdout. mugen runs the pair with `eval_interactive(interactor, program, args)` and checks both sides independently. The overall result is successful only when both processes exit normally with code `0` and pass their own time/memory checks.

When an interactor exists, function-style solutions are not supported: additional solutions must be programs. This matches the actual workflow implementation, which launches the interactor and the program separately.

If your interaction logic is implemented with functions instead of a separate program, compose the grader and the program yourself in C++ and include the grader code directly. That is, build your own grader harness rather than trying to use a function-style `PT_INTERACTOR` mode; mugen only provides program-style interactors.

For diagnostics, the interactive run stores both sides separately and you can inspect them with `last_eval_interactive_details()`, `last_eval_interactor_detail()`, and `last_eval_program_detail()`.

If both the program and interactor exit normally, mugen will still account for the interactor result first whenever an interactor is configured, even when no judger is present. A nonzero result is treated as a wrong answer or a problem with the interactor itself.
