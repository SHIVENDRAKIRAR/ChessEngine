#include "search.hpp"
#include "movegen.hpp"
#include <algorithm>

bool in_check(const Position& pos) {
    const bool white = pos.turn == Color::White;
    const auto king = pos.pieces[Position::symbols.find(white ? 'K' : 'k')];
    for (int sq = 0; sq < 64; ++sq) {
        if (king & (Bitboard{1} << sq)) {
            return is_square_attacked(pos, sq, white ? Color::Black : Color::White);
        }
    }
    return false;
}

static int evaluate(const Position& pos) {
    constexpr int values[] = {100, 320, 330, 500, 900, 0};
    int score = 0;
    for (int i = 0; i < 12; ++i) {
        const int value = i < 6 ? values[i] : -values[i - 6];
        for (auto bits = pos.pieces[i]; bits; bits &= bits - 1) {
            score += value;
        }
    }
    // Small centipawn bonuses break material ties in quiet openings.
    for (Color side : {Color::White, Color::Black}) {
        const bool white = side == Color::White;
        const int offset = white ? 0 : 6;
        const int home = white ? 0 : 7;
        const Bitboard home_rank = Bitboard{255} << (8 * home);
        const Bitboard minors = pos.pieces[offset + 1] | pos.pieces[offset + 2];
        int bonus = 0;
        for (auto bits = minors & ~home_rank; bits; bits &= bits - 1) {
            bonus += 12;
        }
        const Bitboard rim = 0x8181818181818181ULL;
        for (auto bits = pos.pieces[offset + 1] & rim; bits; bits &= bits - 1) {
            bonus -= 8;
        }
        const Bitboard center =
            square_mask(3, 3) | square_mask(4, 3) | square_mask(3, 4) | square_mask(4, 4);
        for (auto bits = pos.pieces[offset] & center; bits; bits &= bits - 1) {
            bonus += 16;
        }
        score += white ? bonus : -bonus;
    }
    return pos.turn == Color::White ? score : -score;
}

static int capture_priority(const Position& position, Move move) {
    const char victim =
        move.kind == MoveKind::EnPassant ? 'P' : position.piece_at(move.to % 8, move.to / 8);
    if (victim == '.') {
        return 0;
    }
    const char attacker = position.piece_at(move.from % 8, move.from / 8);
    const int victim_rank = Position::symbols.find(victim) % 6;
    const int attacker_rank = Position::symbols.find(attacker) % 6;
    return (victim_rank + 1) * 8 - attacker_rank;
}

static SearchResult search(Position& position, int depth, int ply, int alpha, int beta,
                           SearchMode mode, TranspositionTable* table) {
    const int original_alpha = alpha;
    if (table) {
        auto hit = table->probe(position.key, depth, ply, alpha, beta);
        if (hit) {
            return {hit->score, hit->best};
        }
    }
    auto moves = legal_moves(position);
    if (moves.empty() || depth == 0) {
        int score = 0;
        if (!moves.empty()) {
            score = evaluate(position);
        } else if (in_check(position)) {
            score = -100000 + ply;
        }
        if (table) {
            table->store(position.key, depth, ply, score, Bound::Exact, {});
        }
        return {score, {}};
    }
    if (mode == SearchMode::Ordered || mode == SearchMode::Cached) {
        std::stable_sort(moves.begin(), moves.end(), [&](Move a, Move b) {
            return capture_priority(position, a) > capture_priority(position, b);
        });
    }
    SearchResult best{-100001, {}};
    for (Move move : moves) {
        const Undo undo = make_move(position, move);
        const auto child = search(position, depth - 1, ply + 1, -beta, -alpha, mode, table);
        unmake_move(position, move, undo);
        best.nodes += child.nodes;
        const int score = -child.score;
        if (score > best.score) {
            best.score = score;
            best.best = move;
        }
        if (mode != SearchMode::Plain) {
            if (score >= beta) {
                break;
            }
            if (score > alpha) {
                alpha = score;
            }
        }
    }
    if (table) {
        Bound bound = Bound::Exact;
        if (best.score <= original_alpha) {
            bound = Bound::Upper;
        } else if (best.score >= beta) {
            bound = Bound::Lower;
        }
        table->store(position.key, depth, ply, best.score, bound, best.best);
    }
    return best;
}

SearchResult negamax(Position& position, int depth, SearchMode mode) {
    if (mode != SearchMode::Cached) {
        return search(position, depth, 0, -100001, 100001, mode, nullptr);
    }
    TranspositionTable table;
    auto result = search(position, depth, 0, -100001, 100001, mode, &table);
    result.table = table.stats;
    return result;
}
