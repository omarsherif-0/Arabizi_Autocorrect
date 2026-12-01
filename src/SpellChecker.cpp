#include "SpellChecker.h"

#include "ArabiziDistance.h"

#include <cmath>

using namespace std;

namespace {

const double kFrequencyWeight = 0.6;
const double kVariantFrequencyWeight = 0.3;
const double kFirstLetterPenalty = 0.3;

double commonness(long frequency, long highest) {
    if (highest <= 0 || frequency <= 0) return 0.0;
    return log(1.0 + static_cast<double>(frequency)) / log(1.0 + static_cast<double>(highest));
}

bool isVowelOrAinHamza(char c) {
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y' || c == '3' || c == '2';
}

double firstLetterPenalty(const string& a, const string& b) {
    if (a.empty() || b.empty() || a[0] == b[0]) return 0.0;
    if (isVowelOrAinHamza(a[0]) && isVowelOrAinHamza(b[0])) return 0.0;
    return kFirstLetterPenalty;
}

void insertRanked(vector<Suggestion>& list, const Suggestion& candidate, size_t limit) {
    size_t position = list.size();
    for (size_t i = 0; i < list.size(); ++i) {
        const Suggestion& s = list[i];
        const bool better = candidate.score < s.score ||
                            (candidate.score == s.score && candidate.frequency > s.frequency) ||
                            (candidate.score == s.score && candidate.frequency == s.frequency && candidate.word < s.word);
        if (better) {
            position = i;
            break;
        }
    }
    if (position >= limit) return;
    list.insert(list.begin() + static_cast<ptrdiff_t>(position), candidate);
    if (list.size() > limit) list.pop_back();
}

size_t absoluteDifference(size_t a, size_t b) { return a > b ? a - b : b - a; }

}

SpellChecker::SpellChecker(Dictionary& dictionary) : dictionary_(dictionary) {}

double SpellChecker::maxSuggestionDistance(size_t length) {
    if (length <= 2) return 0.7;
    if (length == 3) return 1.0;
    if (length <= 5) return 1.4;
    if (length <= 8) return 1.8;
    return 2.2;
}

WordCheckResult SpellChecker::checkWord(const textutils::Token& token) const {
    WordCheckResult result;
    result.original = token.original;
    result.cleaned = token.cleaned;
    if (token.isNumber) {
        result.status = WordStatus::Number;
        return result;
    }
    if (const WordEntry* entry = dictionary_.lookup(token.cleaned)) {
        result.status = WordStatus::Correct;
        result.preferred = entry->spelling;
        return result;
    }
    if (findVariant(token.cleaned, result.preferred, result.kinds)) {
        result.status = WordStatus::Variant;
        return result;
    }
    result.status = WordStatus::Unknown;
    result.suggestions = suggest(token.cleaned);
    return result;
}

vector<WordCheckResult> SpellChecker::checkSentence(const string& line, bool learn) {
    vector<WordCheckResult> results;
    for (const textutils::Token& token : textutils::tokenize(line)) {
        WordCheckResult result = checkWord(token);
        if (learn && (result.status == WordStatus::Correct || result.status == WordStatus::Variant)) {
            dictionary_.recordUse(result.preferred);
        }
        results.push_back(result);
    }
    return results;
}

bool SpellChecker::findVariant(const string& word, string& preferred,
                               vector<VariationKind>& kinds) const {
    const vector<string> candidates = dictionary_.variantCandidates(word);
    if (candidates.empty()) return false;

    const string target = SpellingNormalizer::phoneticForm(word);
    const string targetStrictKey = SpellingNormalizer::strictKey(word);

    const double strictLimit = 0.3 + 0.2 * static_cast<double>(target.size());
    const double looseLimit = 0.45 * strictLimit;
    const long highest = dictionary_.highestFrequency();

    bool found = false;
    double bestScore = 0.0;
    long bestFrequency = 0;
    for (const string& spelling : candidates) {
        const WordEntry* entry = dictionary_.lookup(spelling);
        if (entry == nullptr) continue;
        const bool strictMatch = SpellingNormalizer::strictKey(spelling) == targetStrictKey;
        const double limit = strictMatch ? strictLimit : looseLimit;
        const double distance = ArabiziDistance::between(target, entry->phonetic, limit);
        if (distance > limit) continue;
        const double score = distance - kVariantFrequencyWeight * commonness(entry->frequency, highest);
        if (!found || score < bestScore || (score == bestScore && entry->frequency > bestFrequency)) {
            found = true;
            bestScore = score;
            bestFrequency = entry->frequency;
            preferred = entry->spelling;
        }
    }
    if (found) kinds = SpellingNormalizer::explain(word, preferred);
    return found;
}

vector<Suggestion> SpellChecker::suggest(const string& word) const {
    vector<Suggestion> best;
    const string target = SpellingNormalizer::phoneticForm(word);
    const double limit = maxSuggestionDistance(target.size());
    const long highest = dictionary_.highestFrequency();

    const size_t maxLengthGap = static_cast<size_t>(limit / 0.3);

    dictionary_.forEachWord([&](const WordEntry& entry) {
        if (absoluteDifference(entry.phonetic.size(), target.size()) > maxLengthGap) return;
        const double distance = ArabiziDistance::between(target, entry.phonetic, limit);
        if (distance > limit) return;
        Suggestion s;
        s.word = entry.spelling;
        s.frequency = entry.frequency;
        s.distance = distance;
        s.score = distance - kFrequencyWeight * commonness(entry.frequency, highest) +
                  firstLetterPenalty(target, entry.phonetic);
        insertRanked(best, s, kMaxSuggestions);
    });
    return best;
}
