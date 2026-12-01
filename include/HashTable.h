#ifndef ARABIZI_HASH_TABLE_H
#define ARABIZI_HASH_TABLE_H

#include "ArabiziHash.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct HashTableStats {
    size_t entries = 0;
    size_t capacity = 0;
    size_t tombstones = 0;
    double loadFactor = 0.0;
    double occupancy = 0.0;
    size_t totalCollisions = 0;
    size_t keysDisplaced = 0;
    double averageProbes = 0.0;
    size_t maxProbes = 0;
    size_t resizeCount = 0;
    size_t cleanupCount = 0;
};

template <typename Value>
class HashTable {
public:
    static constexpr size_t kDefaultCapacity = 11;
    static constexpr double kMaxOccupancy = 0.6;

    explicit HashTable(size_t initialCapacity = kDefaultCapacity)
        : slots_(nextPrime(initialCapacity < 3 ? 3 : initialCapacity)) {}

    bool insert(const string& key, const Value& value) {
        ensureRoomForOneMore();
        const size_t cap = slots_.size();
        size_t index = homeSlot(key);
        size_t firstTombstone = kNone;

        for (size_t step = 0; step < cap; ++step) {
            const Slot& slot = slots_[index];
            if (slot.state == SlotState::Empty) break;
            if (slot.state == SlotState::Deleted) {
                if (firstTombstone == kNone) firstTombstone = index;
            } else if (slot.key == key) {
                return false;
            }
            index = (index + 1) % cap;
        }
        const size_t target = (firstTombstone != kNone) ? firstTombstone : index;
        Slot& destination = slots_[target];
        if (destination.state == SlotState::Deleted) --tombstones_;
        destination.state = SlotState::Occupied;
        destination.key = key;
        destination.value = value;
        ++count_;
        return true;
    }

    Value* find(const string& key) {
        const size_t index = locate(key, nullptr);
        return index == kNone ? nullptr : &slots_[index].value;
    }

    const Value* find(const string& key) const {
        const size_t index = locate(key, nullptr);
        return index == kNone ? nullptr : &slots_[index].value;
    }

    bool contains(const string& key) const { return locate(key, nullptr) != kNone; }

    bool remove(const string& key) {
        const size_t index = locate(key, nullptr);
        if (index == kNone) return false;
        Slot& slot = slots_[index];
        slot.state = SlotState::Deleted;
        slot.key.clear();
        slot.value = Value();
        --count_;
        ++tombstones_;
        return true;
    }

    size_t probesFor(const string& key) const {
        size_t probes = 0;
        locate(key, &probes);
        return probes;
    }

    size_t size() const { return count_; }
    size_t capacity() const { return slots_.size(); }
    bool empty() const { return count_ == 0; }

    template <typename Visitor>
    void forEach(Visitor visit) const {
        for (const Slot& slot : slots_) {
            if (slot.state == SlotState::Occupied) visit(slot.key, slot.value);
        }
    }

    HashTableStats stats() const {
        HashTableStats s;
        s.entries = count_;
        s.capacity = slots_.size();
        s.tombstones = tombstones_;
        s.loadFactor = static_cast<double>(count_) / static_cast<double>(slots_.size());
        s.occupancy = static_cast<double>(count_ + tombstones_) / static_cast<double>(slots_.size());
        s.resizeCount = resizeCount_;
        s.cleanupCount = cleanupCount_;
        size_t totalProbes = 0;
        for (const Slot& slot : slots_) {
            if (slot.state != SlotState::Occupied) continue;
            const size_t probes = probesFor(slot.key);
            totalProbes += probes;
            s.totalCollisions += probes - 1;
            if (probes > 1) ++s.keysDisplaced;
            if (probes > s.maxProbes) s.maxProbes = probes;
        }
        s.averageProbes = count_ == 0 ? 0.0 : static_cast<double>(totalProbes) / static_cast<double>(count_);
        return s;
    }

private:
    enum class SlotState : unsigned char { Empty, Occupied, Deleted };

    struct Slot {
        SlotState state = SlotState::Empty;
        string key;
        Value value{};
    };

    static constexpr size_t kNone = static_cast<size_t>(-1);

    vector<Slot> slots_;
    size_t count_ = 0;
    size_t tombstones_ = 0;
    size_t resizeCount_ = 0;
    size_t cleanupCount_ = 0;

    size_t homeSlot(const string& key) const {
        return static_cast<size_t>(arabiziHash(key) % slots_.size());
    }

    size_t locate(const string& key, size_t* probes) const {
        const size_t cap = slots_.size();
        size_t index = homeSlot(key);
        for (size_t step = 0; step < cap; ++step) {
            const Slot& slot = slots_[index];
            if (probes != nullptr) *probes = step + 1;
            if (slot.state == SlotState::Empty) return kNone;
            if (slot.state == SlotState::Occupied && slot.key == key) return index;
            index = (index + 1) % cap;
        }
        return kNone;
    }

    void ensureRoomForOneMore() {
        const double cap = static_cast<double>(slots_.size());
        if (static_cast<double>(count_ + tombstones_ + 1) <= kMaxOccupancy * cap) return;
        if (static_cast<double>(count_ + 1) <= 0.5 * kMaxOccupancy * cap) {
            rehash(slots_.size());
            ++cleanupCount_;
        } else {
            rehash(nextPrime(slots_.size() * 2 + 1));
            ++resizeCount_;
        }
    }

    void rehash(size_t newCapacity) {
        vector<Slot> old(newCapacity);
        old.swap(slots_);
        count_ = 0;
        tombstones_ = 0;
        for (Slot& slot : old) {
            if (slot.state != SlotState::Occupied) continue;

            size_t index = homeSlot(slot.key);
            while (slots_[index].state == SlotState::Occupied) index = (index + 1) % slots_.size();
            slots_[index].state = SlotState::Occupied;
            slots_[index].key.swap(slot.key);
            swap(slots_[index].value, slot.value);
            ++count_;
        }
    }

    static bool isPrime(size_t n) {
        if (n < 2) return false;
        if (n % 2 == 0) return n == 2;
        for (size_t d = 3; d * d <= n; d += 2) {
            if (n % d == 0) return false;
        }
        return true;
    }

    static size_t nextPrime(size_t n) {
        while (!isPrime(n)) ++n;
        return n;
    }
};

#endif
