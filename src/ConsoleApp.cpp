#include "ConsoleApp.h"

#include "SpellingNormalizer.h"
#include "TextUtils.h"

#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

namespace {

const long kDefaultNewWordFrequency = 1;
const size_t kWordColumn = 16;

string joinKinds(const vector<VariationKind>& kinds) {
    if (kinds.empty()) return "spelling variant";
    string text;
    for (size_t i = 0; i < kinds.size(); ++i) {
        if (i > 0) text += "; ";
        text += SpellingNormalizer::kindName(kinds[i]);
    }
    return text;
}

}

ConsoleApp::ConsoleApp(Dictionary& dictionary)
    : dictionary_(dictionary), checker_(dictionary), completer_(dictionary) {}

void ConsoleApp::printLoadReport(const vector<string>& warnings) const {
    for (const string& w : warnings) cout << "  warning: " << w << '\n';
    cout << "Loaded " << dictionary_.size() << " words from " << dictionary_.filePath() << "\n";
}

int ConsoleApp::run() {
    cout << "\n=== Arabizi Autocorrect ===\n"
              << "A spell checker and autocomplete for Egyptian Franco-Arabic.\n";
    while (true) {
        printMenu();
        string line;
        if (!readLine("Choose an option (0-10): ", line)) {
            cout << "Input ended.\n";
            if (dictionary_.hasUnsavedChanges()) {
                cout << "Unsaved changes were NOT written to the file.\n";
            }
            return 0;
        }
        long choice = -1;
        if (!textutils::parseLong(line, 0, 10, choice)) {
            cout << "  Please type a number from 0 to 10.\n";
            continue;
        }
        switch (choice) {
            case 1: checkSentenceAction(); break;
            case 2: checkFileAction(); break;
            case 3: autocompleteAction(); break;
            case 4: lookupAction(); break;
            case 5: addWordAction(); break;
            case 6: deleteWordAction(); break;
            case 7: changeSpellingAction(); break;
            case 8: statisticsAction(); break;
            case 9: saveAction(); break;
            case 10: variationKindsAction(); break;
            case 0:
                if (confirmExit()) {
                    cout << "Ma3a elsalama!\n";
                    return 0;
                }
                break;
            default: break;
        }
    }
}

void ConsoleApp::printMenu() const {
    cout << "\n------------------------------------------------\n"
              << "  1) Check a sentence\n"
              << "  2) Check every sentence in a text file\n"
              << "  3) Autocomplete a word\n"
              << "  4) Look up a word\n"
              << "  5) Add a new word\n"
              << "  6) Delete a word\n"
              << "  7) Change the preferred spelling of a word\n"
              << "  8) Show hash table statistics\n"
              << "  9) Save the dictionary to its file\n"
              << " 10) Show the spelling variations we recognise\n"
              << "  0) Exit\n"
              << "------------------------------------------------\n";
}

