#pragma once
#include "position.hpp"
#include <vector>

Bitboard knight_attacks(int from);
std::vector<Move> ordinary_moves(const Position& position);
bool is_square_attacked(const Position& position, int target, Color attacker);
std::vector<Move> legal_moves(Position position);
