#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <variant>
#include <type_traits>

#include "gen-io.h"
#include "gen-eval.h"

// test if a file exists.
inline void testfile(const std::string& name) {
    if (!std::filesystem::exists(name)) err(gen_format("testfile: '%s' does not exist.", name.c_str()));
}

#ifdef GEN_WINDOWS
// On Windows, executable files have a `.exe` extension.
inline std::string execname(const std::string& name) { return ".\\" + name + ".exe"; }
#else
// On Unix, executable files in relative paths must be explicitly specified.
inline std::string execname(const std::string& name) { return "./" + name; }
#endif

// Default input file name of testcase `id`
template<typename T> inline std::string _nin(T id) { return problemName + std::to_string(id) + ".in"; }
// Default output file name of testcase `id`
template<typename T> inline std::string _nout(T id) { return problemName + std::to_string(id) + ".out"; }
// Default answer file name of testcase `id`
template<typename T> inline std::string _nans(T id) { return problemName + std::to_string(id) + ".ans"; }

constexpr inline auto _in = _nin<int>, _out = _nout<int>, _ans = _nans<int>;

template<typename T> inline auto _nsuf(std::string suffix) {
    return [=](T id) {
        return problemName + std::to_string(id) + "." + suffix;
    };
}

constexpr inline auto _suf = _nsuf<int>;

// testdata generator type
typedef std::function<void(testconfig&, testdata&)> gen_t;

inline bool _compare_out(testreader&, testreader& out, testreader& ans) {
    auto& outf = out.raw();
    auto& ansf = ans.raw();
    char ch1, ch2;
    bool hasMore1, hasMore2;
    while (true) {
        while ((hasMore1 = (bool) outf.get(ch1)) && std::isspace(static_cast<unsigned char>(ch1)));
        while ((hasMore2 = (bool) ansf.get(ch2)) && std::isspace(static_cast<unsigned char>(ch2)));
        if (!hasMore1 || !hasMore2) return !hasMore1 && !hasMore2;
        if (ch1 != ch2) return false;
    }
}

namespace sw_components {
    typedef std::function<void(testreader&, testdata&)> stdfunc_t;
    typedef std::function<bool(testreader&)> validatefunc_t;
    typedef std::function<bool(testreader&, testreader&)> checkfunc_t;
    typedef std::function<bool(testreader&, testreader&, testreader&)> judgefunc_t;
    typedef std::function<void(std::vector<std::string>)> helperfunc_t;

    inline std::string std_program;
    inline stdfunc_t std_function = nullptr;

    inline std::string validate_program;
    inline validatefunc_t validate_function = nullptr;

    inline std::string check_program;
    inline checkfunc_t check_function = nullptr;

    inline std::string judge_program;
    inline judgefunc_t judge_function = nullptr;

    inline std::string interaction_program;

    inline std::vector<std::pair<std::function<std::string(int)>, std::variant<std::string, stdfunc_t>>> other_solutions;
    inline std::vector<std::pair<std::function<std::vector<std::string>(int)>, std::variant<std::string, helperfunc_t>>> helpers;

    enum class std_how_t { UNSPECIFIED, NONE, PROGRAM, FUNCTION };
    inline std_how_t std_how = std_how_t::UNSPECIFIED;

    enum class validate_how_t { NONE, PROGRAM, FUNCTION };
    inline validate_how_t validate_how = validate_how_t::NONE;

    enum class check_how_t { NONE, PROGRAM, FUNCTION };
    inline check_how_t check_how = check_how_t::NONE;

    enum class judge_how_t { NONE, PROGRAM, FUNCTION };
    inline judge_how_t judge_how = judge_how_t::NONE;
    
    inline bool has_interactor = false;
    inline bool checker_compatible = true;
    inline bool validator_by_arg = false;
}

// Whether eval_with / each_eval_with is available.
// If false, this control header is used only as config/data helper.
inline bool has_workflow = false;

using workflow_t = std::function<bool(const std::string&, const std::string&, int)>;
inline workflow_t workflow = nullptr;

enum stdconf_t {
    PT_STD, PT_VALIDATOR, PT_CHECKER, PT_JUDGER, PT_SOLUTION, PT_HELPER, PT_INTERACTOR,
    OP_CHECKER_COMPATIBLE, OP_VALIDATOR_BY_ARG
};

inline void problem(const std::string& name) { problemName = name; }