bool ConsoleApp::readLine(const string& prompt, string& line) const {
    cout << prompt << flush;
    if (!getline(cin, line)) {
        cout << '\n';
        return false;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

bool ConsoleApp::askYesNo(const string& question, bool& answer) const {

    for (int attempt = 0; attempt < 5; ++attempt) {
        string line;
        if (!readLine(question + " (y/n): ", line)) return false;
        const string reply = textutils::toLower(textutils::trim(line));
        if (reply == "y" || reply == "yes" || reply == "aywa") {
            answer = true;
            return true;
        }
        if (reply == "n" || reply == "no" || reply == "la") {
            answer = false;
            return true;
        }
        cout << "  Please answer y or n.\n";
    }
    cout << "  No valid answer, treating it as \"no\".\n";
    answer = false;
    return true;
}

bool ConsoleApp::askWord(const string& prompt, string& word) const {
    string line;
    if (!readLine(prompt, line)) return false;
    word = textutils::toLower(textutils::trim(line));
    string reason;
    if (!textutils::isValidDictionaryWord(word, reason)) {
        cout << "  Invalid word: " << reason << ".\n";
        return false;
    }
    return true;
}

void ConsoleApp::printResults(const vector<WordCheckResult>& results) const {
    size_t correct = 0, variants = 0, unknown = 0;
    for (const WordCheckResult& r : results) {
        cout << "  " << textutils::padRight(r.original, kWordColumn) << ' ';
        switch (r.status) {
            case WordStatus::Correct:
                ++correct;
                cout << "correct\n";
                break;
            case WordStatus::Variant:
                ++variants;
                cout << "variant of \"" << r.preferred << "\"  [" << joinKinds(r.kinds) << "]\n";
                break;
            case WordStatus::Number:
                cout << "number, not checked\n";
                break;
            case WordStatus::Unknown:
                ++unknown;
                if (r.suggestions.empty()) {
                    cout << "unknown - no dictionary word is close enough to suggest\n";
                } else {
                    cout << "unknown - did you mean:";
                    for (size_t i = 0; i < r.suggestions.size(); ++i) {
                        cout << "  " << (i + 1) << ") " << r.suggestions[i].word;
                    }
                    cout << '\n';
                }
                break;
        }
    }
    cout << "  -> " << correct << " correct, " << variants << " variant(s), " << unknown << " unknown\n";
}

void ConsoleApp::checkSentenceAction() {
    string line;
    if (!readLine("Enter a sentence: ", line)) return;
    if (textutils::tokenize(line).empty()) {
        cout << "  The sentence has no words to check.\n";
        return;
    }
    printResults(checker_.checkSentence(line, true));
}

bool ConsoleApp::checkFile(const string& path, bool learn) {
    const string resolved = textutils::resolveProjectPath(path);
    ifstream in(resolved);
    if (!in) {
        cout << "  Cannot open \"" << path << "\".\n";
        return false;
    }
    string line;
    size_t sentenceNumber = 0;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const string trimmed = textutils::trim(line);

        if (trimmed.empty() || trimmed[0] == '#') continue;
        ++sentenceNumber;
        cout << "\nSentence " << sentenceNumber << ": " << trimmed << '\n';
        printResults(checker_.checkSentence(trimmed, learn));
    }
    if (sentenceNumber == 0) {
        cout << "  The file contains no sentences.\n";
    } else {
        cout << "\nChecked " << sentenceNumber << " sentence(s) from " << resolved << ".\n";
    }
    return true;
}

void ConsoleApp::checkFileAction() {
    string path;
    if (!readLine("File to check (e.g. tests/test_sentences.txt): ", path)) return;
    path = textutils::trim(path);
    if (path.empty()) {
        cout << "  No file name given.\n";
        return;
    }
    if (checkFile(path, true)) {
        cout << "Word frequencies were updated in memory (option 9 saves them).\n";
    }
}

void ConsoleApp::autocompleteAction() {
    string line;
    if (!readLine("Start of a word (at least 2 characters): ", line)) return;
    const string prefix = textutils::toLower(textutils::trim(line));
    if (prefix.size() < Autocompleter::kMinPrefixLength) {
        cout << "  Please type at least " << Autocompleter::kMinPrefixLength << " characters.\n";
        return;
    }
    for (char c : prefix) {
        if (!textutils::isAsciiAlnum(c)) {
            cout << "  Only letters and digits can be completed.\n";
            return;
        }
    }
    const vector<Completion> completions = completer_.complete(prefix);
    if (completions.empty()) {
        cout << "  No dictionary word starts with \"" << prefix << "\".\n";
        return;
    }
    for (size_t i = 0; i < completions.size(); ++i) {
        cout << "  " << (i + 1) << ") " << textutils::padRight(completions[i].word, kWordColumn)
                  << " frequency " << completions[i].frequency;
        if (completions[i].soundAlike) cout << "   (sounds like \"" << prefix << "...\")";
        cout << '\n';
    }
}

void ConsoleApp::lookupAction() {
    string line;
    if (!readLine("Word to look up: ", line)) return;
    const vector<textutils::Token> tokens = textutils::tokenize(line);
    if (tokens.size() != 1) {
        cout << "  Please type exactly one word.\n";
        return;
    }
    const WordCheckResult r = checker_.checkWord(tokens[0]);
    printResults(vector<WordCheckResult>(1, r));
    const string shown = r.status == WordStatus::Correct || r.status == WordStatus::Variant ? r.preferred : "";
    if (const WordEntry* entry = shown.empty() ? nullptr : dictionary_.lookup(shown)) {
        cout << "  dictionary word : " << entry->spelling << "\n"
                  << "  frequency       : " << entry->frequency << "\n";
    }
    cout << "  phonetic form   : " << SpellingNormalizer::phoneticForm(tokens[0].cleaned) << "\n"
              << "  variant keys    : strict \"" << SpellingNormalizer::strictKey(tokens[0].cleaned)
              << "\", loose \"" << SpellingNormalizer::looseKey(tokens[0].cleaned) << "\"\n";
}

void ConsoleApp::addWordAction() {
    string word;
    if (!askWord("New word: ", word)) return;
    if (dictionary_.lookup(word) != nullptr) {
        cout << "  \"" << word << "\" is already in the dictionary.\n";
        return;
    }
    string preferred;
    vector<VariationKind> kinds;
    if (checker_.findVariant(word, preferred, kinds)) {
        bool proceed = false;
        cout << "  Note: \"" << word << "\" is already recognised as a variant of \"" << preferred << "\".\n";
        if (!askYesNo("  Add it as a separate word anyway?", proceed) || !proceed) {
            cout << "  Nothing added.\n";
            return;
        }
    }
    string line;
    if (!readLine("Frequency (whole number, Enter for " + to_string(kDefaultNewWordFrequency) + "): ", line)) return;
    long frequency = kDefaultNewWordFrequency;
    if (!textutils::trim(line).empty() && !textutils::parseLong(line, 0, Dictionary::kMaxFrequency, frequency)) {
        cout << "  Invalid frequency: it must be a whole number from 0 to " << Dictionary::kMaxFrequency << ".\n";
        return;
    }
    string error;
    if (dictionary_.addWord(word, frequency, error)) {
        cout << "  Added \"" << word << "\" with frequency " << frequency << ".\n";
    } else {
        cout << "  Not added: " << error << ".\n";
    }
}

void ConsoleApp::deleteWordAction() {
    string word;
    if (!askWord("Word to delete: ", word)) return;
    if (dictionary_.lookup(word) == nullptr) {
        string preferred;
        vector<VariationKind> kinds;
        if (!checker_.findVariant(word, preferred, kinds)) {
            cout << "  \"" << word << "\" is not in the dictionary.\n";
            return;
        }
        bool confirmed = false;
        cout << "  \"" << word << "\" is not stored itself; it is a variant of \"" << preferred << "\".\n";
        if (!askYesNo("  Delete \"" + preferred + "\"?", confirmed) || !confirmed) {
            cout << "  Nothing deleted.\n";
            return;
        }
        word = preferred;
    }
    string error;
    if (dictionary_.deleteWord(word, error)) {
        cout << "  Deleted \"" << word << "\".\n";
    } else {
        cout << "  Not deleted: " << error << ".\n";
    }
}

void ConsoleApp::changeSpellingAction() {
    string current;
    if (!askWord("Current spelling (or any variant of it): ", current)) return;
    if (dictionary_.lookup(current) == nullptr) {
        string preferred;
        vector<VariationKind> kinds;
        if (!checker_.findVariant(current, preferred, kinds)) {
            cout << "  \"" << current << "\" is not in the dictionary.\n";
            return;
        }
        cout << "  Using the dictionary word \"" << preferred << "\".\n";
        current = preferred;
    }
    string replacement;
    if (!askWord("New preferred spelling: ", replacement)) return;
    string error;
    if (dictionary_.changeSpelling(current, replacement, error)) {
        cout << "  \"" << current << "\" is now spelled \"" << replacement
                  << "\" (frequency kept). The old spelling is still recognised if it is a variant.\n";
    } else {
        cout << "  Not changed: " << error << ".\n";
    }
}

void ConsoleApp::printTableStats(const string& title, const HashTableStats& s) {
    cout << "\n" << title << "\n"
              << fixed << setprecision(3)
              << "  Entries stored ................ " << s.entries << "\n"
              << "  Table size (slots) ............ " << s.capacity << "\n"
              << "  Load factor ................... " << s.loadFactor << "\n"
              << "  Deleted markers (tombstones) .. " << s.tombstones << "  (occupancy incl. tombstones "
              << s.occupancy << ")\n"
              << "  Total collisions .............. " << s.totalCollisions << "  (" << s.keysDisplaced
              << " entries are not in their home slot)\n"
              << setprecision(2)
              << "  Average probes to find ........ " << s.averageProbes << "\n"
              << "  Maximum probes to find ........ " << s.maxProbes << "\n"
              << "  Automatic resizes so far ...... " << s.resizeCount << "  (+" << s.cleanupCount
              << " tombstone clean-ups)\n";
    cout.unsetf(ios::floatfield);
    cout << setprecision(6);
}

void ConsoleApp::statisticsAction() const {
    printTableStats("Dictionary hash table (open addressing, linear probing)", dictionary_.wordTableStats());
    printTableStats("Strict variant index (skeleton -> dictionary words)", dictionary_.strictIndexStats());
    printTableStats("Loose variant index (skeleton without 3/2 -> dictionary words)", dictionary_.looseIndexStats());
}

void ConsoleApp::saveAction() {
    string message;
    if (dictionary_.save(message)) {
        cout << "  " << message << ".\n";
    } else {
        cout << "  Save failed: " << message << ".\n";
    }
}

void ConsoleApp::variationKindsAction() const {
    cout << "\nSpelling variations recognised (each is shown with real examples):\n";
    int number = 1;
    for (VariationKind kind : SpellingNormalizer::allKinds()) {
        cout << "  " << number++ << ". " << SpellingNormalizer::kindName(kind) << "\n"
                  << "     e.g. " << SpellingNormalizer::kindExamples(kind) << "\n";
    }
}

bool ConsoleApp::confirmExit() {
    if (!dictionary_.hasUnsavedChanges()) return true;
    bool save = false;
    if (!askYesNo("You have unsaved changes. Save them before exiting?", save)) {
        cout << "Input ended; changes were NOT saved.\n";
        return true;
    }
    if (!save) return true;
    string message;
    if (dictionary_.save(message)) {
        cout << "  " << message << ".\n";
        return true;
    }

    cout << "  Save failed: " << message << ". Not exiting, so your changes are kept.\n";
    return false;
}
