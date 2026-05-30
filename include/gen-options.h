#pragma once

#include "gen-base.h"
#include "gen-logger.h"

#include <map>

class options {
private:
    std::map<std::string, std::string> mp;

public:
    inline options() = default;
    inline options(const std::string& s) {
        size_t i = 0;
        while (i < s.size()) {
            size_t j = s.find(',', i);
            if (j == std::string::npos) j = s.size();
            std::string token = s.substr(i, j - i);
            size_t eq = token.find('=');
            std::string key = eq == std::string::npos ? token : token.substr(0, eq);
            if (key == "") {
                i = j + 1;
                continue;
            }
            mp[key] = eq == std::string::npos ? "yes" : token.substr(eq + 1);
            i = j + 1;
        }
    }

    inline std::string get(const std::string& key, const std::string& fallback = "no") const {
        auto it = mp.find(key);
        if (it == mp.end()) return fallback;
        return it->second;
    }

    inline std::string get(ll key, const std::string& fallback = "no") const {
        auto it = mp.find(std::to_string(key));
        if (it == mp.end()) return fallback;
        return it->second;
    }

    inline int iget(const std::string& key, int fallback = 0) const {
        auto it = mp.find(key);
        if (it == mp.end()) return fallback;
        return std::stoi(it->second);
    }

    inline int iget(ll key, int fallback = 0) const {
        auto it = mp.find(std::to_string(key));
        if (it == mp.end()) return fallback;
        return std::stoi(it->second);
    }

    inline ll llget(const std::string& key, ll fallback = 0) const {
        auto it = mp.find(key);
        if (it == mp.end()) return fallback;
        return std::stoll(it->second);
    }

    inline ll llget(ll key, ll fallback = 0) const {
        auto it = mp.find(std::to_string(key));
        if (it == mp.end()) return fallback;
        return std::stoll(it->second);
    }

    inline bool bget(const std::string& key) const {
        std::string value = get(key);
        if (value == "yes") return true;
        if (value == "no") return false;
        err("options.test: expected yes/no, got \"" + value + "\", key=\"" + key + "\".");
    }

    inline bool bget(ll key) const {
        std::string value = get(key);
        if (value == "yes") return true;
        if (value == "no") return false;
        err("options.test: expected yes/no, got \"" + value + "\", key=\"" + std::to_string(key) + "\".");
    }
};

constexpr char _yes[] = "yes", _no[] = "no";