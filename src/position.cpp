#include "position.hpp"
#include "movegen.hpp"
#include <charconv>
#include <sstream>

namespace {
// SplitMix64, with fixed seed and table order across compilers.
constexpr auto make_keys() {
    std::array<std::uint64_t, 12 * 64 + 1 + 4 + 8> table{};
    std::uint64_t seed = 0x4348455353ULL;
    for (auto& entry : table) {
        auto z = (seed += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        entry = z ^ (z >> 31);
    }
    return table;
}

constexpr auto keys = make_keys();
constexpr int side_index = 12 * 64;

std::uint64_t piece_key(char piece, int sq) {
    return keys[64 * Position::symbols.find(piece) + sq];
}

bool can_capture_ep(const Position& pos) {
    if (!pos.en_passant) {
        return false;
    }
    const int to = *pos.en_passant, file = to % 8;
    const bool white = pos.turn == Color::White;
    const int rank = white ? 4 : 3;
    const char pawn = white ? 'P' : 'p', victim = white ? 'p' : 'P';
    if (pos.piece_at(file, rank) != victim || pos.piece_at(file, to / 8) != '.') {
        return false;
    }
    for (int from : {file - 1, file + 1}) {
        if (from < 0 || from > 7 || pos.piece_at(from, rank) != pawn) {
            continue;
        }
        // Both pawns leave the rank. Check the resulting attack lines without
        // calling make_move, which itself needs the en passant hash.
        Position after = pos;
        after.pieces[Position::symbols.find(pawn)] ^= square_mask(from, rank) | (Bitboard{1} << to);
        after.pieces[Position::symbols.find(victim)] ^= square_mask(file, rank);
        const auto king = after.pieces[Position::symbols.find(white ? 'K' : 'k')];
        for (int sq = 0; sq < 64; ++sq) {
            if ((king & (Bitboard{1} << sq)) &&
                !is_square_attacked(after, sq, white ? Color::Black : Color::White)) {
                return true;
            }
        }
    }
    return false;
}

std::uint64_t state_key(const Position& pos) {
    std::uint64_t key = pos.turn == Color::Black ? keys[side_index] : 0;
    for (int bit = 0; bit < 4; ++bit) {
        if (pos.castling & (1u << bit)) {
            key ^= keys[side_index + 1 + bit];
        }
    }
    if (can_capture_ep(pos)) {
        key ^= keys[side_index + 5 + *pos.en_passant % 8];
    }
    return key;
}
} // namespace

std::uint64_t recompute_key(const Position& pos) {
    auto key = state_key(pos);
    for (int sq = 0; sq < 64; ++sq) {
        const char piece = pos.piece_at(sq % 8, sq / 8);
        if (piece != '.') {
            key ^= piece_key(piece, sq);
        }
    }
    return key;
}

Bitboard Position::occupancy(Color side) const {
    const int first = side == Color::White ? 0 : 6;
    Bitboard result = 0;
    for (int i = first; i < first + 6; ++i) {
        result |= pieces[i];
    }
    return result;
}

Position Position::starting() {
    Position position;
    position.castling = WhiteKingSide | WhiteQueenSide | BlackKingSide | BlackQueenSide;
    constexpr std::string_view white_back_rank = "RNBQKBNR";
    constexpr std::string_view black_back_rank = "rnbqkbnr";

    for (int file = 0; file < 8; ++file) {
        position.pieces[symbols.find(white_back_rank[file])] |= square_mask(file, 0);
        position.pieces[symbols.find('P')] |= square_mask(file, 1);
        position.pieces[symbols.find('p')] |= square_mask(file, 6);
        position.pieces[symbols.find(black_back_rank[file])] |= square_mask(file, 7);
    }
    position.key = recompute_key(position);
    return position;
}

char Position::piece_at(int file, int rank) const {
    const Bitboard mask = square_mask(file, rank);
    for (std::size_t piece = 0; piece < pieces.size(); ++piece) {
        if (pieces[piece] & mask) {
            return symbols[piece];
        }
    }
    return '.';
}

std::optional<int> parse_square(std::string_view name) {
    if (name.size() != 2 || name[0] < 'a' || name[0] > 'h' || name[1] < '1' || name[1] > '8') {
        return std::nullopt;
    }
    return square(name[0] - 'a', name[1] - '1');
}

static bool parse_counter(std::string_view field, unsigned& value) {
    const char* end = field.data() + field.size();
    const auto result = std::from_chars(field.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

std::optional<Position> parse_fen(const std::string& fen) {
    std::istringstream input(fen);
    std::string board, turn, rights, target, halfmove, fullmove, extra;
    if (!(input >> board >> turn >> rights >> target >> halfmove >> fullmove) || input >> extra) {
        return std::nullopt;
    }

    Position position;
    int rank = 7;
    int file = 0;
    bool previous_digit = false;
    for (char c : board) {
        if (c == '/') {
            if (file != 8 || rank == 0) {
                return std::nullopt;
            }
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (previous_digit || file > 8) {
                return std::nullopt;
            }
        } else {
            const auto piece = Position::symbols.find(c);
            if (piece == std::string_view::npos || file >= 8) {
                return std::nullopt;
            }
            position.pieces[piece] |= square_mask(file, rank);
            ++file;
        }
        previous_digit = c >= '1' && c <= '8';
    }
    if (rank != 0 || file != 8) {
        return std::nullopt;
    }
    if (turn == "b") {
        position.turn = Color::Black;
    } else if (turn != "w") {
        return std::nullopt;
    }

    constexpr std::string_view flags = "KQkq";
    if (rights != "-") {
        for (char c : rights) {
            const auto index = flags.find(c);
            if (index == std::string_view::npos) {
                return std::nullopt;
            }
            const unsigned bit = 1u << index;
            if (position.castling & bit) {
                return std::nullopt;
            }
            position.castling |= bit;
        }
    }
    if (target != "-") {
        position.en_passant = parse_square(target);
        const char expected_rank = position.turn == Color::White ? '6' : '3';
        if (!position.en_passant || target[1] != expected_rank) {
            return std::nullopt;
        }
    }
    if (!parse_counter(halfmove, position.halfmove_clock) ||
        !parse_counter(fullmove, position.fullmove_number) || position.fullmove_number == 0) {
        return std::nullopt;
    }
    position.key = recompute_key(position);
    return position;
}

namespace {
unsigned rights_lost(char piece, int location) {
    switch (piece) {
    case 'K':
        return WhiteKingSide | WhiteQueenSide;
    case 'k':
        return BlackKingSide | BlackQueenSide;
    case 'R':
        if (location == square(0, 0)) {
            return WhiteQueenSide;
        }
        if (location == square(7, 0)) {
            return WhiteKingSide;
        }
        break;
    case 'r':
        if (location == square(0, 7)) {
            return BlackQueenSide;
        }
        if (location == square(7, 7)) {
            return BlackKingSide;
        }
        break;
    }
    return 0;
}

char arrival_piece(char moving, Promotion promotion) {
    if (promotion == Promotion::None) {
        return moving;
    }
    const char symbol = promotion_symbol(promotion);
    return moving == 'P' ? static_cast<char>(symbol - 'a' + 'A') : symbol;
}

void toggle_castling_rook(Position& pos, Move move, char king) {
    const int rank = move.from / 8;
    const bool kingside = move.to > move.from;
    pos.pieces[Position::symbols.find(king == 'K' ? 'R' : 'r')] ^=
        square_mask(kingside ? 7 : 0, rank) | square_mask(kingside ? 5 : 3, rank);
}
} // namespace

Undo make_move(Position& pos, Move move) {
    const char moving = pos.piece_at(move.from % 8, move.from / 8);
    const int capture_square =
        move.kind == MoveKind::EnPassant ? square(move.to % 8, move.from / 8) : move.to;
    const char captured = pos.piece_at(capture_square % 8, capture_square / 8);
    const Undo undo{moving,         captured,           capture_square,      pos.castling,
                    pos.en_passant, pos.halfmove_clock, pos.fullmove_number, pos.key};
    const char arriving = arrival_piece(moving, move.promotion);
    pos.key ^= state_key(pos) ^ piece_key(moving, move.from) ^ piece_key(arriving, move.to);
    if (captured != '.') {
        pos.key ^= piece_key(captured, capture_square);
    }
    if (move.kind == MoveKind::Castle) {
        const bool kingside = move.to > move.from;
        const int rank = move.from / 8;
        const char rook = moving == 'K' ? 'R' : 'r';
        pos.key ^= piece_key(rook, square(kingside ? 7 : 0, rank)) ^
                   piece_key(rook, square(kingside ? 5 : 3, rank));
    }
    auto& pieces = pos.pieces[Position::symbols.find(moving)];
    pieces &= ~(Bitboard{1} << move.from);
    pos.pieces[Position::symbols.find(arriving)] |= Bitboard{1} << move.to;
    if (move.kind == MoveKind::Castle) {
        toggle_castling_rook(pos, move, moving);
    }
    if (captured != '.') {
        pos.pieces[Position::symbols.find(captured)] &= ~(Bitboard{1} << capture_square);
    }

    pos.castling &= ~(rights_lost(moving, move.from) | rights_lost(captured, move.to));
    pos.en_passant.reset();
    if (move.kind == MoveKind::DoublePush) {
        pos.en_passant = (move.from + move.to) / 2;
    }
    if (moving == 'P' || moving == 'p' || captured != '.') {
        pos.halfmove_clock = 0;
    } else {
        ++pos.halfmove_clock;
    }
    if (pos.turn == Color::Black) {
        ++pos.fullmove_number;
    }
    pos.turn = opposite(pos.turn);
    pos.key ^= state_key(pos);
    return undo;
}

void unmake_move(Position& pos, Move move, const Undo& undo) {
    auto& pieces = pos.pieces[Position::symbols.find(undo.moving_piece)];
    pos.pieces[Position::symbols.find(arrival_piece(undo.moving_piece, move.promotion))] &=
        ~(Bitboard{1} << move.to);
    if (move.kind == MoveKind::Castle) {
        toggle_castling_rook(pos, move, undo.moving_piece);
    }
    pieces |= Bitboard{1} << move.from;
    if (undo.captured_piece != '.') {
        pos.pieces[Position::symbols.find(undo.captured_piece)] |= Bitboard{1}
                                                                   << undo.captured_square;
    }
    pos.castling = undo.castling;
    pos.en_passant = undo.en_passant;
    pos.halfmove_clock = undo.halfmove_clock;
    pos.fullmove_number = undo.fullmove_number;
    pos.key = undo.previous_key;
    pos.turn = opposite(pos.turn);
}
