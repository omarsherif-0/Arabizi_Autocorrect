#include "Autocompleter.h"

#include "SpellingNormalizer.h"

using namespace std;

namespace {

bool startsWith(const string& text, const string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

void insertByFrequency(vector<Completion>& list, const Completion& candidate, size_t limit) {
    size_t position = list.size();
    for (size_t i = 0; i < list.size(); ++i) {
        if (candidate.frequency > list[i].frequency ||
            (candidate.frequency == list[i].frequency && candidate.word < list[i].word)) {
            position = i;
            break;
        }
    }
    if (position >= limit) return;
    list.insert(list.begin() + static_cast<ptrdiff_t>(position), candidate);
    if (list.size() > limit) list.pop_back();
}

}

Autocompleter::Autocompleter(const Dictionary& dictionary) : dictionary_(dictionary) {}

vector<Completion> Autocompleter::complete(const string& prefix) const {
    vector<Completion> exact;
    dictionary_.forEachWord([&](const WordEntry& entry) {
        if (startsWith(entry.spelling, prefix)) {
            Completion c;
            c.word = entry.spelling;
            c.frequency = entry.frequency;
            insertByFrequency(exact, c, kMaxResults);
        }
    });
    if (exact.size() >= kMaxResults) return exact;

    const string phoneticPrefix = SpellingNormalizer::phoneticForm(prefix, true);
    vector<Completion> similar;
    const size_t room = kMaxResults - exact.size();
    dictionary_.forEachWord([&](const WordEntry& entry) {
        if (startsWith(entry.spelling, prefix)) return;
        if (startsWith(entry.phonetic, phoneticPrefix)) {
            Completion c;
            c.word = entry.spelling;
            c.frequency = entry.frequency;
            c.soundAlike = true;
            insertByFrequency(similar, c, room);
        }
    });
    for (const Completion& c : similar) exact.push_back(c);
    return exact;
}
