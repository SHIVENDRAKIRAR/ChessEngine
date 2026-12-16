#pragma once
#include "position.hpp"
#include "table.hpp"

struct SearchResult {
    int score;
    std::optional<Move> best;
    std::uint64_t nodes = 1;
    TableStats table{};
};

bool in_check(const Position& position);
enum class SearchMode { Plain, AlphaBeta, Ordered, Cached };
SearchResult negamax(Position& position, int depth, SearchMode mode = SearchMode::Cached);
