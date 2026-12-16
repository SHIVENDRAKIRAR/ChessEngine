#include "perft.hpp"
#include "movegen.hpp"

std::uint64_t perft(Position& position, unsigned depth) {
    if (depth == 0) {
        return 1;
    }
    const auto moves = legal_moves(position);
    if (depth == 1) {
        return moves.size();
    }
    std::uint64_t total = 0;
    for (Move move : moves) {
        const Undo undo = make_move(position, move);
        total += perft(position, depth - 1);
        unmake_move(position, move, undo);
    }
    return total;
}
