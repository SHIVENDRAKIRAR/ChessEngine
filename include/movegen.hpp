#pragma once
#include "position.hpp"
#include <vector>

Bitboard knight_attacks(int from);
// Excludes promotions, en passant, castling and king-safety filtering.
std::vector<Move> ordinary_moves(const Position& position);
bool is_square_attacked(const Position& position, int target, Color attacker);
std::vector<Move> legal_moves(Position position);
