#include "TextUtils.h"

#include <climits>
#include <fstream>

using namespace std;

namespace textutils {

bool isAsciiLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

bool isAsciiDigit(char c) { return c >= '0' && c <= '9'; }

bool isAsciiAlnum(char c) { return isAsciiLetter(c) || isAsciiDigit(c); }

char toLowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

string toLower(const string& text) {
    string result = text;
    for (char& c : result) c = toLowerAscii(c);
    return result;
}

string trim(const string& text) {
    size_t begin = 0;
    size_t end = text.size();

    while (begin < end && (text[begin] == ' ' || text[begin] == '\t' || text[begin] == '\r' || text[begin] == '\n')) ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r' || text[end - 1] == '\n')) --end;
    return text.substr(begin, end - begin);
}

vector<Token> tokenize(const string& line) {
    vector<Token> tokens;
    string current;
    auto flush = [&]() {

        while (!current.empty() && current.back() == '\'') current.pop_back();
        if (current.empty()) return;
        Token token;
        token.original = current;
        token.cleaned = toLower(current);
        token.isNumber = true;
        for (char c : current) {
            if (!isAsciiDigit(c)) token.isNumber = false;
        }
        tokens.push_back(token);
        current.clear();
    };
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (isAsciiAlnum(c)) {
            current += c;
        } else if (c == '\'' && i + 1 < line.size() && isAsciiAlnum(line[i + 1])) {
            current += c;
        } else {
            flush();
        }
    }
    flush();
    return tokens;
}

bool isValidDictionaryWord(const string& word, string& reason) {
    if (word.empty()) {
        reason = "the word is empty";
        return false;
    }
    if (word.size() > kMaxWordLength) {
        reason = "the word is longer than " + to_string(kMaxWordLength) + " characters";
        return false;
    }
    bool hasLetter = false;
    for (char c : word) {
        if (!isAsciiAlnum(c)) {
            reason = "only the letters a-z and the digits 0-9 are allowed";
            return false;
        }
        if (isAsciiLetter(c)) hasLetter = true;
    }
    if (!hasLetter) {
        reason = "a word must contain at least one letter (\"2026\" is a number)";
        return false;
    }
    return true;
}

bool parseLong(const string& text, long minValue, long maxValue, long& out) {
    const string t = trim(text);
    if (t.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (t[0] == '-' || t[0] == '+') {
        negative = (t[0] == '-');
        i = 1;
        if (t.size() == 1) return false;
    }
    long long value = 0;
    for (; i < t.size(); ++i) {
        if (!isAsciiDigit(t[i])) return false;
        value = value * 10 + (t[i] - '0');
        if (value > static_cast<long long>(LONG_MAX)) return false;
    }
    if (negative) value = -value;
    if (value < minValue || value > maxValue) return false;
    out = static_cast<long>(value);
    return true;
}

bool fileExists(const string& path) {
    ifstream in(path);
    return static_cast<bool>(in);
}

string resolveProjectPath(const string& path) {
    if (path.empty() || fileExists(path)) return path;
    const bool absolute = path[0] == '/' || path[0] == '\\' || (path.size() > 1 && path[1] == ':');
    if (absolute) return path;
    const char* prefixes[] = {"../", "../../"};
    for (const char* prefix : prefixes) {
        const string candidate = string(prefix) + path;
        if (fileExists(candidate)) return candidate;
    }
    return path;
}

string padRight(const string& text, size_t width) {
    if (text.size() >= width) return text;
    return text + string(width - text.size(), ' ');
}

}