inline void problem(const std::string& name, const workflow_t& func) {
    problemName = name;
    has_workflow = true;
    workflow = func;
}

// Update per-program configuration.
template<typename T>
inline void std_config(stdconf_t type, const T& value) {
    using namespace sw_components;
    if (type == PT_STD) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            std_how = std_how_t::NONE;
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            std_how = std_how_t::PROGRAM;
            testfile(std_program = value);
        }
        else if constexpr (std::is_convertible_v<T, stdfunc_t>) {
            std_how = std_how_t::FUNCTION;
            std_function = value;
        }
        else {
            err("std_config[STD]: must be called with a string or a stdfunc_t or _none.");
        }
    }
    else if (type == PT_VALIDATOR) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            validate_how = validate_how_t::NONE;
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            validate_how = validate_how_t::PROGRAM;
            testfile(validate_program = value);
        }
        else if constexpr (std::is_convertible_v<T, validatefunc_t>) {
            validate_how = validate_how_t::FUNCTION;
            validate_function = value;
        }
        else {
            err("std_config[VALIDATOR]: must be called with a string or a validatefunc_t or _none.");
        }
    }
    else if (type == PT_CHECKER) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            check_how = check_how_t::NONE;
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            check_how = check_how_t::PROGRAM;
            testfile(check_program = value);
        }
        else if constexpr (std::is_convertible_v<T, checkfunc_t>) {
            check_how = check_how_t::FUNCTION;
            check_function = value;
        }
        else {
            err("std_config[CHECKER]: must be called with a string or a checkfunc_t or _none.");
        }
    }
    else if (type == PT_JUDGER) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            judge_how = judge_how_t::NONE;
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            judge_how = judge_how_t::PROGRAM;
            testfile(judge_program = value);
        }
        else if constexpr (std::is_convertible_v<T, judgefunc_t>) {
            judge_how = judge_how_t::FUNCTION;
            judge_function = value;
        }
        else {
            err("std_config[JUDGER]: must be called with a string or a judgefunc_t or _none.");
        }
    }
    else if (type == PT_SOLUTION) {
        if constexpr (std::is_convertible_v<T, std::pair<std::function<std::string(int)>, std::string>>) {
            testfile(value.second);
            other_solutions.emplace_back(value.first, value.second);
        }
        else if constexpr (std::is_convertible_v<T, std::pair<std::function<std::string(int)>, stdfunc_t>>) {
            other_solutions.emplace_back(value.first, value.second);
        }
        else {
            err("std_config[SOLUTION]: must be called with a pair<function<string(int)>, string/stdfunc_t>.");
        }
    }
    else if (type == PT_HELPER) {
        if constexpr (std::is_convertible_v<T, std::pair<std::function<std::vector<std::string>(int)>, std::string>>) {
            testfile(value.second);
            helpers.emplace_back(value.first, value.second);
        }
        else if constexpr (std::is_convertible_v<T, std::pair<std::function<std::vector<std::string>(int)>, helperfunc_t>>) {
            helpers.emplace_back(value.first, value.second);
        }
        else {
            err("std_config[HELPER]: must be called with a pair<function<vector<string>(int)>, string/helperfunc_t>.");
        }
    }
    else if (type == PT_INTERACTOR) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            has_interactor = false;
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            has_interactor = true;
            testfile(interaction_program = value);
        }
        else err("std_config[INTERACTOR]: must be called with a string or _none.");
    }
    else if (type == OP_CHECKER_COMPATIBLE) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            checker_compatible = value;
        }
        else err("std_config[CHECKER_COMPATIBLE]: must be called with a bool.");
    }
    else if (type == OP_VALIDATOR_BY_ARG) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            validator_by_arg = value;
        }
        else err("std_config[VALIDATOR_BY_ARG]: must be called with a bool.");
    }
    else {
        err("std_config: unknown argument: %d", (int) type);
    }
}

// Automatically manage the generation of multitest
inline void multitest(int T, testdata& d, std::function<void(testdata&, int)> func) {
    d.put(T, _line);
    for (int i = 1; i <= T; i++) func(d, i);
}

// Automatically manage the generation of multitest (Read the number of testdatas from the configuration)
inline void multitest(testconfig& c, testdata& d, std::function<void(testconfig&, testdata&, int)> func) {
    int T;
    c.get(T), d.put(T, _line);
    for (int i = 1; i <= T; i++) func(c, d, i);
}

