#include "../movegen.hpp"
#include <cassert>

void round_trip(const char* fen, const char* from, const char* to, Promotion promotion,
                const char* expected) {
    Position pos = parse_fen(fen).value();
    const Position original = pos;
    auto equal = [](const Position& a, const Position& b) {
        return a.pieces == b.pieces && a.turn == b.turn && a.castling == b.castling &&
               a.en_passant == b.en_passant && a.halfmove_clock == b.halfmove_clock &&
               a.fullmove_number == b.fullmove_number;
    };
    for (Move m : legal_moves(pos)) {
        if (m.from != parse_square(from) || m.to != parse_square(to) || m.promotion != promotion) continue;
        assert(expected);
        Undo undo = make_move(pos, m);
        assert(equal(pos, parse_fen(expected).value()));
        unmake_move(pos, m, undo);
        assert(equal(pos, original));
        return;
    }
    assert(!expected);
}

int main() {
    constexpr auto none = Promotion::None;
    round_trip("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 2 8", "e1", "g1", none,
               "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 3 8");
    round_trip("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 2 8", "e8", "c8", none,
               "2kr3r/8/8/8/8/8/8/R3K2R w KQ - 3 9");
    for (auto fen : {"k3r3/8/8/8/8/8/8/4K2R w K - 0 1",
                     "k4r2/8/8/8/8/8/8/4K2R w K - 0 1",
                     "k5r1/8/8/8/8/8/8/4K2R w K - 0 1"})
        round_trip(fen, "e1", "g1", none, nullptr);
    round_trip("k7/8/8/3pP3/8/8/8/K7 w - d6 0 2", "e5", "d6", none,
               "k7/8/3P4/8/8/8/8/K7 b - - 0 2");
    round_trip("k7/8/8/r4pPK/8/8/8/8 w - f6 0 2", "g5", "f6", none, nullptr);
    for (Promotion p : {Promotion::Knight, Promotion::Bishop, Promotion::Rook, Promotion::Queen}) {
        std::string capture = "X3k3/8/8/8/8/8/8/K7 b - - 0 4";
        capture[0] = static_cast<char>(promotion_symbol(p) - 'a' + 'A');
        round_trip("r3k3/1P6/8/8/8/8/8/K7 w q - 2 4", "b7", "a8", p, capture.c_str());
        std::string push = "k7/8/8/8/8/8/8/1x5K w - - 0 5";
        push[push.find('x')] = promotion_symbol(p);
        round_trip("k7/8/8/8/8/8/1p6/7K b - - 2 4", "b2", "b1", p, push.c_str());
    }
}
