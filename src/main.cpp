/*
 * =============================================================================
 *  CSCE 1101 - Assignment 2: Arabizi Autocorrect
 *  (A spell checker and autocomplete for Franco-Arabic text)
 * =============================================================================
 *  Team: [Omar Gadallah - 900243262], [Nasser Hagras - 900241414], [Ahmad Fahim - 900221419]
 *
 *  1. OVERVIEW
 *  main() loads data/dictionary.txt into a Dictionary and starts ConsoleApp.
 *    ConsoleApp (menu, input validation)
 *      |-- SpellChecker  : checks words and sentences, ranks suggestions,
 *      |                   using SpellingNormalizer (variant keys) and
 *      |                   ArabiziDistance (weighted edit distance)
 *      |-- Autocompleter : prefix completion, most common first
 *      '-- Dictionary    : owns three HashTables (our own open addressing +
 *                          linear probing, hashed with arabiziHash()):
 *                          word -> {spelling, frequency}, and strict / loose
 *                          variant key -> preferred spellings
 *  Checking a word: exact lookup -> else look up its variant keys -> if a
 *  candidate is close enough it is a VARIANT, else UNKNOWN + suggestions.
 *
 *  2. FEATURE MAP
 *  F1 Dictionary      data/dictionary.txt (476 words), Dictionary::load
 *  F2 Hash table      HashTable<Value> (include/HashTable.h): insert, find,
 *                     remove (tombstones), growth (ensureRoomForOneMore,
 *                     rehash), stats(); arabiziHash (src/ArabiziHash.cpp);
 *                     shown by ConsoleApp::statisticsAction
 *  F3 Variants        SpellingNormalizer (strictKey, looseKey, explain),
 *                     Dictionary::variantCandidates, SpellChecker::findVariant
 *  F4 Sentence check  SpellChecker::checkWord / checkSentence,
 *                     textutils::tokenize, ConsoleApp::checkFile
 *  F5 Suggestions     SpellChecker::suggest, ArabiziDistance::between
 *  F6 Autocomplete    Autocompleter::complete
 *  F7 Learning        Dictionary::addWord / deleteWord / changeSpelling /
 *                     recordUse / save
 *  F8 Interface       ConsoleApp::run, main()
 *
 *  3. DICTIONARY AND FREQUENCIES (F1)
 *  Built category by category to cover everyday Egyptian chat: pronouns and
 *  particles, question words, time words, the verb forms people type,
 *  adjectives, family, food, places, feelings, greetings and religious
 *  expressions, numbers, days, and common English chat words (meeting, ok,
 *  deadline ...). Each word is stored once, in its most common spelling;
 *  other spellings are left to the F3 rules. The list was generated with an
 *  AI assistant (section 7) and refined by running the program: missing
 *  words (kan, kont, fel, 3al, wala ...) were added, duplicates removed.
 *  Frequencies are estimated use on a 1..1000 scale. Words were grouped into
 *  five usage tiers, from core function words (700-1000) down to less common
 *  everyday words (110-170), and ordered by estimated use inside each tier.
 *  These are starting values: learning (F7) adds 1 each time a word appears
 *  in a checked sentence, so checking a chat export (menu 2) and saving
 *  (menu 9) calibrates them to real writing.
 *
 *  4. SPELLING VARIATIONS (F3) - eight kinds, with real examples
 *   1. Vowels left out / added  msh/mesh, 3ayez/3ayz, keda/kda, ba7ebak/b7bk
 *   2. Different vowels         mesh/mish, bokra/bukra, enta/inta
 *   3. Number vs. letters       7abibi/habibi, 5alas/khalas, sho8l/shoghl,
 *                               2ahwa/qahwa/'ahwa
 *   4. 3/2 dropped or a vowel   3ala/ala, ma3lesh/maalesh/malesh, delwa2ty/delwaty
 *   5. Doubled letters          yalla/yala, kwayes/kwayyes, lamma/lama
 *   6. Stretched letters        awy/awyyyy, yalla/yallaaaa, 7elw/7elwwww
 *   7. Alternative letters      aywa/aiwa, 3adi/3ady (y/i), shokran/shoukran,
 *                               shokran/chokran, gedid/jedid (j/g)
 *   8. Silent final h           keda/kedah, da/dah, di/deh, lessa/lessah
 *  SpellingNormalizer builds a "skeleton" key in which these differences
 *  disappear; dictionary words are indexed by it, so a variant is found with
 *  one hash lookup. explain() names the kinds by switching each rule off.
 *
 *  5. SUGGESTION RANKING (F5)
 *  Closeness: weighted Damerau-Levenshtein distance (ArabiziDistance).
 *  Spelling choices are cheap (i/y 0.1, o/u 0.2, other vowel swaps 0.25-0.3,
 *  dropping a vowel 0.35, dropping 3/2 0.3, silent final h 0.4), typing
 *  slips cost 0.7 (neighbouring key, swapped letters), anything else 1.0.
 *  Commonness: log(1 + frequency) / log(1 + highest frequency).
 *  Score = distance - 0.6 * commonness (+0.3 if the first letters differ);
 *  lowest first, at most three. A common word can win by about one vowel
 *  edit but never by a consonant edit. Candidates past a length-based limit
 *  (0.7 for short words up to 2.2 for long ones) are dropped; if none is
 *  left, the program says there is no reasonable suggestion.
 *  e.g. shokram -> shokran;  3arez -> 3ayez, 3aref;  xqzt -> none.
 *
 *  6. BUILD AND RUN  (C++17, no libraries, from the project folder)
 *    g++ -std=c++17 -O2 -Iinclude src/main.cpp src/ArabiziHash.cpp
 *        src/ArabiziDistance.cpp src/Autocompleter.cpp src/ConsoleApp.cpp
 *        src/Dictionary.cpp src/SpellChecker.cpp src/SpellingNormalizer.cpp
 *        src/TextUtils.cpp -o arabizi
 *    ./arabizi                                    (Windows: arabizi.exe)
 *    ./arabizi --check tests/test_sentences.txt   (checks the file, exits)
 *  Paths are relative; data/ is also found when run from a build folder.
 *  Measured (menu 8): 476 words in 797 slots, load factor 0.597, 287
 *  collisions, 1.60 probes on average and 13 at most, 6 resizes from the
 *  initial 11 slots; the table grows again when occupancy would pass 0.6.
 *  Limitations: words with the same consonants (so2al / es2al) can be
 *  confused when one is missing from the dictionary; conjugated forms
 *  (hagi, ha3mel ...) are known only if listed; autocomplete scans the whole
 *  dictionary; starting frequencies are estimates; Arabic script and emoji
 *  are skipped.
 *
 * 7. TEAM CONTRIBUTIONS
 *
 *  Omar Gadallah:
 *  Hash table implementation, hash function, resizing,
 *  deletion, statistics and autocomplete (F2, F6).
 *
 *  Nasser Hagras:
 *  Spelling normalization, spelling variants,
 *  edit distance and suggestion ranking (F3, F5).
 *
 *  Ahmad Fahim:
 *  Dictionary preparation, sentence checking,
 *  learning features and console interface (F1, F4, F7, F8).
 *
 *  All team members:
 *  Testing, debugging, documentation and final integration.
 * =============================================================================
 */

