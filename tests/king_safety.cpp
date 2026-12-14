#include "../movegen.hpp"
#include <cassert>

bool allows(const Position& pos, const char* from, const char* to) {
    for (Move move : legal_moves(pos)) {
        if (move.from == parse_square(from) && move.to == parse_square(to)) return true;
    }
    return false;
}

int main() {
    assert(legal_moves(Position::starting()).size() == 20);
    auto pin = parse_fen("k3r3/8/8/8/8/8/4R3/4K3 w - - 0 1").value();
    assert(!allows(pin, "e2", "d2"));
    assert(allows(pin, "e2", "e8"));
    auto pawns = parse_fen("7k/8/8/3p4/3P4/8/8/K7 w - - 0 1").value();
    assert(is_square_attacked(pawns, *parse_square("c4"), Color::Black));
    assert(is_square_attacked(pawns, *parse_square("e5"), Color::White));
    assert(!is_square_attacked(pawns, *parse_square("d5"), Color::White));
    auto kings = parse_fen("8/8/8/8/8/4k3/8/4K3 b - - 0 1").value();
    assert(!allows(kings, "e3", "e2"));
    assert(allows(kings, "e3", "e4"));
}
