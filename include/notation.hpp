#pragma once
#include "position.hpp"

// Coordinate notation, including the optional promotion suffix (e.g. e7e8q).
std::string move_text(Move move);
std::string fen_text(const Position& position);
