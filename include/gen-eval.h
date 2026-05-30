#pragma once

#include <vector>
#include <chrono>
#include <optional>
#include <climits>
#include <cctype>

#include "gen-base.h"
#include "gen-logger.h"

struct eval_t {
    i64 cputime = -1, walltime = -1, mem = -1;
    bool tle = false, mle = false;
    u32 code = -1;
    enum exit_t : u8 { exited, signal, ntstatus, unknown } type = unknown;
};

inline i64 _timelimit_ms = 10 * 1000;
inline i64 _memorylimit_kib = 2048 * 1024;

inline void timelimit(i64 ms) {
    if (ms < -1 || ms == 0) err("timelimit: time limit must be -1 or positive.");
    _timelimit_ms = ms;
}

// This is a post-run memory check, not a hard memory cap.
inline void memorylimit(i64 kib) {
    if (kib < -1 || kib == 0) err("memorylimit: memory limit must be -1 or positive.");
    _memorylimit_kib = kib;
}

inline i64 _kill_after_ms() {
    if (_timelimit_ms < 0) return -1;
    if (_timelimit_ms > LLONG_MAX - 500) return LLONG_MAX;
    return _timelimit_ms + 500;
}

inline std::vector<std::string> _build_eval_argv(const std::string& program, const std::vector<std::string>& args) {
    std::vector<std::string> full;
    full.reserve(args.size() + 1);
    full.push_back(program);
    full.insert(full.end(), args.begin(), args.end());
    return full;
}

inline std::vector<char*> _build_eval_cargv(std::vector<std::string>& argv_storage) {
    std::vector<char*> argv;
    argv.reserve(argv_storage.size() + 1);
    for (auto& arg : argv_storage) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    return argv;
}

inline eval_t _finalize_eval(eval_t ret) {
    ret.tle = _timelimit_ms >= 0 && ret.walltime > _timelimit_ms;
    ret.mle = _memorylimit_kib >= 0 && ret.mem > _memorylimit_kib;
    return ret;
}

inline bool _eval_ok(const eval_t& ret) {
    return ret.type == eval_t::exited && ret.code == 0 && !ret.tle && !ret.mle;
}

inline std::pair<eval_t, eval_t> _eval_interactive_detail;

inline std::pair<eval_t, eval_t> last_eval_interactive_details() { return _eval_interactive_detail; }

inline eval_t last_eval_interactor_detail() { return _eval_interactive_detail.first; }

inline eval_t last_eval_program_detail() { return _eval_interactive_detail.second; }

inline void _print_eval_detail(const eval_t& ret) {
    std::stringstream ss;
    if (ret.type == eval_t::exited) ss << "exitcode=" << ret.code;
    else if (ret.type == eval_t::signal) ss << "signal=" << ret.code;
    else if (ret.type == eval_t::ntstatus) ss << "ntstatus=" << std::hex << ret.code << std::dec;
    else ss << "unknown";
    ss << " ctime=" << ret.cputime << "ms";
    ss << " wtime=" << ret.walltime << "ms";
    if (ret.tle) ss << " (TLE)";
    ss << " rss=" << ret.mem << "K";
    if (ret.mle) ss << " (MLE)";
    mesg(ss.str());
}

#ifdef GEN_WINDOWS

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

inline std::string _quote_win_arg(const std::string& arg) {
    bool need_quote = arg.empty();
    for (char ch : arg) {
        if (std::isspace(static_cast<unsigned char>(ch)) || ch == '"') {
            need_quote = true;
            break;
        }
    }
    if (!need_quote) return arg;
    std::string quoted = "\"";
    size_t backslashes = 0;
    for (char ch : arg) {
        if (ch == '\\') {
            ++backslashes;
        }
        else if (ch == '"') {
            quoted.append(backslashes * 2 + 1, '\\');
            quoted.push_back('"');
            backslashes = 0;
        }
        else {
            quoted.append(backslashes, '\\');
            backslashes = 0;
            quoted.push_back(ch);
        }
    }
    quoted.append(backslashes * 2, '\\');
    quoted.push_back('"');
    return quoted;
}

inline uint64_t compress_time(const FILETIME& ft) {
    ULARGE_INTEGER x {};
    x.LowPart = ft.dwLowDateTime;
    x.HighPart = ft.dwHighDateTime;
    return x.QuadPart;
}

