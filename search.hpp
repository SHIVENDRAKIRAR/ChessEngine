#pragma once
#include "movegen.hpp"

struct SearchResult {
    int score;
    std::optional<Move> best;
};

bool in_check(const Position& position);
SearchResult negamax(Position& position, int depth, int ply = 0);
