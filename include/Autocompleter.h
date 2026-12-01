#ifndef ARABIZI_AUTOCOMPLETER_H
#define ARABIZI_AUTOCOMPLETER_H

#include "Dictionary.h"

#include <string>
#include <vector>

using namespace std;

struct Completion {
    string word;
    long frequency = 0;
    bool soundAlike = false;
};

class Autocompleter {
public:
    static const size_t kMinPrefixLength = 2;
    static const size_t kMaxResults = 5;

    explicit Autocompleter(const Dictionary& dictionary);

    vector<Completion> complete(const string& prefix) const;

private:
    const Dictionary& dictionary_;
};

#endif
