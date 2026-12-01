#include "ArabiziHash.h"

using namespace std;

namespace {

const uint64_t kBase = 41;
const uint64_t kGoldenRatio64 = 0x9E3779B97F4A7C15ULL;

uint64_t characterCode(char c) {
    if (c >= 'a' && c <= 'z') return static_cast<uint64_t>(c - 'a') + 1;
    if (c >= 'A' && c <= 'Z') return static_cast<uint64_t>(c - 'A') + 1;
    if (c >= '0' && c <= '9') return static_cast<uint64_t>(c - '0') + 27;
    return 37;
}

}

uint64_t arabiziHash(const string& key) {
    uint64_t h = 0;
    for (char c : key) {
        h = h * kBase + characterCode(c);
    }
    h ^= h >> 31;
    h *= kGoldenRatio64;
    h ^= h >> 29;
    return h;
}