inline eval_t eval_impl(const std::string& program, std::vector<std::string> args = {}, std::optional<std::string> in = std::nullopt, std::optional<std::string> out = std::nullopt) {
    auto argv = _build_eval_argv(program, args);
    SECURITY_ATTRIBUTES sa {};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = nullptr;
    HANDLE hIn = INVALID_HANDLE_VALUE;
    HANDLE hOut = INVALID_HANDLE_VALUE;
    if (in) {
        hIn = CreateFileA(in->c_str(), GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hIn == INVALID_HANDLE_VALUE) err("eval(windows): CreateFile(in) failed.");
    }
    if (out) {
        hOut = CreateFileA(out->c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hOut == INVALID_HANDLE_VALUE) {
            if (hIn != INVALID_HANDLE_VALUE) CloseHandle(hIn);
            err("eval(windows): CreateFile(out) failed.");
        }
    }
    std::string cmdline;
    for (size_t i = 0; i < argv.size(); i++) {
        if (i) cmdline.push_back(' ');
        cmdline += _quote_win_arg(argv[i]);
    }
    STARTUPINFOA si {};
    si.cb = sizeof(si);
    if (in || out) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = in ? hIn : GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = out ? hOut : GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }
    PROCESS_INFORMATION pi {};
    BOOL ok = CreateProcessA(nullptr, cmdline.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi);
    if (hIn != INVALID_HANDLE_VALUE) CloseHandle(hIn);
    if (hOut != INVALID_HANDLE_VALUE) CloseHandle(hOut);
    if (!ok) err("eval(windows): CreateProcess failed.");
    auto start = std::chrono::steady_clock::now();
    i64 kill_after_ms = _kill_after_ms();
    DWORD wait_timeout = INFINITE;
    if (kill_after_ms >= 0) {
        wait_timeout = kill_after_ms >= static_cast<i64>(INFINITE) ? INFINITE - 1 : static_cast<DWORD>(kill_after_ms);
    }
    DWORD wait_res = WaitForSingleObject(pi.hProcess, wait_timeout);
    if (wait_res == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 0xDEAD);
        WaitForSingleObject(pi.hProcess, INFINITE);
    }
    else if (wait_res == WAIT_FAILED) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        err("eval(windows): WaitForSingleObject failed.");
    }
    auto end = std::chrono::steady_clock::now();
    eval_t res;
    DWORD status = 0;
    if (GetExitCodeProcess(pi.hProcess, &status)) {
        if (status >= 0xC0000000L && status < 0xE0000000L) res.type = eval_t::ntstatus;
        else res.type = eval_t::exited;
        res.code = static_cast<u32>(status);
    }
    FILETIME create_time, exit_time, kernel_time, user_time;
    if (GetProcessTimes(pi.hProcess, &create_time, &exit_time, &kernel_time, &user_time)) {
        u64 user = compress_time(user_time), kernel = compress_time(kernel_time);
        res.cputime = static_cast<long long>((user + kernel) / 10000);
        (void) create_time;
        (void) exit_time;
    }
    res.walltime = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    PROCESS_MEMORY_COUNTERS pmc {};
    if (GetProcessMemoryInfo(pi.hProcess, &pmc, sizeof(pmc))) {
        res.mem = static_cast<long long>(pmc.PeakWorkingSetSize / 1024);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return res;
}

