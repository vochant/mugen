#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <sstream>
#include <type_traits>
#include <cstdlib>
#include <stack>
#include <cstdio>

#include "gen-base.h"

#ifdef GEN_WINDOWS
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace detail {
    inline const char* fmt_arg(const std::string& s) {
        return s.c_str();
    }

    inline const char* fmt_arg(const char* s) {
        return s;
    }

    inline const char* fmt_arg(char* s) {
        return s;
    }

    template<typename T>
    inline T fmt_arg(T x) {
        return x;
    }
}

template<typename... Args>
std::string gen_format(const std::string& format, Args&&... args) {
    int size_signed = std::snprintf(nullptr, 0, format.c_str(), detail::fmt_arg(std::forward<Args>(args))...);
    if (size_signed <= 0) return ""; 
    size_t size = static_cast<size_t>(size_signed);
    std::string result;
    result.resize(size + 1);
    std::snprintf(&result[0], size + 1, format.c_str(), detail::fmt_arg(std::forward<Args>(args))...);
    result.pop_back();
    return result;
}

enum loggerconf_t {
    LOG_STDERR, LOG_FILE, LOG_COLOR, LOG_INDENT, LOG_QUIET, LOG_LESS, LOG_WIN32
};

namespace detail {
    using termcolor = u8;
    inline std::stack<termcolor> colorstack;

    namespace logger_components {
        inline bool has_stderr = true, has_file = false, use_color = true;
        inline bool log_quiet = false, log_less = false;
        inline std::ofstream logfile;
        inline std::string indention = "  ";

        inline size_t indent_level = 0;

    #ifdef GEN_WINDOWS
        inline bool use_win32 = false;
    #endif
    }

    [[noreturn]]
    inline void err_simple(const std::string& msg) {
        std::cerr << "(error) " << msg << '\n';
        std::exit(1);
    }

    inline void set_color(termcolor color) {
    #ifdef GEN_WINDOWS
        if (logger_components::use_win32) {
            HANDLE hConsole = GetStdHandle(STD_ERROR_HANDLE);
            if (color == 16) color = 7;
            SetConsoleTextAttribute(hConsole, color);
            return;
        }
    #endif
        if (color == 16) std::cerr << "\x1b[0m";
        else std::cerr << "\x1b[0;" << ((color & 8) ? 9 : 3) << ((color & 4) >> 2 | (color & 2) | (color & 1) << 2) << 'm';
    }

    inline void push_color(termcolor color) {
        colorstack.push(color);
    }

    inline void pop_color() {
        if (colorstack.empty()) err_simple("detail::pop_color: colorstack is already empty.");
        else colorstack.pop();
    }

    inline void reset_color() {
        set_color(colorstack.empty() ? 16 : colorstack.top());
    }

    inline std::string flat(const std::string& msg) {
        std::stringstream ss;
        for (size_t i = 0; i < msg.size(); i++) {
            if (msg[i] == '\x02' || msg[i] == '\x03') {
                i++;
                continue;
            }
            if (msg[i] == '\x01' || msg[i] == '\x04') continue;
            ss << msg[i];
        }
        return ss.str();
    }

    inline void eprint(const std::string& msg) {
        if (!logger_components::use_color) {
            std::cerr << flat(msg);
            return;
        }
        size_t last_index = 0;
        auto flush = [&](size_t index) {
            if (last_index < index) {
                std::cerr << msg.substr(last_index, index - last_index);
            }
        };
        // msg[msg.size()] is safe because std::string is terminated by '\x00' since C++11.
        for (size_t i = 0; i < msg.size(); i++) {
            if (msg[i] == '\x01') {
                flush(i);
                reset_color();
                last_index = i + 1;
            }
            else if (msg[i] == '\x02') {
                flush(i++);
                termcolor color = msg[i];
                color &= 15;
                set_color(color);
                last_index = i + 1;
            }
            else if (msg[i] == '\x03') {
                flush(i++);
                termcolor color = msg[i];
                color &= 15;
                push_color(color);
                set_color(color);
                last_index = i + 1;
            }
            else if (msg[i] == '\x04') {
                flush(i);
                pop_color();
                reset_color();
                last_index = i + 1;
            }
        }
        flush(msg.size());
    }

