#ifndef ARABIZI_DICTIONARY_H
#define ARABIZI_DICTIONARY_H

#include "HashTable.h"

#include <string>
#include <vector>

using namespace std;

struct WordEntry {
    string spelling;
    long frequency = 0;
    string phonetic;
};

class Dictionary {
public:
    static const long kMaxFrequency = 1000000000L;

    Dictionary();

    bool load(const string& path, vector<string>& warnings);
    bool save(string& message);
    const string& filePath() const { return path_; }
    bool hasUnsavedChanges() const { return modified_; }

    const WordEntry* lookup(const string& word) const;

    vector<string> variantCandidates(const string& word) const;

    bool addWord(const string& word, long frequency, string& error);
    bool deleteWord(const string& word, string& error);
    bool changeSpelling(const string& oldSpelling, const string& newSpelling, string& error);
    void recordUse(const string& word);

    size_t size() const { return words_.size(); }
    long highestFrequency() const;
    HashTableStats wordTableStats() const { return words_.stats(); }
    HashTableStats strictIndexStats() const { return strictIndex_.stats(); }
    HashTableStats looseIndexStats() const { return looseIndex_.stats(); }

    template <typename Visitor>
    void forEachWord(Visitor visit) const {
        words_.forEach([&visit](const string&, const WordEntry& entry) { visit(entry); });
    }

private:
    typedef vector<string> SpellingList;

    struct FileLine {
        bool isWord = false;
        string text;
    };

    HashTable<WordEntry> words_;
    HashTable<SpellingList> strictIndex_;
    HashTable<SpellingList> looseIndex_;
    vector<FileLine> layout_;
    string path_;
    bool modified_ = false;

    void insertEntry(const string& spelling, long frequency);
    void addToIndexes(const string& spelling);
    void removeFromIndexes(const string& spelling);
    static void addToIndex(HashTable<SpellingList>& index, const string& key, const string& spelling);
    static void removeFromIndex(HashTable<SpellingList>& index, const string& key, const string& spelling);
};

#endif
