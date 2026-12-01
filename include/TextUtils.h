#ifndef ARABIZI_TEXT_UTILS_H
#define ARABIZI_TEXT_UTILS_H

#include <string>
#include <vector>

using namespace std;

namespace textutils {

struct Token {
    string original;
    string cleaned;
    bool isNumber = false;
};

const size_t kMaxWordLength = 30;

bool isAsciiLetter(char c);
bool isAsciiDigit(char c);
bool isAsciiAlnum(char c);
char toLowerAscii(char c);
string toLower(const string& text);
string trim(const string& text);

vector<Token> tokenize(const string& line);

bool isValidDictionaryWord(const string& word, string& reason);

bool parseLong(const string& text, long minValue, long maxValue, long& out);

bool fileExists(const string& path);

string resolveProjectPath(const string& path);

string padRight(const string& text, size_t width);

}

#endif
