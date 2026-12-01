#ifndef ARABIZI_CONSOLE_APP_H
#define ARABIZI_CONSOLE_APP_H

#include "Autocompleter.h"
#include "Dictionary.h"
#include "SpellChecker.h"

#include <iosfwd>
#include <string>
#include <vector>

using namespace std;

class ConsoleApp {
public:
    explicit ConsoleApp(Dictionary& dictionary);

    int run();

    bool checkFile(const string& path, bool learn);

    void printLoadReport(const vector<string>& warnings) const;

private:
    Dictionary& dictionary_;
    SpellChecker checker_;
    Autocompleter completer_;

    bool readLine(const string& prompt, string& line) const;
    bool askYesNo(const string& question, bool& answer) const;
    bool askWord(const string& prompt, string& word) const;

    void printMenu() const;
    void checkSentenceAction();
    void checkFileAction();
    void autocompleteAction();
    void lookupAction();
    void addWordAction();
    void deleteWordAction();
    void changeSpellingAction();
    void statisticsAction() const;
    void saveAction();
    void variationKindsAction() const;
    bool confirmExit();

    void printResults(const vector<WordCheckResult>& results) const;
    static void printTableStats(const string& title, const HashTableStats& stats);
};

#endif
