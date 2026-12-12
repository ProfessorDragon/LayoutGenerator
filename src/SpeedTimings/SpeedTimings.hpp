#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// Custom speed changer timings.
//
// Format: a list of "<time> <speed>" pairs separated by commas, semicolons or new lines.
//   <time>  seconds of song time ("12.5") or minutes:seconds ("1:05.25")
//   <speed> 0.5x / 1x / 2x / 3x / 4x (also: slow, normal, x0.5, 0.5, 1, 2, 3, 4)
// Example: "0 1x, 0:12.5 2x, 0:30 3x, 1:02 0.5x"
//
// This header has no Geode dependencies so it can be unit tested on its own.
namespace speed_timings {

enum class Speed { SLOW, NORMAL, X2, X3, X4 };

struct Timing {
    float time = 0.f;  // seconds of song time
    Speed speed = Speed::NORMAL;
};

struct ParseResult {
    std::vector<Timing> timings;     // sorted by time
    std::vector<std::string> errors; // entries that could not be parsed
};

inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) a++;
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

inline std::string lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// parses a non-negative decimal number, accepts ',' only as part of nothing (it's a separator)
inline bool parseNumber(const std::string& s, float& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    out = std::strtof(s.c_str(), &end);
    return end && *end == '\0' && out >= 0.f;
}

inline bool parseTime(const std::string& s, float& out) {
    auto colon = s.find(':');
    if (colon == std::string::npos) return parseNumber(s, out);
    float minutes, seconds;
    if (!parseNumber(s.substr(0, colon), minutes)) return false;
    if (!parseNumber(s.substr(colon + 1), seconds)) return false;
    out = minutes * 60.f + seconds;
    return true;
}

inline bool parseSpeed(std::string s, Speed& out) {
    s = lower(trim(s));
    if (s == "slow" || s == "half") {
        out = Speed::SLOW;
        return true;
    }
    if (s == "normal") {
        out = Speed::NORMAL;
        return true;
    }
    if (!s.empty() && s.front() == 'x') s.erase(0, 1);
    if (!s.empty() && s.back() == 'x') s.pop_back();
    float v;
    if (!parseNumber(s, v)) return false;
    if (v == 0.5f) out = Speed::SLOW;
    else if (v == 1.f) out = Speed::NORMAL;
    else if (v == 2.f) out = Speed::X2;
    else if (v == 3.f) out = Speed::X3;
    else if (v == 4.f) out = Speed::X4;
    else return false;
    return true;
}

inline ParseResult parse(const std::string& input) {
    ParseResult result;
    std::string entry;
    auto flush = [&]() {
        auto e = trim(entry);
        entry.clear();
        if (e.empty()) return;

        // split on whitespace or '=' between time and speed
        std::string normalized = e;
        std::replace(normalized.begin(), normalized.end(), '=', ' ');
        auto sep = normalized.find_first_of(" \t");
        Timing t;
        if (sep == std::string::npos || !parseTime(trim(normalized.substr(0, sep)), t.time) ||
            !parseSpeed(normalized.substr(sep + 1), t.speed)) {
            result.errors.push_back(e);
            return;
        }
        result.timings.push_back(t);
    };
    for (char c : input) {
        if (c == ',' || c == ';' || c == '\n' || c == '|') flush();
        else entry += c;
    }
    flush();

    std::stable_sort(result.timings.begin(), result.timings.end(),
                     [](const Timing& a, const Timing& b) { return a.time < b.time; });
    return result;
}

inline const char* toString(Speed speed) {
    switch (speed) {
        case Speed::SLOW: return "0.5x";
        case Speed::NORMAL: return "1x";
        case Speed::X2: return "2x";
        case Speed::X3: return "3x";
        case Speed::X4: return "4x";
    }
    return "?";
}

// formats seconds without trailing zeros, e.g. 15 -> "15", 12.5 -> "12.5"
inline std::string formatTime(float time) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", time);
    std::string out = buf;
    while (!out.empty() && out.back() == '0') out.pop_back();
    if (!out.empty() && out.back() == '.') out.pop_back();
    return out;
}

// inverse of parse()
inline std::string serialize(const std::vector<Timing>& timings) {
    std::string out;
    for (auto& t : timings) {
        if (!out.empty()) out += ", ";
        out += formatTime(t.time);
        out += " ";
        out += toString(t.speed);
    }
    return out;
}

// object id of the speed portal for this speed
inline int objectIdFor(Speed speed) {
    switch (speed) {
        case Speed::SLOW: return 200;
        case Speed::NORMAL: return 201;
        case Speed::X2: return 202;
        case Speed::X3: return 203;
        case Speed::X4: return 1334;
    }
    return 201;
}

}  // namespace speed_timings
