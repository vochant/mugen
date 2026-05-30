#pragma once

#include "gen-base.h"
#include "gen-options.h"

#include <fstream>
#include <iomanip>
#include <vector>
#include <utility>
#include <tuple>

// A tag indicating that the default config name will be used.
constexpr inline  struct _config_t { inline explicit _config_t() = default; } _config {};
// Line break
constexpr inline struct _line_t { inline explicit _line_t() = default; } _line {};

template<typename T, typename Enable = void>
struct testdata_put;

template<typename T, typename Enable = void>
struct testreader_get;

template<typename T, typename Enable = void>
struct testconfig_get;

namespace detail {
    template<typename T, typename = void>
    struct has_ostream_operator : std::false_type {};

    template<typename T>
    struct has_ostream_operator<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<T>())>> 
        : std::true_type {};

    template<typename T>
    inline constexpr bool has_ostream_operator_v = has_ostream_operator<T>::value;
}

// A testdata writer class suitable for most situations.
class testdata {
private:
    std::string filename;
    std::fstream fs;
    bool newline, islf;
    inline void _init() {
        newline = true;
        islf = true;
        fs.open(filename, std::ios::out | std::ios::binary);
        if (!fs.is_open()) err("data.init: cannot open file \"" + filename + "\".");
    }

public:
    inline testdata(const std::string& name) : filename(name) { _init(); }
    inline ~testdata() { if (fs.is_open()) fs.close(); }
    inline testdata& crlf(bool _crlf = true) { return islf = !_crlf, *this; }
    inline testdata& lf(bool _lf = true) { return islf = _lf, *this; }
    inline testdata& space() { return newline ? (newline = false) : (fs << ' ', false), *this; }
    template<typename T> inline testdata& put(T value) {
        if constexpr (detail::has_ostream_operator_v<T>) space(), fs << value;
        else testdata_put<T>::put(*this, value);
        return *this;
    }
    template<typename T> inline testdata& put(const std::vector<T>& vec);
    template<typename... T> inline testdata& put(const std::tuple<T...>& t);
    template<typename Ta, typename Tb> inline testdata& put(const std::pair<Ta, Tb>& p);
    template<typename T> inline testdata& attr(const T& value) { return fs << value, *this; }
    template<typename... T> inline testdata& put(const T&... args) { return (put(args), ...); }
    template<typename... T> inline testdata& attr(const T&... args) { return (attr(args), ...); }
    inline testdata& prec(int n) { return attr(std::fixed, std::setprecision(n)); }
    inline testdata& line() { return fs << ("\r\n" + islf), newline = true, *this; }
    template<typename... T> inline testdata& line(const T&... args) { return put(args...), line(); }
    inline const std::string& name() const { return filename; }
    inline std::fstream& raw() { return fs; }
    inline void close() { fs.close(); }
};

template<>
inline testdata& testdata::put<_line_t>(_line_t) {
    return fs << ("\r\n" + islf), newline = true, *this;
}

#ifndef GEN_NO_INT128

template<>
inline testdata& testdata::put<i128>(i128 value) {
    space();
    if (value == 0) return fs << '0', *this;
    static char stk[48];
    int pos = 0;
    u128 uvalue = value < 0 ? (fs << '-', u128(-(value + 1)) + 1) : value;
    while (uvalue != 0) stk[pos++] = '0' | (uvalue % 10), uvalue /= 10;
    while (pos) fs << stk[--pos];
    return *this;
}

template<>
inline testdata& testdata::put<u128>(u128 value) {
    space();
    if (value == 0) return fs << '0', *this;
    static char stk[48];
    int pos = 0;
    while (value != 0) stk[pos++] = '0' | (value % 10), value /= 10;
    while (pos) fs << stk[--pos];
    return *this;
}

#endif

template<typename T>
inline testdata& testdata::put(const std::vector<T>& vec) {
    for (const auto& e : vec) put(e);
    return *this;
}

template<typename... T>
inline testdata& testdata::put(const std::tuple<T...>& t) {
    std::apply([this](auto&&... args) { (this->put(args), ...); }, t);
    line();
    return *this;
}

template<typename Ta, typename Tb>
inline testdata& testdata::put(const std::pair<Ta, Tb>& p) {
    return put(p.first, p.second, _line);
}

class testreader {
protected:
    std::string filename;
    std::fstream fs;
    inline void _init() {
        fs.open(filename, std::ios::in);
        if (!fs.good()) err("testreader.init: cannot open file \"" + filename + "\".");
    }

public:
    inline testreader(const std::string& name) : filename(name) { _init(); }
    template<typename T> inline testreader& get(T& value) { return fs >> value, *this; }
    template<typename... T> inline testreader& get(T&... value) { return (get(value), ...); }
    inline bool eof() const { return fs.eof(); }
    inline const std::string& name() const { return filename; }
    inline std::fstream& raw() { return fs; }
    inline void close() { fs.close(); }
    inline ~testreader() { if (fs.is_open()) fs.close(); }
};

// A testdata configuration parser class suitable for most situations.
class testconfig : public testreader {
public:
    inline testconfig(const std::string& name) : testreader(name) {
        std::string magic;
        if (!(fs >> magic) || magic != "Config") err("testconfig.init: magic mismatch: expected \"Config\", found \"" + magic + "\".");
    }
    inline testconfig(_config_t) : testconfig(problemName + ".config") {}
    template<typename T> inline testconfig& get(T& value) { return testreader::get(value), *this; }
    template<typename... T> inline testconfig& get(T&... value) { return (get(value), ...); }
};

#ifndef GEN_NO_INT128

template<>
inline testreader& testreader::get<i128>(i128& value) {
    u128 uvalue = 0;
    std::string token;
    fs >> token;
    bool flag = token[0] == '-';
    // if negative flag is set, skip token[0] ('-')
    for (size_t i = flag; i < token.size(); i++) {
        if _unlikely(!isdigit(token[i])) err("testreader.get<i128>: input must be an integer.");
        uvalue = (uvalue << 1) + (uvalue << 3) + (token[i] ^ 48); // uvalue = uvalue * 10 + (token[i] - '0')
    }
    if (flag) value = -i128(uvalue - 1) - 1;
    else value = uvalue;
    return *this;
}

template<>
inline testreader& testreader::get<u128>(u128& value) {
    value = 0;
    std::string token;
    fs >> token;
    for (size_t i = 0; i < token.size(); i++) {
        if _unlikely(!isdigit(token[i])) err("testreader.get<u128>: input must be a positive integer.");
        value = (value << 1) + (value << 3) + (token[i] ^ 48); // value = value * 10 + (token[i] - '0')
    }
    return *this;
}

#endif

template<>
inline testconfig& testconfig::get<options>(options& value) {
    std::string token;
    fs >> token;
    value = options(token);
    return *this;
}