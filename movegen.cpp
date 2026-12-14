#include "movegen.hpp"
#include <utility>

namespace {
using Offset = std::pair<int, int>;
constexpr Offset knight_steps[] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
constexpr Offset king_steps[] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};

constexpr bool on_board(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

constexpr auto jump_table(const Offset (&steps)[8]) {
    std::array<Bitboard, 64> masks{};
    for (int from = 0; from < 64; ++from) {
        for (auto [df, dr] : steps) {
            int file = from % 8 + df, rank = from / 8 + dr;
            if (on_board(file, rank)) masks[from] |= square_mask(file, rank);
        }
    }
    return masks;
}
constexpr auto knights = jump_table(knight_steps);
constexpr auto kings = jump_table(king_steps);

Bitboard sliding_attacks(int from, char piece, Bitboard occupied) {
    Bitboard mask = 0;
    for (auto [df, dr] : king_steps) {
        const bool diagonal = df != 0 && dr != 0;
        if ((piece == 'B' && !diagonal) || (piece == 'R' && diagonal)) continue;
        int file = from % 8 + df, rank = from / 8 + dr;
        while (on_board(file, rank)) {
            const auto target = square_mask(file, rank);
            mask |= target;
            if (target & occupied) break;
            file += df;
            rank += dr;
        }
    }
    return mask;
}

void pawn_moves(std::vector<Move>& moves, int from, Color turn, Bitboard occupied, Bitboard enemies) {
    const int file = from % 8, rank = from / 8;
    // Back-rank arrivals require a promotion, handled in the special-moves milestone.
    if (rank == 0 || rank == 7) return;
    const int step = turn == Color::White ? 1 : -1;
    const int next = rank + step;
    if (next == 0 || next == 7) return;
    if (!(occupied & square_mask(file, next))) {
        moves.push_back({from, square(file, next)});
        const int home = turn == Color::White ? 1 : 6;
        if (rank == home && !(occupied & square_mask(file, next + step)))
            moves.push_back({from, square(file, next + step), Promotion::None, MoveKind::DoublePush});
    }
    for (int target_file : {file - 1, file + 1}) {
        if (on_board(target_file, next) && (enemies & square_mask(target_file, next)))
            moves.push_back({from, square(target_file, next)});
    }
}
} // namespace

Bitboard knight_attacks(int from) {
    return knights[from];
}

std::vector<Move> ordinary_moves(const Position& position) {
    std::vector<Move> moves;
    const bool white = position.turn == Color::White;
    const auto friendly = position.occupancy(position.turn);
    const auto enemy = position.occupancy(white ? Color::Black : Color::White);
    const auto occupied = friendly | enemy;
    const auto enemy_king = position.pieces[Position::symbols.find(white ? 'k' : 'K')];
    for (int from = 0; from < 64; ++from) {
        if (!(friendly & (Bitboard{1} << from))) continue;
        char piece = position.piece_at(from % 8, from / 8);
        if (!white) piece = static_cast<char>(piece - 'a' + 'A');
        if (piece == 'P') {
            pawn_moves(moves, from, position.turn, occupied, enemy & ~enemy_king);
            continue;
        }
        Bitboard targets;
        if (piece == 'N') targets = knights[from];
        else if (piece == 'K') targets = kings[from];
        else targets = sliding_attacks(from, piece, occupied);
        targets &= ~(friendly | enemy_king);
        for (int to = 0; to < 64; ++to) {
            if (targets & (Bitboard{1} << to)) moves.push_back({from, to});
        }
    }
    return moves;
}

bool is_square_attacked(const Position& pos, int target, Color attacker) {
    const bool white = attacker == Color::White;
    const auto pieces = [&](char symbol) {
        return pos.pieces[Position::symbols.find(symbol) + (white ? 0 : 6)];
    };
    const int pawn_rank = target / 8 + (white ? -1 : 1);
    for (int file : {target % 8 - 1, target % 8 + 1}) {
        if (on_board(file, pawn_rank) && (pieces('P') & square_mask(file, pawn_rank))) return true;
    }
    if ((knights[target] & pieces('N')) || (kings[target] & pieces('K'))) return true;
    const auto occupied = pos.occupancy(Color::White) | pos.occupancy(Color::Black);
    return (sliding_attacks(target, 'R', occupied) & (pieces('R') | pieces('Q'))) ||
           (sliding_attacks(target, 'B', occupied) & (pieces('B') | pieces('Q')));
}

std::vector<Move> legal_moves(Position position) {
    const auto king = position.pieces[Position::symbols.find(position.turn == Color::White ? 'K' : 'k')];
    if (!king || (king & (king - 1))) return {};
    int original_square = 0;
    while (!(king & (Bitboard{1} << original_square))) ++original_square;

    std::vector<Move> legal;
    for (Move move : ordinary_moves(position)) {
        const int king_square = move.from == original_square ? move.to : original_square;
        const Undo undo = make_move(position, move);
        if (!is_square_attacked(position, king_square, position.turn)) legal.push_back(move);
        unmake_move(position, move, undo);
    }
    return legal;
}
