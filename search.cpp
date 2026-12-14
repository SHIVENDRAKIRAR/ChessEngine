#include "search.hpp"

bool in_check(const Position& pos) {
    const bool white = pos.turn == Color::White;
    const auto king = pos.pieces[Position::symbols.find(white ? 'K' : 'k')];
    for (int sq = 0; sq < 64; ++sq)
        if (king & (Bitboard{1} << sq))
            return is_square_attacked(pos, sq, white ? Color::Black : Color::White);
    return false;
}

static int material(const Position& pos) {
    constexpr int values[] = {100, 320, 330, 500, 900, 0};
    int score = 0;
    for (int i = 0; i < 12; ++i) {
        const int value = i < 6 ? values[i] : -values[i - 6];
        for (auto bits = pos.pieces[i]; bits; bits &= bits - 1) score += value;
    }
    return pos.turn == Color::White ? score : -score;
}

SearchResult negamax(Position& position, int depth, int ply) {
    const auto moves = legal_moves(position);
    if (moves.empty()) return {in_check(position) ? -100000 + ply : 0, {}};
    if (depth == 0) return {material(position), {}};
    SearchResult best{-100001, {}};
    for (Move move : moves) {
        const Undo undo = make_move(position, move);
        const int score = -negamax(position, depth - 1, ply + 1).score;
        unmake_move(position, move, undo);
        if (score > best.score) best = {score, move};
    }
    return best;
}