    // LF only, does not support CR, CRLF, VT, NEL, etc.
    inline std::string indent(const std::string& msg) {
        using namespace logger_components;
        std::string indent_string;
        indent_string.reserve(indention.size() * indent_level);
        for (size_t i = 0; i < indent_level; i++) {
            indent_string += indention;
        }
        std::stringstream ss;
        ss << indent_string;
        size_t last_index = 0;
        for (size_t i = 0; i < msg.size(); i++) {
            if (msg[i] == '\n') {
                ss << msg.substr(last_index, i - last_index);
                ss << '\n' << indent_string;
                last_index = i + 1;
            }
        }
        ss << msg.substr(last_index, msg.size() - last_index);
        ss << '\n';
        return ss.str();
    }

    inline void write(std::string msg) {
        if (logger_components::log_quiet) return;
        msg = indent(msg);
        if (logger_components::has_file) logger_components::logfile << flat(msg);
        if (logger_components::has_stderr) eprint(msg);
    }
}

template<typename T>
inline void logger_config(loggerconf_t type, const T& value) {
    using namespace detail::logger_components;
    using detail::err_simple;
    if (type == LOG_STDERR) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            has_stderr = value;
        }
        else err_simple("logger_config[STDERR]: must be called with a bool.");
    }
    else if (type == LOG_FILE) {
        if constexpr (std::is_same_v<std::decay_t<T>, _none_t>) {
            has_file = false;
            if (logfile.is_open()) logfile.close();
        }
        else if constexpr (std::is_convertible_v<T, std::string>) {
            if (logfile.is_open()) logfile.close();
            logfile.open(value);
            if (logfile.is_open()) has_file = true;
            else err_simple("logger_config[FILE]: failed to open file.");
        }
        else if constexpr (std::is_convertible_v<T, std::filesystem::path>) {
            if (logfile.is_open()) logfile.close();
            logfile.open(value);
            if (logfile.is_open()) has_file = true;
            else err_simple("logger_config[FILE]: failed to open file.");
        }
        else err_simple("logger_config[FILE]: must be called with a string, a path or _none.");
    }
    else if (type == LOG_COLOR) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            use_color = value;
        }
        else err_simple("logger_config[COLOR]: must be called with a bool.");
    }
    else if (type == LOG_INDENT) {
        if constexpr (std::is_convertible_v<T, std::string>) {
            indention = value;
        }
        else err_simple("logger_config[TAB]: must be called with a string.");
    }
    else if (type == LOG_QUIET) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            log_quiet = value;
        }
        else err_simple("logger_config[QUIET]: must be called with a bool.");
    }
    else if (type == LOG_LESS) {
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            log_less = value;
        }
        else err_simple("logger_config[LESS]: must be called with a bool.");
    }
    else if (type == LOG_WIN32) {
    #ifdef GEN_WINDOWS
        if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
            use_win32 = value;
        }
        else err_simple("logger_config[WIN32]: must be called with a bool.");
    #else
        err_simple("logger_config[WIN32]: only available on Windows.");
    #endif
    }
}

#define RESETC  "\x01"
#define SETC    "\x02"
#define PUSHC   "\x03"
#define POPC    "\x04"

// print a debug message
template<typename... Args>
inline void mesgd(const std::string& msg, const Args&... args) {
    if (detail::logger_components::log_less) return;
    detail::write(gen_format(msg, args...));
}

// print a message
template<typename... Args>
inline void mesg(const std::string& msg, const Args&... args) {
    detail::write(gen_format(msg, args...));
}

// print a warning message
template<typename... Args>
inline void warn(const std::string& msg, const Args&... args) {
    detail::write(gen_format(PUSHC "\x1e" "(warn) " + msg + POPC, args...));
}

// print an error message and exit
template<typename... Args>
[[noreturn]] inline void err(const std::string& msg, const Args&... args) {
    detail::write(gen_format(PUSHC "\x1c" "(error) " + msg + POPC, args...));
    std::exit(1);
}

inline void incindent() {
    detail::logger_components::indent_level++;
}

inline void decindent() {
    if (detail::logger_components::indent_level == 0) {
        detail::err_simple("decindent: underflow.");
    }
    detail::logger_components::indent_level--;
}