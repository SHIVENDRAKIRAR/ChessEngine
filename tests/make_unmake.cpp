#include "../movegen.hpp"
#include <cassert>

bool same(const Position& a, const Position& b) {
    return a.pieces == b.pieces && a.turn == b.turn && a.castling == b.castling &&
           a.en_passant == b.en_passant && a.halfmove_clock == b.halfmove_clock &&
           a.fullmove_number == b.fullmove_number;
}

Move find_move(const Position& pos, std::string_view text) {
    for (Move m : ordinary_moves(pos))
        if (m.from == parse_square(text.substr(0, 2)) && m.to == parse_square(text.substr(2)))
            return m;
    throw "Expected move missing";
}

int main() {
    Position pos = Position::starting();
    std::vector<Position> snapshots;
    std::vector<std::pair<Move, Undo>> history;
    for (auto text : {"e2e4", "d7d5", "e4d5", "g8f6", "g1f3"}) {
        snapshots.push_back(pos);
        Move move = find_move(pos, text);
        history.emplace_back(move, make_move(pos, move));
        if (move.kind == MoveKind::DoublePush) assert(pos.en_passant == (move.from + move.to) / 2);
    }
    assert(same(pos, parse_fen("rnbqkb1r/ppp1pppp/5n2/3P4/8/5N2/PPPP1PPP/RNBQKB1R b KQkq - 2 3").value()));
    while (!history.empty()) {
        auto [move, undo] = history.back();
        unmake_move(pos, move, undo);
        assert(same(pos, snapshots.back()));
        snapshots.pop_back();
        history.pop_back();
    }

    const Position castle_test = parse_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 11 42").value();
    for (auto [text, remaining] : {std::pair{"a1a8", WhiteKingSide | BlackKingSide},
                                  std::pair{"h1h8", WhiteQueenSide | BlackQueenSide},
                                  std::pair{"e1e2", BlackKingSide | BlackQueenSide}}) {
        pos = castle_test;
        Move move = find_move(pos, text);
        Undo undo = make_move(pos, move);
        assert(pos.castling == static_cast<unsigned>(remaining));
        unmake_move(pos, move, undo);
        assert(same(pos, castle_test));
    }
}
