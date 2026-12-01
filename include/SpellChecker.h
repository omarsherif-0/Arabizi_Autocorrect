#ifndef ARABIZI_SPELL_CHECKER_H
#define ARABIZI_SPELL_CHECKER_H

#include "Dictionary.h"
#include "SpellingNormalizer.h"
#include "TextUtils.h"

#include <string>
#include <vector>

using namespace std;

struct Suggestion {
    string word;
    long frequency = 0;
    double distance = 0.0;
    double score = 0.0;
};

enum class WordStatus { Correct, Variant, Unknown, Number };

struct WordCheckResult {
    string original;
    string cleaned;
    WordStatus status = WordStatus::Unknown;
    string preferred;
    vector<VariationKind> kinds;
    vector<Suggestion> suggestions;
};

class SpellChecker {
public:
    static const size_t kMaxSuggestions = 3;

    explicit SpellChecker(Dictionary& dictionary);

    WordCheckResult checkWord(const textutils::Token& token) const;

    vector<WordCheckResult> checkSentence(const string& line, bool learn);

    vector<Suggestion> suggest(const string& word) const;

    bool findVariant(const string& word, string& preferred, vector<VariationKind>& kinds) const;

    static double maxSuggestionDistance(size_t length);

private:
    Dictionary& dictionary_;
};

#endif