// Perform the same operation for each testdata in the configuration file
inline void eachconfig(testconfig& c, std::function<void(testconfig&, int)> func) {
    int T;
    c.get(T);
    for (int i = 1; i <= T; i++) func(c, i);
}

inline bool _std(const std::string& in, const std::string& out, int id) {
    using namespace sw_components;
    if (std_how == std_how_t::UNSPECIFIED) {
        testfile(std_program = execname(problemName));
        std_how = std_how_t::PROGRAM;
    }
    if (validate_how == validate_how_t::PROGRAM) {
        bool ok = validator_by_arg
            ? eval(validate_program, {in})
            : eval(validate_program, {}, in);
        if (!ok) {
            auto det = last_eval_detail();
            if (det.tle) {
                warn("validator '%s' TLE.", validate_program);
                return false;
            }
            else if (det.mle) {
                warn("validator '%s' MLE.", validate_program);
                return false;
            }
            else if (det.type != eval_t::exited) {
                warn("validator '%s' crashed.", validate_program);
                return false;
            }
            else if (det.code == 3) {
                warn("validator '%s' failed internally (testlib fail, exitcode=3).", validate_program);
                return false;
            }
            else {
                warn("validator '%s' reported non-compliant data.", validate_program);
                return false;
            }
        }
        else {
            mesgd("validator '" SETC "\x1d" "%s" RESETC "' reported " SETC "\x1a" "ok" RESETC ".", validate_program);
        }
    }
    else if (validate_how == validate_how_t::FUNCTION) {
        testreader inr(in);
        if (!validate_function(inr)) {
            warn("validator function reported non-compliant data.");
            return false;
        }
        else {
            mesgd("validator function reported " SETC "\x1a" "ok" RESETC ".");
        }
    }
    if (std_how != std_how_t::NONE) {
        mesg(SETC "\x1b" "%s" RESETC " (std):", out);
        incindent();
        if (std_how == std_how_t::PROGRAM) {
            if (!eval(std_program, {}, in, out)) {
                auto det = last_eval_detail();
                if (det.tle) {
                    warn("std '%s' TLE.", std_program);
                    decindent();
                    return false;
                }
                else if (det.mle) {
                    warn("std '%s' MLE.", std_program);
                    decindent();
                    return false;
                }
                else if (det.type != eval_t::exited) {
                    warn("std '%s' crashed.", std_program);
                    decindent();
                    return false;
                }
                else {
                    warn("std '%s' exited abnormally.", std_program);
                    decindent();
                    return false;
                }
            }
            else {
                mesgd("std '" SETC "\x1d" "%s" RESETC "' exited " SETC "\x1a" "normally" RESETC ".", std_program);
            }
        }
        else if (std_how == std_how_t::FUNCTION) {
            testreader inr(in);
            testdata ind(out);
            std_function(inr, ind);
            mesgd("std function exited " SETC "\x1a" "normally" RESETC ".");
        }
        decindent();
        if (check_how == check_how_t::PROGRAM) {
            bool ok = checker_compatible
                ? eval(check_program, {in, out, out})
                : eval(check_program, {in, out});
            if (!ok) {
                auto det = last_eval_detail();
                if (det.tle) {
                    warn("checker '%s' TLE.", check_program);
                    return false;
                }
                else if (det.mle) {
                    warn("checker '%s' MLE.", check_program);
                    return false;
                }
                else if (det.type != eval_t::exited) {
                    warn("checker '%s' crashed.", check_program);
                    return false;
                }
                else if (det.code == 3) {
                    warn("checker '%s' failed internally (testlib fail, exitcode=3).", check_program);
                    return false;
                }
                else {
                    warn("checker '%s' reported wrong answer.", check_program);
                    return false;
                }
            }
            else {
                mesgd("checker '" SETC "\x1d" "%s" RESETC "' reported " SETC "\x1a" "ok" RESETC ".", check_program);
            }
        }
        else if (check_how == check_how_t::FUNCTION) {
            testreader inr(in);
            testreader outr(out);
            if (!check_function(inr, outr)) {
                warn("checker function reported wrong answer.");
                return false;
            }
            else {
                mesgd("checker function reported " SETC "\x1a" "ok" RESETC ".");
            }
        }
        for (const auto&[file, sol] : other_solutions) {
            bool ok = true;
            std::string fn = file(id);
            mesg(gen_format(SETC "\x1b" "%s" RESETC ":", fn.c_str()));
            incindent();
            std::visit([&in, &out, &ok, &fn](const auto& arg) {
                using T = std::decay_t<decltype(arg)>;
                if constexpr (std::is_same_v<T, std::string>) {
                    if (has_interactor) {
                        if (!eval_interactive(interaction_program, arg, {in, fn, out})) ok = false;
                    }
                    else {
                        if (!eval(arg, {}, in, fn)) ok = false;
                    }
                }
                else if constexpr (std::is_same_v<T, stdfunc_t>) {
                    if (has_interactor) {
                        warn("cannot use function solutions with interactor.");
                        ok = false;
                        return;
                    }
                    testreader inr(in);
                    testdata outd(fn);
                    arg(inr, outd);
                }
                else gen_unreachable();
            }, sol);
            if (!ok) {
                if (has_interactor && _eval_ok(last_eval_program_detail())) {
                    auto det = last_eval_interactor_detail();
                    if (det.tle) {
                        warn("interactor '%s' TLE.", interaction_program);
                        decindent();
                        return false;
                    }
                    else if (det.mle) {
                        warn("interactor '%s' MLE.", interaction_program);
                        decindent();
                        return false;
                    }
                    else if (det.type != eval_t::exited) {
                        warn("interactor '%s' crashed.", interaction_program);
                        decindent();
                        return false;
                    }
                    else if (det.code == 3) {
                        warn("interactor '%s' failed internally (testlib fail, exitcode=3).", interaction_program);
                        decindent();
                        return false;
                    }
                    else mesg("interactor '" SETC "\x1d" "%s" RESETC "' reported " SETC "\x1c" "wrong answer" RESETC ".", interaction_program);
                }
                else {
                    mesg("solution exited " SETC "\x1c" "abnormally" RESETC ".");
                }
                decindent();
                continue;
            }
            else if (has_interactor) {
                mesg("interactor '" SETC "\x1d" "%s" RESETC "' exited " SETC "\x1a" "normally" RESETC ".", interaction_program);
            }
            if (judge_how == judge_how_t::PROGRAM) {
                if (!eval(judge_program, {in, fn, out})) {
                    auto det = last_eval_detail();
                    if (det.tle) {
                        warn("judger '%s' TLE.", judge_program);
                        decindent();
                        return false;
                    }
                    else if (det.mle) {
                        warn("judger '%s' MLE.", judge_program);
                        decindent();
                        return false;
                    }
                    else if (det.type != eval_t::exited) {
                        warn("judger '%s' crashed.", judge_program);
                        decindent();
                        return false;
                    }
                    else if (det.code == 3) {
                        warn("judger '%s' failed internally (testlib fail, exitcode=3).", judge_program);
                        decindent();
                        return false;
                    }
                    else mesg("judger '" SETC "\x1d" "%s" RESETC "' reported " SETC "\x1c" "wrong answer" RESETC ".", judge_program);
                }
                else mesg("judger '" SETC "\x1d" "%s" RESETC "' reported " SETC "\x1a" "accepted" RESETC ".", judge_program);
            }
            else if (judge_how == judge_how_t::FUNCTION) {
                testreader inr(in);
                testreader outr(fn);
                testreader ansr(out);
                if (judge_function(inr, outr, ansr))  mesg("judger function reported " SETC "\x1a" "accepted" RESETC ".");
                else mesg("judger function reported " SETC "\x1c" "wrong answer" RESETC ".");
            }
            else {
                mesg("judger is not set but exited " SETC "\x1a" "normally" RESETC ".");
            }
            decindent();
        }
        if (other_solutions.empty() && judge_how != judge_how_t::NONE) {
            warn("no other solution(s), judger may be unused.");
        }
    }
    else {
        if (check_how != check_how_t::NONE) warn("std is specified as none, checker may be unused.");
        if (!other_solutions.empty()) warn("std is specified as none, other solution(s) may be unused.");
        if (judge_how != judge_how_t::NONE) warn("std is specified as none, judger may be unused.");
    }
    for (auto&[hf, h] : helpers) {
        auto argv = hf(id);
        bool ok = true;
        std::visit([&ok, &argv](const auto& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>) {
                if (!eval(arg, argv)) {
                    warn("run helper '%s' failed.", arg);
                    ok = false;
                    return;
                }
            }
            else if constexpr (std::is_same_v<T, helperfunc_t>) {
                arg(argv);
            }
            else gen_unreachable();
        }, h);
        if (!ok) return false;
    }
    return true;
}

