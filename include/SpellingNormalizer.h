#ifndef ARABIZI_SPELLING_NORMALIZER_H
#define ARABIZI_SPELLING_NORMALIZER_H

#include <string>
#include <vector>

using namespace std;

enum class VariationKind {
    VowelOmission,
    VowelChange,
    DigitForLetters,
    DroppedAinHamza,
    DoubledLetters,
    Elongation,
    LetterAlternatives,
    SilentFinalH
};

class SpellingNormalizer {
public:

    enum Rule : unsigned {
        RuleElongation = 1u << 0,
        RuleDoubling = 1u << 1,
        RuleDigitLetter = 1u << 2,
        RuleAlternatives = 1u << 3,
        RuleSilentFinalH = 1u << 4
    };
    static const unsigned kAllRules = RuleElongation | RuleDoubling | RuleDigitLetter | RuleAlternatives | RuleSilentFinalH;

    enum class VowelMode {
        Keep,
        Pattern,
        Remove
    };

    static string phoneticForm(const string& word, bool isPrefix = false);

    static string strictKey(const string& word);
    static string looseKey(const string& word);

    static vector<VariationKind> explain(const string& input, const string& preferred);

    static string kindName(VariationKind kind);
    static string kindExamples(VariationKind kind);
    static vector<VariationKind> allKinds();

private:
    static string transform(const string& word, unsigned rules, VowelMode vowels,
                                 bool loose, bool isPrefix);
    static string formForExplanation(const string& word, unsigned rules, VowelMode vowels, bool loose);
};

#endif
