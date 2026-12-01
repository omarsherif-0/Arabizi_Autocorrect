#include "ArabiziDistance.h"

#include <vector>

using namespace std;

namespace {

const double kTranspositionCost = 0.70;
const double kSilentFinalHCost = 0.40;

bool isVowelLike(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }

bool isAinOrHamza(char c) { return c == '3' || c == '2'; }

bool samePair(char a, char b, char x, char y) { return (a == x && b == y) || (a == y && b == x); }

bool keyPosition(char c, double& row, double& column) {
    static const char* const rows[] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"};
    static const double offsets[] = {0.0, 0.5, 0.75, 1.25};
    for (int r = 0; r < 4; ++r) {
        for (int k = 0; rows[r][k] != '\0'; ++k) {
            if (rows[r][k] == c) {
                row = r;
                column = k + offsets[r];
                return true;
            }
        }
    }
    return false;
}

double minimum3(double a, double b, double c) {
    double m = a < b ? a : b;
    return m < c ? m : c;
}

}

bool ArabiziDistance::keyboardNeighbours(char a, char b) {
    double ra = 0, ca = 0, rb = 0, cb = 0;
    if (!keyPosition(a, ra, ca) || !keyPosition(b, rb, cb)) return false;
    const double dr = ra > rb ? ra - rb : rb - ra;
    const double dc = ca > cb ? ca - cb : cb - ca;
    return dr <= 1.0 && dc <= 1.0 && !(dr == 0.0 && dc == 0.0);
}

double ArabiziDistance::substitutionCost(char a, char b) {
    if (a == b) return 0.0;
    if (samePair(a, b, 'i', 'y')) return 0.10;
    if (samePair(a, b, 'o', 'u')) return 0.20;
    if (samePair(a, b, 'e', 'i')) return 0.25;
    if (isVowelLike(a) && isVowelLike(b)) return 0.30;
    if ((isAinOrHamza(a) && isVowelLike(b)) || (isAinOrHamza(b) && isVowelLike(a))) return 0.30;
    if (keyboardNeighbours(a, b)) return 0.70;
    return 1.0;
}

double ArabiziDistance::insertDeleteCost(char c) {
    if (isAinOrHamza(c)) return 0.30;
    if (isVowelLike(c)) return 0.35;
    return 1.0;
}

double ArabiziDistance::between(const string& a, const string& b, double cutoff) {
    const size_t n = a.size();
    const size_t m = b.size();

    auto edgeCost = [](const string& s, size_t position) {
        const char c = s[position - 1];
        if (c == 'h' && position == s.size() && position >= 2 && isVowelLike(s[position - 2])) {
            return kSilentFinalHCost;
        }
        return insertDeleteCost(c);
    };

    vector<double> twoBack(m + 1, 0.0), previous(m + 1, 0.0), current(m + 1, 0.0);
    previous[0] = 0.0;
    for (size_t j = 1; j <= m; ++j) previous[j] = previous[j - 1] + edgeCost(b, j);
    double previousRowMinimum = 0.0;

    for (size_t i = 1; i <= n; ++i) {
        const double deleteCost = edgeCost(a, i);
        current[0] = previous[0] + deleteCost;
        double rowMinimum = current[0];
        for (size_t j = 1; j <= m; ++j) {
            double best = minimum3(previous[j] + deleteCost,
                                   current[j - 1] + edgeCost(b, j),
                                   previous[j - 1] + substitutionCost(a[i - 1], b[j - 1]));
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && a[i - 1] != b[j - 1]) {
                const double swapped = twoBack[j - 2] + kTranspositionCost;
                if (swapped < best) best = swapped;
            }
            current[j] = best;
            if (best < rowMinimum) rowMinimum = best;
        }

        const double lowerBound = minimum3(rowMinimum, previousRowMinimum + kTranspositionCost, rowMinimum);
        if (lowerBound > cutoff) return lowerBound;
        previousRowMinimum = rowMinimum;
        twoBack.swap(previous);
        previous.swap(current);
    }
    return previous[m];
}
