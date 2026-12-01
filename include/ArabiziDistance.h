#ifndef ARABIZI_DISTANCE_H
#define ARABIZI_DISTANCE_H

#include <string>

using namespace std;

class ArabiziDistance {
public:

    static double between(const string& a, const string& b, double cutoff);

    static double substitutionCost(char a, char b);
    static double insertDeleteCost(char c);
    static bool keyboardNeighbours(char a, char b);
};

#endif
