#include "SpellingNormalizer.h"

using namespace std;

namespace {

bool isPlainVowel(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u'; }

string collapseRuns(const string& text, size_t minRun, size_t maxRun) {
    string out;
    size_t i = 0;
    while (i < text.size()) {
        size_t j = i;
        while (j < text.size() && text[j] == text[i]) ++j;
        const size_t run = j - i;
        if (run >= minRun && run <= maxRun) {
            out += text[i];
        } else {
            out.append(run, text[i]);
        }
        i = j;
    }
    return out;
}

}

string SpellingNormalizer::transform(const string& word, unsigned rules, VowelMode vowels,
                                          bool loose, bool isPrefix) {
    string s = word;

    if (loose) {
        string withoutAin;
        for (char c : s) {
            if (c == '3' || c == '2' || c == 'q' || c == '\'') continue;
            if (c == 'a' && !withoutAin.empty() && withoutAin.back() == 'a') continue;
            withoutAin += c;
        }
        s = withoutAin;
    }

    if (rules & RuleElongation) s = collapseRuns(s, 3, static_cast<size_t>(-1));
    if (rules & RuleDoubling) s = collapseRuns(s, 2, 2);

    if ((rules & RuleSilentFinalH) && !isPrefix && s.size() >= 3 && s.back() == 'h' &&
        isPlainVowel(s[s.size() - 2])) {
        bool hasEarlierConsonant = false;
        for (size_t i = 0; i + 2 < s.size(); ++i) {
            if (!isPlainVowel(s[i])) hasEarlierConsonant = true;
        }
        if (hasEarlierConsonant) s.pop_back();
    }

    string mapped;
    for (size_t i = 0; i < s.size();) {
        const char c = s[i];
        const char next = (i + 1 < s.size()) ? s[i + 1] : '\0';
        if (c == 's' && next == 'h') { mapped += '$'; i += 2; continue; }
        if ((rules & RuleAlternatives) && c == 'c' && next == 'h') { mapped += '$'; i += 2; continue; }
        if (rules & RuleDigitLetter) {
            if (c == 'k' && next == 'h') { mapped += '5'; i += 2; continue; }
            if (c == 'g' && next == 'h') { mapped += '8'; i += 2; continue; }
            if (c == 'q' || c == '\'') { mapped += '2'; ++i; continue; }
            if (c == '7') { mapped += 'h'; ++i; continue; }
        }
        if (rules & RuleAlternatives) {
            if (c == 'j') { mapped += 'g'; ++i; continue; }
            if (c == 'o' && next == 'u') { mapped += 'u'; i += 2; continue; }
        }
        mapped += c;
        ++i;
    }

    if (vowels == VowelMode::Keep) return mapped.empty() ? "V" : mapped;

    string skeleton;
    for (size_t i = 0; i < mapped.size(); ++i) {
        const char c = mapped[i];
        const bool vowel = isPlainVowel(c) || (c == 'y' && i > 0 && (rules & RuleAlternatives));
        if (!vowel) {
            skeleton += c;
        } else if (vowels == VowelMode::Pattern) {
            skeleton += 'V';
        }
    }
    return skeleton.empty() ? "V" : skeleton;
}

string SpellingNormalizer::phoneticForm(const string& word, bool isPrefix) {

    return transform(word, kAllRules & ~RuleSilentFinalH, VowelMode::Keep, false, isPrefix);
}

string SpellingNormalizer::formForExplanation(const string& word, unsigned rules, VowelMode vowels,
                                                   bool loose) {
    string form = transform(word, rules, vowels, loose, false);
    if (vowels == VowelMode::Keep && (rules & RuleAlternatives)) {

        for (size_t i = 1; i < form.size(); ++i) {
            if (form[i] == 'y') form[i] = 'i';
        }
    }
    return form;
}

string SpellingNormalizer::strictKey(const string& word) {
    return transform(word, kAllRules, VowelMode::Remove, false, false);
}

string SpellingNormalizer::looseKey(const string& word) {
    return transform(word, kAllRules, VowelMode::Remove, true, false);
}

vector<VariationKind> SpellingNormalizer::explain(const string& input, const string& preferred) {
    vector<VariationKind> kinds;
    const bool strictMatch = strictKey(input) == strictKey(preferred);
    const bool loose = !strictMatch;
    if (loose) kinds.push_back(VariationKind::DroppedAinHamza);

    struct RuleKind {
        unsigned rule;
        VariationKind kind;
    };
    const RuleKind ruleKinds[] = {
        {RuleDigitLetter, VariationKind::DigitForLetters},
        {RuleDoubling, VariationKind::DoubledLetters},
        {RuleElongation, VariationKind::Elongation},
        {RuleAlternatives, VariationKind::LetterAlternatives},
        {RuleSilentFinalH, VariationKind::SilentFinalH},
    };

    const VowelMode levels[] = {VowelMode::Remove, VowelMode::Pattern, VowelMode::Keep};
    for (const RuleKind& rk : ruleKinds) {
        const unsigned without = kAllRules & ~rk.rule;
        bool involved = false;
        for (VowelMode level : levels) {
            const bool matchWithRule = formForExplanation(input, kAllRules, level, loose) ==
                                       formForExplanation(preferred, kAllRules, level, loose);
            const bool matchWithoutRule = formForExplanation(input, without, level, loose) ==
                                          formForExplanation(preferred, without, level, loose);
            if (matchWithRule && !matchWithoutRule) involved = true;
        }
        if (involved) kinds.push_back(rk.kind);
    }

    if (formForExplanation(input, kAllRules, VowelMode::Keep, loose) !=
        formForExplanation(preferred, kAllRules, VowelMode::Keep, loose)) {
        if (formForExplanation(input, kAllRules, VowelMode::Pattern, loose) ==
            formForExplanation(preferred, kAllRules, VowelMode::Pattern, loose)) {
            kinds.push_back(VariationKind::VowelChange);
        } else {
            kinds.push_back(VariationKind::VowelOmission);
        }
    }
    return kinds;
}

string SpellingNormalizer::kindName(VariationKind kind) {
    switch (kind) {
        case VariationKind::VowelOmission: return "vowels left out or added";
        case VariationKind::VowelChange: return "different vowel letters";
        case VariationKind::DigitForLetters: return "number vs. letters for an Arabic sound";
        case VariationKind::DroppedAinHamza: return "3 / 2 (ain / hamza) dropped or written as a vowel";
        case VariationKind::DoubledLetters: return "doubled letter";
        case VariationKind::Elongation: return "letters stretched for emphasis";
        case VariationKind::LetterAlternatives: return "alternative letters for the same sound";
        case VariationKind::SilentFinalH: return "silent h at the end";
    }
    return "spelling variant";
}

string SpellingNormalizer::kindExamples(VariationKind kind) {
    switch (kind) {
        case VariationKind::VowelOmission: return "msh/mesh, 3ayez/3ayz, keda/kda, ba7ebak/b7bk";
        case VariationKind::VowelChange: return "mesh/mish, bokra/bukra, enta/inta, kwayes/kwayis";
        case VariationKind::DigitForLetters: return "7abibi/habibi, 5alas/khalas, sho8l/shoghl, 2ahwa/qahwa/'ahwa";
        case VariationKind::DroppedAinHamza: return "3ala/ala, ma3lesh/maalesh/malesh, 2ahwa/ahwa, so2al/soal";
        case VariationKind::DoubledLetters: return "yalla/yala, kwayes/kwayyes, lamma/lama, ezayak/ezzayak";
        case VariationKind::Elongation: return "awy/awyyyy, yalla/yallaaaa, 7elw/7elwwww";
        case VariationKind::LetterAlternatives: return "aywa/aiwa, 3adi/3ady, shokran/shoukran/chokran, gedid/jedid";
        case VariationKind::SilentFinalH: return "keda/kedah, da/dah, di/deh, lessa/lessah";
    }
    return "";
}

vector<VariationKind> SpellingNormalizer::allKinds() {
    return {VariationKind::VowelOmission, VariationKind::VowelChange, VariationKind::DigitForLetters,
            VariationKind::DroppedAinHamza, VariationKind::DoubledLetters, VariationKind::Elongation,
            VariationKind::LetterAlternatives, VariationKind::SilentFinalH};
}
