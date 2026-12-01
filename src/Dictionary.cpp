#include "Dictionary.h"

#include "SpellingNormalizer.h"
#include "TextUtils.h"

#include <fstream>
#include <sstream>

using namespace std;

namespace {

const char* const kAddedSectionComment = "# ---- Words added from inside the program (F7) ----";

}

Dictionary::Dictionary() = default;

bool Dictionary::load(const string& path, vector<string>& warnings) {
    ifstream in(path);
    if (!in) return false;
    path_ = path;

    string rawLine;
    int lineNumber = 0;
    while (getline(in, rawLine)) {
        ++lineNumber;
        if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
        const string line = textutils::trim(rawLine);
        if (line.empty() || line[0] == '#') {
            FileLine comment;
            comment.text = rawLine;
            layout_.push_back(comment);
            continue;
        }
        istringstream fields(line);
        string word, frequencyText, extra;
        fields >> word >> frequencyText;
        const string where = "line " + to_string(lineNumber) + ": ";
        if (fields >> extra) {
            warnings.push_back(where + "more than two fields, line skipped");
            continue;
        }
        word = textutils::toLower(word);
        string reason;
        if (!textutils::isValidDictionaryWord(word, reason)) {
            warnings.push_back(where + "\"" + word + "\" skipped, " + reason);
            continue;
        }
        long frequency = 0;
        if (!textutils::parseLong(frequencyText, 0, kMaxFrequency, frequency)) {
            warnings.push_back(where + "\"" + word + "\" skipped, frequency must be a whole number from 0 to " +
                               to_string(kMaxFrequency));
            continue;
        }
        if (words_.contains(word)) {
            warnings.push_back(where + "duplicate word \"" + word + "\" skipped");
            continue;
        }
        insertEntry(word, frequency);
        FileLine wordLine;
        wordLine.isWord = true;
        wordLine.text = word;
        layout_.push_back(wordLine);
    }
    modified_ = false;
    return true;
}

bool Dictionary::save(string& message) {
    if (path_.empty()) {
        message = "no dictionary file is associated with this session";
        return false;
    }
    ofstream out(path_);
    if (!out) {
        message = "cannot open \"" + path_ + "\" for writing";
        return false;
    }
    size_t written = 0;
    for (const FileLine& line : layout_) {
        if (!line.isWord) {
            out << line.text << '\n';
            continue;
        }
        const WordEntry* entry = words_.find(line.text);
        if (entry == nullptr) continue;
        out << textutils::padRight(entry->spelling, 17) << ' ' << entry->frequency << '\n';
        ++written;
    }
    out.flush();
    if (!out) {
        message = "writing to \"" + path_ + "\" failed (disk full or no permission?)";
        return false;
    }
    modified_ = false;
    message = to_string(written) + " words saved to " + path_;
    return true;
}

const WordEntry* Dictionary::lookup(const string& word) const { return words_.find(word); }

vector<string> Dictionary::variantCandidates(const string& word) const {
    vector<string> result;
    auto collect = [&result](const SpellingList* list) {
        if (list == nullptr) return;
        for (const string& spelling : *list) {
            bool seen = false;
            for (const string& existing : result) {
                if (existing == spelling) seen = true;
            }
            if (!seen) result.push_back(spelling);
        }
    };
    collect(strictIndex_.find(SpellingNormalizer::strictKey(word)));
    collect(looseIndex_.find(SpellingNormalizer::looseKey(word)));
    return result;
}

bool Dictionary::addWord(const string& word, long frequency, string& error) {
    if (!textutils::isValidDictionaryWord(word, error)) return false;
    if (frequency < 0 || frequency > kMaxFrequency) {
        error = "frequency must be between 0 and " + to_string(kMaxFrequency);
        return false;
    }
    if (words_.contains(word)) {
        error = "\"" + word + "\" is already in the dictionary";
        return false;
    }
    insertEntry(word, frequency);
    bool sectionExists = false;
    for (const FileLine& line : layout_) {
        if (!line.isWord && line.text == kAddedSectionComment) sectionExists = true;
    }
    if (!sectionExists) {
        FileLine comment;
        comment.text = kAddedSectionComment;
        layout_.push_back(comment);
    }
    FileLine wordLine;
    wordLine.isWord = true;
    wordLine.text = word;
    layout_.push_back(wordLine);
    modified_ = true;
    return true;
}