inline std::map<std::string, gen_t> generators;

// add a generator
inline void add_gen(const std::string& name, gen_t gen) {
    if (generators.count(name)) err("add_gen: generator '%s' already exists.", name);
    generators.insert({name, gen});
}

inline const gen_t& get_gen(const std::string& name) {
    auto it = generators.find(name);
    if (it == generators.end()) err("get_gen no such generator '%s'.", name);
    return it->second;
}

// Generate a testdata and run the configured standard flow.
inline bool eval_with(testconfig& c, const std::string& in, const std::string& out, const gen_t& func, int id = 0) {
    testdata d(in);
    func(c, d);
    d.close();
    if (!has_workflow) err("eval_with: workflow is disabled. Use problem(name, workflow) to enable it, or use eachconfig/eval/etc. directly.");
    return workflow(in, out, id);
}


// Generate a testdata with auto selected generator and run the configured standard flow.
inline bool eval_with(testconfig& c, const std::string& in, const std::string& out, const std::string& name, int id = 0) {
    testdata d(in);
    get_gen(name)(c, d);
    d.close();
    if (!has_workflow) err("eval_with: workflow is disabled. Use problem(name, workflow) to enable it, or use eachconfig/eval/etc. directly.");
    return workflow(in, out, id);
}

inline void _nothing() {}
inline void _endproc() { std::abort(); }

