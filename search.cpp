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

static SearchResult search(Position& position, int depth, int ply, int alpha, int beta, SearchMode mode) {
    const auto moves = legal_moves(position);
    if (moves.empty()) return {in_check(position) ? -100000 + ply : 0, {}};
    if (depth == 0) return {material(position), {}};
    SearchResult best{-100001, {}};
    for (Move move : moves) {
        const Undo undo = make_move(position, move);
        const auto child = search(position, depth - 1, ply + 1, -beta, -alpha, mode);
        unmake_move(position, move, undo);
        best.nodes += child.nodes;
        const int score = -child.score;
        if (score > best.score) {
            best.score = score;
            best.best = move;
        }
        if (mode == SearchMode::AlphaBeta) {
            if (score >= beta) break;
            if (score > alpha) alpha = score;
        }
    }
    return best;
}

SearchResult negamax(Position& position, int depth, SearchMode mode) {
    return search(position, depth, 0, -100001, 100001, mode);
}
