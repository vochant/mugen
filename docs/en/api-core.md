# Core API

This page lists the core interfaces for problem naming, file names, IO, config, eval, workflows, and standard workflow configuration.

## Basic problem helpers

```cpp
void problem(const std::string& name);
void problem(const std::string& name, const workflow_t& workflow);

std::string execname(const std::string& name);

std::string _nin(T id);
std::string _nout(T id);
std::string _nans(T id);

_in(id);
_out(id);
_ans(id);
```

`problem(name)` only sets the problem name. It does not enable `eval_with`.

`problem(name, _std)` enables the standard workflow.

`execname(name)` returns:

```text
.\name.exe   on Windows
./name       on Unix-like systems
```
## Tags

```cpp
_config
_line
_none
```

- `_config`: open the default config file.
- `_line`: line break tag for `put`.
- `_none`: disable a standard workflow component.
## IO API

```cpp
class testdata {
public:
    testdata(const std::string& name);

    testdata& put(T value);
    testdata& put(const T&... args);
    testdata& put(const std::vector<T>& vec);
    testdata& put(const std::pair<Ta, Tb>& p);
    testdata& put(const std::tuple<T...>& t);

    testdata& line();
    testdata& line(const T&... args);

    testdata& attr(const T& value);
    testdata& attr(const T&... args);

    testdata& prec(int n);
    testdata& lf(bool enabled = true);
    testdata& crlf(bool enabled = true);

    const std::string& name() const;
    std::fstream& raw();
    void close();
};
```

```cpp
class testreader {
public:
    testreader(const std::string& name);

    testreader& get(T& value);
    testreader& get(T&... values);

    bool eof() const;
    const std::string& name() const;
    std::fstream& raw();
    void close();
};
```

```cpp
class testconfig : public testreader {
public:
    testconfig(const std::string& name);
    testconfig(_config_t);

    testconfig& get(T& value);
    testconfig& get(T&... values);
};
```
## Config and multitest helpers

```cpp
void eachconfig(testconfig& c, std::function<void(testconfig&, int)> func);

void multitest(int T, testdata& d, std::function<void(testdata&, int)> func);

void multitest(
    testconfig& c,
    testdata& d,
    std::function<void(testconfig&, testdata&, int)> func
);
```
## Eval API

```cpp
struct eval_t {
    i64 cputime;
    i64 walltime;
    bool tle;
    bool mle;
    i64 mem;
    u32 code;

    enum exit_t : u8 {
        exited,
        signal,
        ntstatus,
        unknown
    } type;
};
```

```cpp
void timelimit(i64 ms);
void memorylimit(i64 kib);

eval_t last_eval_detail();
std::pair<eval_t, eval_t> last_eval_interactive_details();
eval_t last_eval_interactor_detail();
eval_t last_eval_program_detail();

bool eval(
    const std::string& program,
    std::vector<std::string> args = {},
    std::optional<std::string> in = std::nullopt,
    std::optional<std::string> out = std::nullopt
);

bool eval(
    const std::string& in,
    const std::string& out,
    const std::string& program
);

bool eval_interactive(
    const std::string& interactor,
    const std::string& program,
    std::vector<std::string> args = {}
);
```

`eval` returns true only when the program exits normally with code `0` and passes configured time/memory checks.

`eval_interactive` runs an interactor and a candidate program as an I/O pair. It returns true only when both sides exit normally with code `0` and pass their own configured time/memory checks. Use the interactive detail getters to inspect each side independently.
## Workflow API

```cpp
using workflow_t = std::function<bool(const std::string&, const std::string&, int)>;

bool _std(const std::string& in, const std::string& out, int id);
```

Standard workflow entry:

```cpp
problem("name", _std);
```

Custom workflow entry:

```cpp
bool my_workflow(const std::string& in, const std::string& out, int id);
problem("name", my_workflow);
```
## Standard workflow configuration

```cpp
enum stdconf_t {
    PT_STD,
    PT_VALIDATOR,
    PT_CHECKER,
    PT_JUDGER,
    PT_SOLUTION,
    PT_HELPER,
    PT_INTERACTOR,
    OP_CHECKER_COMPATIBLE,
    OP_VALIDATOR_BY_ARG
};
```

```cpp
template<typename T>
void std_config(stdconf_t type, const T& value);
```

Accepted values:

```cpp
std_config(PT_STD, _none);
std_config(PT_STD, "program");
std_config(PT_STD, stdfunc_t);

std_config(PT_VALIDATOR, _none);
std_config(PT_VALIDATOR, "program");
std_config(PT_VALIDATOR, validatefunc_t);

std_config(PT_CHECKER, _none);
std_config(PT_CHECKER, "program");
std_config(PT_CHECKER, checkfunc_t);

std_config(PT_JUDGER, _none);
std_config(PT_JUDGER, "program");
std_config(PT_JUDGER, judgefunc_t);

std_config(PT_SOLUTION, std::pair<std::function<std::string(int)>, std::string>);
std_config(PT_SOLUTION, std::pair<std::function<std::string(int)>, stdfunc_t>);

std_config(PT_HELPER, std::pair<std::function<std::vector<std::string>(int)>, std::string>);
std_config(PT_HELPER, std::pair<std::function<std::vector<std::string>(int)>, helperfunc_t>);

std_config(PT_INTERACTOR, _none);
std_config(PT_INTERACTOR, "program");

std_config(OP_CHECKER_COMPATIBLE, true);
std_config(OP_CHECKER_COMPATIBLE, false);

std_config(OP_VALIDATOR_BY_ARG, false);
std_config(OP_VALIDATOR_BY_ARG, true);
```

`OP_CHECKER_COMPATIBLE` defaults to `true`. `OP_VALIDATOR_BY_ARG` defaults to `false`.
## Generator registry

```cpp
void add_gen(const std::string& name, gen_t gen);

const gen_t& get_gen(const std::string& name);
```
## Generate and evaluate

```cpp
bool eval_with(
    testconfig& c,
    const std::string& in,
    const std::string& out,
    const gen_t& gen,
    int id = 0
);

bool eval_with(
    testconfig& c,
    const std::string& in,
    const std::string& out,
    const std::string& gen_name,
    int id = 0
);
```

```cpp
void each_eval_with(
    testconfig& c,
    std::function<std::string(int)> in,
    std::function<std::string(int)> out,
    std::function<void()> onerr = _nothing
);
```

```cpp
void each_eval_with(
    testconfig& c,
    std::function<std::string(int)> in,
    std::function<std::string(int)> out,
    const gen_t& gen,
    std::function<void()> onerr = _nothing
);
```
