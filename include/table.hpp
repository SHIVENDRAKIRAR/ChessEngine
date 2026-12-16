#pragma once
#include "position.hpp"
#include <vector>

enum class Bound { Exact, Lower, Upper };

struct TableStats {
    std::uint64_t probes = 0, hits = 0, cutoffs = 0;
};

struct TableEntry {
    std::uint64_t key = 0;
    int depth = -1, score = 0;
    Bound bound = Bound::Exact;
    std::optional<Move> best;
};

class TranspositionTable {
    std::vector<TableEntry> slots;

    // Convert between root-relative and position-relative mate distances.
    static int adjust_mate(int score, int distance) {
        if (score > 90000) {
            return score + distance;
        }
        if (score < -90000) {
            return score - distance;
        }
        return score;
    }

  public:
    static constexpr std::size_t default_capacity = 65536;
    TableStats stats;

    explicit TranspositionTable(std::size_t capacity = default_capacity)
        : slots(capacity ? capacity : 1) {}

    std::optional<TableEntry> probe(std::uint64_t key, int depth, int ply, int alpha, int beta) {
        ++stats.probes;
        auto entry = slots[key % slots.size()];
        if (entry.depth < 0 || entry.key != key) {
            return {};
        }
        ++stats.hits;
        // A different horizon may have a different evaluation.
        if (entry.depth != depth) {
            return {};
        }
        entry.score = adjust_mate(entry.score, -ply);
        if (entry.bound == Bound::Lower && entry.score < beta) {
            return {};
        }
        if (entry.bound == Bound::Upper && entry.score > alpha) {
            return {};
        }
        ++stats.cutoffs;
        return entry;
    }

    void store(std::uint64_t key, int depth, int ply, int score, Bound bound,
               std::optional<Move> best) {
        auto& slot = slots[key % slots.size()];
        if (slot.key == key && slot.depth > depth) {
            return;
        }
        slot = {key, depth, adjust_mate(score, ply), bound, best};
    }
};