bool Dictionary::deleteWord(const string& word, string& error) {
    if (!words_.contains(word)) {
        error = "\"" + word + "\" is not in the dictionary";
        return false;
    }
    removeFromIndexes(word);
    words_.remove(word);
    for (size_t i = 0; i < layout_.size(); ++i) {
        if (layout_[i].isWord && layout_[i].text == word) {
            layout_.erase(layout_.begin() + static_cast<ptrdiff_t>(i));
            break;
        }
    }
    modified_ = true;
    return true;
}

bool Dictionary::changeSpelling(const string& oldSpelling, const string& newSpelling, string& error) {
    const WordEntry* old = words_.find(oldSpelling);
    if (old == nullptr) {
        error = "\"" + oldSpelling + "\" is not in the dictionary";
        return false;
    }
    if (!textutils::isValidDictionaryWord(newSpelling, error)) return false;
    if (oldSpelling == newSpelling) {
        error = "the new spelling is the same as the current one";
        return false;
    }
    if (words_.contains(newSpelling)) {
        error = "\"" + newSpelling + "\" is already a separate dictionary word";
        return false;
    }
    const long frequency = old->frequency;
    removeFromIndexes(oldSpelling);
    words_.remove(oldSpelling);
    insertEntry(newSpelling, frequency);
    for (FileLine& line : layout_) {
        if (line.isWord && line.text == oldSpelling) line.text = newSpelling;
    }
    modified_ = true;
    return true;
}

void Dictionary::recordUse(const string& word) {
    WordEntry* entry = words_.find(word);
    if (entry == nullptr) return;
    if (entry->frequency < kMaxFrequency) ++entry->frequency;
    modified_ = true;
}

long Dictionary::highestFrequency() const {
    long highest = 0;
    words_.forEach([&highest](const string&, const WordEntry& entry) {
        if (entry.frequency > highest) highest = entry.frequency;
    });
    return highest;
}

void Dictionary::insertEntry(const string& spelling, long frequency) {
    WordEntry entry;
    entry.spelling = spelling;
    entry.frequency = frequency;
    entry.phonetic = SpellingNormalizer::phoneticForm(spelling);
    words_.insert(spelling, entry);
    addToIndexes(spelling);
}

void Dictionary::addToIndexes(const string& spelling) {
    addToIndex(strictIndex_, SpellingNormalizer::strictKey(spelling), spelling);
    addToIndex(looseIndex_, SpellingNormalizer::looseKey(spelling), spelling);
}

void Dictionary::removeFromIndexes(const string& spelling) {
    removeFromIndex(strictIndex_, SpellingNormalizer::strictKey(spelling), spelling);
    removeFromIndex(looseIndex_, SpellingNormalizer::looseKey(spelling), spelling);
}

void Dictionary::addToIndex(HashTable<SpellingList>& index, const string& key, const string& spelling) {
    SpellingList* list = index.find(key);
    if (list != nullptr) {
        list->push_back(spelling);
    } else {
        index.insert(key, SpellingList(1, spelling));
    }
}

void Dictionary::removeFromIndex(HashTable<SpellingList>& index, const string& key, const string& spelling) {
    SpellingList* list = index.find(key);
    if (list == nullptr) return;
    for (size_t i = 0; i < list->size(); ++i) {
        if ((*list)[i] == spelling) {
            list->erase(list->begin() + static_cast<ptrdiff_t>(i));
            break;
        }
    }

    if (list->empty()) index.remove(key);
}
