#pragma once
#include "movegen.hpp"

struct SearchResult {
    int score;
    std::optional<Move> best;
    std::uint64_t nodes = 1;
};

bool in_check(const Position& position);
enum class SearchMode { Plain, AlphaBeta, Ordered };
SearchResult negamax(Position& position, int depth, SearchMode mode = SearchMode::Ordered);