#include "ConsoleApp.h"
#include "Dictionary.h"
#include "TextUtils.h"

#include <iostream>
#include <string>
#include <vector>
using namespace std;

namespace
{

    const char *const kDefaultDictionaryPath = "data/dictionary.txt";

    void printUsage(const char *program)
    {
        cout << "Usage:\n"
             << "  " << program << "                         interactive menu, default dictionary\n"
             << "  " << program << " <dictionary-file>       interactive menu, another dictionary\n"
             << "  " << program << " --check <text-file>     check every sentence of a file and exit\n"
             << "  " << program << " --help                  show this help\n"
             << "The default dictionary is " << kDefaultDictionaryPath
             << ", looked up from the current folder and up to two folders above it.\n";
    }

}

int main(int argc, char *argv[])
{
    string dictionaryPath = kDefaultDictionaryPath;
    string fileToCheck;

    for (int i = 1; i < argc; ++i)
    {
        const string arg = argv[i];
        if (arg == "--help" || arg == "-h")
        {
            printUsage(argv[0]);
            return 0;
        }
        if (arg == "--check")
        {
            if (i + 1 >= argc)
            {
                cerr << "--check needs a file name.\n";
                printUsage(argv[0]);
                return 1;
            }
            fileToCheck = argv[++i];
        }
        else if (!arg.empty() && arg[0] == '-')
        {
            cerr << "Unknown option " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
        else
        {
            dictionaryPath = arg;
        }
    }

    Dictionary dictionary;
    vector<string> warnings;
    const string resolved = textutils::resolveProjectPath(dictionaryPath);
    if (!dictionary.load(resolved, warnings))
    {
        cerr << "Cannot open the dictionary file \"" << dictionaryPath << "\".\n"
             << "Run the program from the project folder (the one containing data/), or pass the\n"
             << "dictionary path as the first argument.\n";
        return 1;
    }

    ConsoleApp app(dictionary);
    app.printLoadReport(warnings);
    if (!fileToCheck.empty())
    {

        return app.checkFile(fileToCheck, false) ? 0 : 1;
    }
    return app.run();
}
