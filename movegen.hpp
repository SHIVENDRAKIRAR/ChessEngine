#pragma once
#include "position.hpp"
#include <vector>

Bitboard knight_attacks(int from);
std::vector<Move> ordinary_moves(const Position& position);