// Generate all testdatas and answers with a configuration file
inline void each_eval_with(testconfig& c, std::function<std::string(int)> in, std::function<std::string(int)> out, std::function<void()> onerr = _nothing) {
    eachconfig(c, [&in, &out, &onerr](testconfig& c, int caseId) {
        std::string in_file = in(caseId), out_file = out(caseId), name;
        c.get(name);
        mesg(SETC "\x12" "generating #%d" RESETC " [in=" SETC "\x16" "%s" RESETC " out=" SETC "\x16" "%s" RESETC " gen=" SETC "\x16" "%s" RESETC "]", caseId, in_file, out_file, name);
        incindent();
        bool ok = eval_with(c, in_file, out_file, name, caseId);
        decindent();
        mesg("");
        if (!ok) onerr();
    });
}

// Generate all testdatas and answers with a configuration file and a generator
inline void each_eval_with(testconfig& c, std::function<std::string(int)> in, std::function<std::string(int)> out, const gen_t& gen, std::function<void()> onerr = _nothing) {
    eachconfig(c, [&in, &out, &gen, &onerr](testconfig& c, int caseId) {
        std::string in_file = in(caseId), out_file = out(caseId);
        mesg(SETC "\x12" "generating #%d" RESETC " [in=" SETC "\x16" "%s" RESETC " out=" SETC "\x16" "%s" RESETC "]", caseId, in_file, out_file);
        incindent();
        bool ok = eval_with(c, in_file, out_file, gen, caseId);
        decindent();
        mesg("");
        if (!ok) onerr();
    });
}

// Generate infinite testdatas and answers with a configuration file
inline void infinite_eval_with(testconfig& c, std::function<std::string(int)> in, std::function<std::string(int)> out, std::function<void()> onerr = _endproc) {
    eachconfig(c, [&in, &out, &onerr](testconfig& c, int caseId) {
        std::string in_file = in(caseId), out_file = out(caseId), name;
        c.get(name);
        mesg(SETC "\x12" "generating #%d" RESETC " [in=" SETC "\x16" "%s" RESETC " out=" SETC "\x16" "%s" RESETC " gen=" SETC "\x16" "%s" RESETC "]", caseId, in_file, out_file, name);
        incindent();
        bool ok = eval_with(c, in_file, out_file, name, caseId);
        decindent();
        mesg("");
        if (!ok) onerr();
    });
}

// Generate infinite testdatas and answers with a configuration file and a generator
inline void infinite_eval_with(testconfig& c, std::function<std::string(int)> in, std::function<std::string(int)> out, const gen_t& gen, std::function<void()> onerr = _endproc) {
    for (int caseId = 1;; caseId++) {
        std::string in_file = in(caseId), out_file = out(caseId);
        mesg(SETC "\x12" "generating #%d" RESETC " [in=" SETC "\x16" "%s" RESETC " out=" SETC "\x16" "%s" RESETC "]", caseId, in_file, out_file);
        incindent();
        bool ok = eval_with(c, in_file, out_file, gen, caseId);
        decindent();
        mesg("");
        if (!ok) onerr();
    };
}
