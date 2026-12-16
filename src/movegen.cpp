#include "movegen.hpp"
#include <utility>

namespace {
using Offset = std::pair<int, int>;
constexpr Offset knight_steps[] = {{-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
                                   {1, -2},  {1, 2},  {2, -1},  {2, 1}};
constexpr Offset king_steps[] = {{1, 0}, {-1, 0}, {0, 1},  {0, -1},
                                 {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

constexpr bool on_board(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

constexpr auto jump_table(const Offset (&steps)[8]) {
    std::array<Bitboard, 64> masks{};
    for (int from = 0; from < 64; ++from) {
        for (auto [df, dr] : steps) {
            int file = from % 8 + df, rank = from / 8 + dr;
            if (on_board(file, rank)) {
                masks[from] |= square_mask(file, rank);
            }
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
        if ((piece == 'B' && !diagonal) || (piece == 'R' && diagonal)) {
            continue;
        }
        int file = from % 8 + df, rank = from / 8 + dr;
        while (on_board(file, rank)) {
            const auto target = square_mask(file, rank);
            mask |= target;
            if (target & occupied) {
                break;
            }
            file += df;
            rank += dr;
        }
    }
    return mask;
}

void pawn_moves(std::vector<Move>& moves, int from, Color turn, Bitboard occupied,
                Bitboard enemies) {
    const int file = from % 8, rank = from / 8;
    // Promotions are generated separately from ordinary moves.
    if (rank == 0 || rank == 7) {
        return;
    }
    const int step = turn == Color::White ? 1 : -1;
    const int next = rank + step;
    if (next == 0 || next == 7) {
        return;
    }
    if (!(occupied & square_mask(file, next))) {
        moves.push_back({from, square(file, next)});
        const int home = turn == Color::White ? 1 : 6;
        if (rank == home && !(occupied & square_mask(file, next + step))) {
            moves.push_back(
                {from, square(file, next + step), Promotion::None, MoveKind::DoublePush});
        }
    }
    for (int target_file : {file - 1, file + 1}) {
        if (on_board(target_file, next) && (enemies & square_mask(target_file, next))) {
            moves.push_back({from, square(target_file, next)});
        }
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
        if (!(friendly & (Bitboard{1} << from))) {
            continue;
        }
        char piece = position.piece_at(from % 8, from / 8);
        if (!white) {
            piece = static_cast<char>(piece - 'a' + 'A');
        }
        if (piece == 'P') {
            pawn_moves(moves, from, position.turn, occupied, enemy & ~enemy_king);
            continue;
        }
        Bitboard targets;
        if (piece == 'N') {
            targets = knights[from];
        } else if (piece == 'K') {
            targets = kings[from];
        } else {
            targets = sliding_attacks(from, piece, occupied);
        }
        targets &= ~(friendly | enemy_king);
        for (int to = 0; to < 64; ++to) {
            if (targets & (Bitboard{1} << to)) {
                moves.push_back({from, to});
            }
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
        if (on_board(file, pawn_rank) && (pieces('P') & square_mask(file, pawn_rank))) {
            return true;
        }
    }
    if ((knights[target] & pieces('N')) || (kings[target] & pieces('K'))) {
        return true;
    }
    const auto occupied = pos.occupancy(Color::White) | pos.occupancy(Color::Black);
    return (sliding_attacks(target, 'R', occupied) & (pieces('R') | pieces('Q'))) ||
           (sliding_attacks(target, 'B', occupied) & (pieces('B') | pieces('Q')));
}

namespace {
void add_promotions(const Position& position, std::vector<Move>& candidates) {
    const bool white = position.turn == Color::White;
    const Color enemy = opposite(position.turn);
    const int last = white ? 7 : 0;
    const int pawn_rank = white ? 6 : 1;
    const char pawn = white ? 'P' : 'p';
    const auto enemy_targets =
        position.occupancy(enemy) & ~position.pieces[Position::symbols.find(white ? 'k' : 'K')];
    for (int file = 0; file < 8; ++file) {
        if (position.piece_at(file, pawn_rank) != pawn) {
            continue;
        }
        for (int dest : {file - 1, file, file + 1}) {
            if (!on_board(dest, last)) {
                continue;
            }
            const bool valid = dest == file ? position.piece_at(dest, last) == '.'
                                            : (enemy_targets & square_mask(dest, last)) != 0;
            if (!valid) {
                continue;
            }
            for (Promotion p :
                 {Promotion::Knight, Promotion::Bishop, Promotion::Rook, Promotion::Queen}) {
                candidates.push_back({square(file, pawn_rank), square(dest, last), p});
            }
        }
    }
}

void add_en_passant(const Position& position, std::vector<Move>& candidates) {
    const bool white = position.turn == Color::White;
    const char pawn = white ? 'P' : 'p';
    if (!position.en_passant) {
        return;
    }
    const int to = *position.en_passant;
    const int file = to % 8, rank = white ? 4 : 3;
    if (position.piece_at(file, to / 8) == '.' &&
        position.piece_at(file, rank) == (white ? 'p' : 'P')) {
        for (int from : {file - 1, file + 1}) {
            if (on_board(from, rank) && position.piece_at(from, rank) == pawn) {
                candidates.push_back(
                    {square(from, rank), to, Promotion::None, MoveKind::EnPassant});
            }
        }
    }
}

void add_castling(const Position& position, int original_square, std::vector<Move>& candidates) {
    const bool white = position.turn == Color::White;
    const Color enemy = opposite(position.turn);
    const int home = white ? 0 : 7;
    if (original_square == square(4, home) && position.castling &&
        !is_square_attacked(position, original_square, enemy)) {
        for (bool kingside : {true, false}) {
            const unsigned right = kingside ? (white ? WhiteKingSide : BlackKingSide)
                                            : (white ? WhiteQueenSide : BlackQueenSide);
            const int transit = kingside ? 5 : 3, dest = kingside ? 6 : 2;
            if (!(position.castling & right)) {
                continue;
            }
            if (position.piece_at(kingside ? 7 : 0, home) != (white ? 'R' : 'r')) {
                continue;
            }
            if (position.piece_at(transit, home) != '.' || position.piece_at(dest, home) != '.') {
                continue;
            }
            if (!kingside && position.piece_at(1, home) != '.') {
                continue;
            }
            // The shared legality filter checks the destination after moving the king and rook.
            if (is_square_attacked(position, square(transit, home), enemy)) {
                continue;
            }
            candidates.push_back(
                {original_square, square(dest, home), Promotion::None, MoveKind::Castle});
        }
    }
}
} // namespace

std::vector<Move> legal_moves(Position position) {
    const auto king =
        position.pieces[Position::symbols.find(position.turn == Color::White ? 'K' : 'k')];
    if (!king || (king & (king - 1))) {
        return {};
    }
    int original_square = 0;
    while (!(king & (Bitboard{1} << original_square))) {
        ++original_square;
    }

    auto candidates = ordinary_moves(position);

    add_promotions(position, candidates);
    add_en_passant(position, candidates);
    add_castling(position, original_square, candidates);
    std::vector<Move> legal;
    for (Move move : candidates) {
        const int king_square = move.from == original_square ? move.to : original_square;
        const Undo undo = make_move(position, move);
        if (!is_square_attacked(position, king_square, position.turn)) {
            legal.push_back(move);
        }
        unmake_move(position, move, undo);
    }
    return legal;
}