inline std::pair<eval_t, eval_t> eval_interactive_impl(const std::string& interactor, const std::string& program, std::vector<std::string> args = {}) {
    auto interactor_argv_storage = _build_eval_argv(interactor, args);
    auto program_argv_storage = _build_eval_argv(program, std::vector<std::string>{});

    std::string interactor_cmdline;
    for (size_t i = 0; i < interactor_argv_storage.size(); i++) {
        if (i) interactor_cmdline.push_back(' ');
        interactor_cmdline += _quote_win_arg(interactor_argv_storage[i]);
    }
    std::string program_cmdline;
    for (size_t i = 0; i < program_argv_storage.size(); i++) {
        if (i) program_cmdline.push_back(' ');
        program_cmdline += _quote_win_arg(program_argv_storage[i]);
    }

    SECURITY_ATTRIBUTES sa {};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = nullptr;

    HANDLE interactor_to_program_read = INVALID_HANDLE_VALUE;
    HANDLE interactor_to_program_write = INVALID_HANDLE_VALUE;
    HANDLE program_to_interactor_read = INVALID_HANDLE_VALUE;
    HANDLE program_to_interactor_write = INVALID_HANDLE_VALUE;
    PROCESS_INFORMATION interactor_pi {};
    bool interactor_started = false;

    auto cleanup_spawn_resources = [&]() {
        if (interactor_started) {
            TerminateProcess(interactor_pi.hProcess, 0xDEAD);
            WaitForSingleObject(interactor_pi.hProcess, INFINITE);
            CloseHandle(interactor_pi.hThread);
            CloseHandle(interactor_pi.hProcess);
            interactor_started = false;
        }
        if (interactor_to_program_read != INVALID_HANDLE_VALUE) {
            CloseHandle(interactor_to_program_read);
            interactor_to_program_read = INVALID_HANDLE_VALUE;
        }
        if (interactor_to_program_write != INVALID_HANDLE_VALUE) {
            CloseHandle(interactor_to_program_write);
            interactor_to_program_write = INVALID_HANDLE_VALUE;
        }
        if (program_to_interactor_read != INVALID_HANDLE_VALUE) {
            CloseHandle(program_to_interactor_read);
            program_to_interactor_read = INVALID_HANDLE_VALUE;
        }
        if (program_to_interactor_write != INVALID_HANDLE_VALUE) {
            CloseHandle(program_to_interactor_write);
            program_to_interactor_write = INVALID_HANDLE_VALUE;
        }
    };

    if (!CreatePipe(&interactor_to_program_read, &interactor_to_program_write, &sa, 0)) {
        err("eval_interactive(windows): CreatePipe failed.");
    }
    if (!CreatePipe(&program_to_interactor_read, &program_to_interactor_write, &sa, 0)) {
        CloseHandle(interactor_to_program_read);
        CloseHandle(interactor_to_program_write);
        err("eval_interactive(windows): CreatePipe failed.");
    }

    auto set_inherit = [](HANDLE handle, bool inherit) -> bool {
        if (!SetHandleInformation(handle, HANDLE_FLAG_INHERIT, inherit ? HANDLE_FLAG_INHERIT : 0)) {
            return false;
        }
        return true;
    };

    STARTUPINFOA interactor_si {};
    interactor_si.cb = sizeof(interactor_si);
    interactor_si.dwFlags = STARTF_USESTDHANDLES;
    interactor_si.hStdInput = program_to_interactor_read;
    interactor_si.hStdOutput = interactor_to_program_write;
    interactor_si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    STARTUPINFOA program_si {};
    program_si.cb = sizeof(program_si);
    program_si.dwFlags = STARTF_USESTDHANDLES;
    program_si.hStdInput = interactor_to_program_read;
    program_si.hStdOutput = program_to_interactor_write;
    program_si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (!set_inherit(program_to_interactor_read, true) ||
        !set_inherit(interactor_to_program_write, true) ||
        !set_inherit(interactor_to_program_read, false) ||
        !set_inherit(program_to_interactor_write, false)) {
        cleanup_spawn_resources();
        err("eval_interactive(windows): SetHandleInformation failed.");
    }

    BOOL ok = CreateProcessA(nullptr, interactor_cmdline.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &interactor_si, &interactor_pi);
    if (!ok) {
        cleanup_spawn_resources();
        err("eval_interactive(windows): CreateProcess(interactor) failed.");
    }
    interactor_started = true;

    if (!set_inherit(program_to_interactor_read, false) ||
        !set_inherit(interactor_to_program_write, false) ||
        !set_inherit(interactor_to_program_read, true) ||
        !set_inherit(program_to_interactor_write, true)) {
        cleanup_spawn_resources();
        err("eval_interactive(windows): SetHandleInformation failed.");
    }

    PROCESS_INFORMATION program_pi {};
    ok = CreateProcessA(nullptr, program_cmdline.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &program_si, &program_pi);
    if (!ok) {
        cleanup_spawn_resources();
        err("eval_interactive(windows): CreateProcess(program) failed.");
    }

    interactor_started = false;
    CloseHandle(interactor_to_program_read);
    CloseHandle(interactor_to_program_write);
    CloseHandle(program_to_interactor_read);
    CloseHandle(program_to_interactor_write);

    struct proc_state {
        PROCESS_INFORMATION pi {};
        eval_t result {};
        bool done = false;
        std::chrono::steady_clock::time_point finish;
    } interactor_state, program_state;
    interactor_state.pi = interactor_pi;
    program_state.pi = program_pi;

    auto start = std::chrono::steady_clock::now();
    i64 kill_after_ms = _kill_after_ms();

    auto finalize = [&](proc_state& state) {
        DWORD status = 0;
        if (GetExitCodeProcess(state.pi.hProcess, &status)) {
            if (status >= 0xC0000000L && status < 0xE0000000L) state.result.type = eval_t::ntstatus;
            else state.result.type = eval_t::exited;
            state.result.code = static_cast<u32>(status);
        }
        FILETIME create_time, exit_time, kernel_time, user_time;
        if (GetProcessTimes(state.pi.hProcess, &create_time, &exit_time, &kernel_time, &user_time)) {
            u64 user = compress_time(user_time), kernel = compress_time(kernel_time);
            state.result.cputime = static_cast<long long>((user + kernel) / 10000);
            (void) create_time;
            (void) exit_time;
        }
        PROCESS_MEMORY_COUNTERS pmc {};
        if (GetProcessMemoryInfo(state.pi.hProcess, &pmc, sizeof(pmc))) {
            state.result.mem = static_cast<long long>(pmc.PeakWorkingSetSize / 1024);
        }
        state.result.walltime = std::chrono::duration_cast<std::chrono::milliseconds>(state.finish - start).count();
        state.result = _finalize_eval(state.result);
        CloseHandle(state.pi.hThread);
        CloseHandle(state.pi.hProcess);
        state.pi.hThread = INVALID_HANDLE_VALUE;
        state.pi.hProcess = INVALID_HANDLE_VALUE;
        state.done = true;
    };

    bool timeout_killed = false;
    while (!interactor_state.done || !program_state.done) {
        auto now = std::chrono::steady_clock::now();
        i64 elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
        if (!timeout_killed && kill_after_ms >= 0 && elapsed >= kill_after_ms) {
            if (!interactor_state.done) TerminateProcess(interactor_state.pi.hProcess, 0xDEAD);
            if (!program_state.done) TerminateProcess(program_state.pi.hProcess, 0xDEAD);
            timeout_killed = true;
        }

        DWORD wait_timeout = 1;
        if (kill_after_ms >= 0) {
            i64 remaining = kill_after_ms - elapsed;
            if (remaining < 0) remaining = 0;
            if (remaining < static_cast<i64>(wait_timeout)) wait_timeout = static_cast<DWORD>(remaining);
        }
        HANDLE handles[2];
        DWORD handle_count = 0;
        if (!interactor_state.done) handles[handle_count++] = interactor_state.pi.hProcess;
        if (!program_state.done) handles[handle_count++] = program_state.pi.hProcess;
        if (handle_count == 0) break;
        DWORD wait_res = WaitForMultipleObjects(handle_count, handles, FALSE, wait_timeout);
        if (wait_res == WAIT_FAILED) {
            if (interactor_state.pi.hThread != INVALID_HANDLE_VALUE) CloseHandle(interactor_state.pi.hThread);
            if (interactor_state.pi.hProcess != INVALID_HANDLE_VALUE) CloseHandle(interactor_state.pi.hProcess);
            if (program_state.pi.hThread != INVALID_HANDLE_VALUE) CloseHandle(program_state.pi.hThread);
            if (program_state.pi.hProcess != INVALID_HANDLE_VALUE) CloseHandle(program_state.pi.hProcess);
            err("eval_interactive(windows): WaitForMultipleObjects failed.");
        }

        if (!interactor_state.done && WaitForSingleObject(interactor_state.pi.hProcess, 0) == WAIT_OBJECT_0) {
            interactor_state.finish = std::chrono::steady_clock::now();
            finalize(interactor_state);
        }
        if (!program_state.done && WaitForSingleObject(program_state.pi.hProcess, 0) == WAIT_OBJECT_0) {
            program_state.finish = std::chrono::steady_clock::now();
            finalize(program_state);
        }
    }

    return {interactor_state.result, program_state.result};
}

#else // Unix-like systems (posix_spawn)

#include <sys/types.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>
#include <cerrno>
#include <chrono>
extern char** environ;

inline eval_t eval_impl(const std::string& program, std::vector<std::string> args = {}, std::optional<std::string> in = std::nullopt, std::optional<std::string> out = std::nullopt) {
    auto argv_storage = _build_eval_argv(program, args);
    auto argv = _build_eval_cargv(argv_storage);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_t* fap = nullptr;
    if (in || out) {
        if (posix_spawn_file_actions_init(&fa) != 0) err("eval(unix): posix_spawn_file_actions_init failed.");
        fap = &fa;
        int rc = 0;
        if (in) {
            rc = posix_spawn_file_actions_addopen(&fa, STDIN_FILENO, in->c_str(), O_RDONLY, 0);
            if (rc != 0) {
                posix_spawn_file_actions_destroy(&fa);
                err("eval(unix): redirect stdin failed.");
            }
        }
        if (out) {
            rc = posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, out->c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (rc != 0) {
                posix_spawn_file_actions_destroy(&fa);
                err("eval(unix): redirect stdout failed.");
            }
        }
    }
    pid_t pid = -1;
    auto start = std::chrono::steady_clock::now();
    int rc = posix_spawn(&pid, program.c_str(), fap, nullptr, argv.data(), environ);
    if (fap) posix_spawn_file_actions_destroy(fap);
    if (rc != 0) {
        errno = rc;
        err("eval(unix): posix_spawn failed.");
    }
    int status = 0;
    rusage usage {};
    i64 kill_after_ms = _kill_after_ms();
    bool timeout_killed = false;
    while (true) {
        pid_t waited = wait4(pid, &status, WNOHANG, &usage);
        if (waited == pid) break;
        if (waited < 0) {
            if (errno == EINTR) continue;
            err("eval(unix): wait4 failed.");
        }
        i64 elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        if (!timeout_killed && kill_after_ms >= 0 && elapsed >= kill_after_ms) {
            kill(pid, SIGKILL);
            timeout_killed = true;
            continue;
        }
        usleep(1000);
    }
    auto end = std::chrono::steady_clock::now();
    eval_t res;
    res.cputime = (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000 + (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1000;
    res.walltime = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
#ifdef __APPLE__
    res.mem = usage.ru_maxrss / 1024;
#else
    res.mem = usage.ru_maxrss;
#endif
    if (WIFEXITED(status)) {
        res.type = eval_t::exited;
        res.code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status)) {
        res.type = eval_t::signal;
        res.code = WTERMSIG(status);
    }
    return res;
}

inline std::pair<eval_t, eval_t> eval_interactive_impl(const std::string& interactor, const std::string& program, std::vector<std::string> args = {}) {
    int interactor_to_program[2] {-1, -1};
    int program_to_interactor[2] {-1, -1};
    if (pipe(interactor_to_program) != 0) err("eval_interactive(unix): pipe failed.");
    if (pipe(program_to_interactor) != 0) {
        close(interactor_to_program[0]);
        close(interactor_to_program[1]);
        err("eval_interactive(unix): pipe failed.");
    }

    pid_t cleanup_pid = -1;

    auto close_pipes = [&]() {
        if (interactor_to_program[0] >= 0) close(interactor_to_program[0]);
        if (interactor_to_program[1] >= 0) close(interactor_to_program[1]);
        if (program_to_interactor[0] >= 0) close(program_to_interactor[0]);
        if (program_to_interactor[1] >= 0) close(program_to_interactor[1]);
        interactor_to_program[0] = interactor_to_program[1] = -1;
        program_to_interactor[0] = program_to_interactor[1] = -1;
    };

    auto cleanup_on_spawn_failure = [&]() {
        close_pipes();
        if (cleanup_pid > 0) {
            kill(cleanup_pid, SIGKILL);
            while (waitpid(cleanup_pid, nullptr, 0) < 0 && errno == EINTR) {}
            cleanup_pid = -1;
        }
    };

    auto spawn_child = [&](const std::string& exe, std::vector<std::string> extra_args, int fd_stdin, int fd_stdout) {
        auto argv_storage = _build_eval_argv(exe, extra_args);
        auto argv = _build_eval_cargv(argv_storage);
        posix_spawn_file_actions_t fa;
        if (posix_spawn_file_actions_init(&fa) != 0) {
            cleanup_on_spawn_failure();
            err("eval_interactive(unix): posix_spawn_file_actions_init failed.");
        }
        if (posix_spawn_file_actions_adddup2(&fa, fd_stdin, STDIN_FILENO) != 0 ||
            posix_spawn_file_actions_adddup2(&fa, fd_stdout, STDOUT_FILENO) != 0 ||
            posix_spawn_file_actions_addclose(&fa, interactor_to_program[0]) != 0 ||
            posix_spawn_file_actions_addclose(&fa, interactor_to_program[1]) != 0 ||
            posix_spawn_file_actions_addclose(&fa, program_to_interactor[0]) != 0 ||
            posix_spawn_file_actions_addclose(&fa, program_to_interactor[1]) != 0) {
            posix_spawn_file_actions_destroy(&fa);
            cleanup_on_spawn_failure();
            err("eval_interactive(unix): posix_spawn_file_actions_add* failed.");
        }
        pid_t pid = -1;
        int rc = posix_spawn(&pid, exe.c_str(), &fa, nullptr, argv.data(), environ);
        posix_spawn_file_actions_destroy(&fa);
        if (rc != 0) {
            cleanup_on_spawn_failure();
            errno = rc;
            err("eval_interactive(unix): posix_spawn failed.");
        }
        return pid;
    };

    pid_t interactor_pid = spawn_child(interactor, args, program_to_interactor[0], interactor_to_program[1]);
    cleanup_pid = interactor_pid;
    pid_t program_pid = spawn_child(program, std::vector<std::string>{}, interactor_to_program[0], program_to_interactor[1]);
    cleanup_pid = -1;
    close_pipes();

    struct proc_state {
        pid_t pid = -1;
        int status = 0;
        rusage usage {};
        bool done = false;
        std::chrono::steady_clock::time_point finish {};
        eval_t result {};
    } interactor_state {interactor_pid}, program_state {program_pid};

    auto start = std::chrono::steady_clock::now();
    i64 kill_after_ms = _kill_after_ms();
    bool timeout_killed = false;

    auto collect = [&](proc_state& state) {
        if (state.done) return;
        pid_t waited = wait4(state.pid, &state.status, WNOHANG, &state.usage);
        if (waited == state.pid) {
            state.finish = std::chrono::steady_clock::now();
            state.result.walltime = std::chrono::duration_cast<std::chrono::milliseconds>(state.finish - start).count();
            state.result.cputime = (state.usage.ru_utime.tv_sec + state.usage.ru_stime.tv_sec) * 1000 + (state.usage.ru_utime.tv_usec + state.usage.ru_stime.tv_usec) / 1000;
#ifdef __APPLE__
            state.result.mem = state.usage.ru_maxrss / 1024;
#else
            state.result.mem = state.usage.ru_maxrss;
#endif
            if (WIFEXITED(state.status)) {
                state.result.type = eval_t::exited;
                state.result.code = WEXITSTATUS(state.status);
            }
            else if (WIFSIGNALED(state.status)) {
                state.result.type = eval_t::signal;
                state.result.code = WTERMSIG(state.status);
            }
            state.result = _finalize_eval(state.result);
            state.done = true;
        }
        else if (waited < 0) {
            if (errno == EINTR) return;
            err("eval_interactive(unix): wait4 failed.");
        }
    };

    while (!interactor_state.done || !program_state.done) {
        i64 elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        if (!timeout_killed && kill_after_ms >= 0 && elapsed >= kill_after_ms) {
            if (!interactor_state.done) kill(interactor_state.pid, SIGKILL);
            if (!program_state.done) kill(program_state.pid, SIGKILL);
            timeout_killed = true;
        }

        collect(interactor_state);
        collect(program_state);
        if (interactor_state.done && program_state.done) break;
        usleep(1000);
    }

    return {interactor_state.result, program_state.result};
}

#endif

inline eval_t _eval_detail;

// Get details of the last evaluation (time, peak memory, exit reason, return value or signal)
inline eval_t last_eval_detail() { return _eval_detail; }

// Evaluate the standard program using the given input and output files.
inline bool eval(const std::string& program, std::vector<std::string> args = {}, std::optional<std::string> in = std::nullopt, std::optional<std::string> out = std::nullopt) {
    eval_t ret = eval_impl(program, std::move(args), std::move(in), std::move(out));
    ret = _finalize_eval(ret);
    _eval_detail = ret;
    mesg("eval '" SETC "\x1d" "%s" RESETC "':", program);
    incindent();
    _print_eval_detail(ret);
    decindent();
    return _eval_ok(ret);
}

inline bool eval(const std::string& in, const std::string& out, const std::string& program) {
    return eval(program, {}, std::optional<std::string>(in), std::optional<std::string>(out));
}

inline bool eval_interactive(const std::string& interactor, const std::string& program, std::vector<std::string> args = {}) {
    auto [interactor_ret, program_ret] = eval_interactive_impl(interactor, program, std::move(args));
    program_ret = _finalize_eval(program_ret);
    interactor_ret = _finalize_eval(interactor_ret);
    _eval_interactive_detail = {interactor_ret, program_ret};
    mesg("eval interactive ('" SETC "\x1d" "%s" RESETC "', '" SETC "\x1d" "%s" RESETC "'):", interactor, program);
    incindent();
    _print_eval_detail(interactor_ret);
    _print_eval_detail(program_ret);
    decindent();
    return _eval_ok(interactor_ret) && _eval_ok(program_ret);
}