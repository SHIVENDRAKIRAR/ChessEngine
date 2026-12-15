#include "../table.hpp"
#include <cassert>

int main() {
    TranspositionTable table(1); // Every key maps to the same slot.
    const Move move{12, 28};
    table.store(0, 1, 0, 42, Bound::Exact, move);
    assert(!table.probe(0, 2, 0, -50, 50));
    auto exact = table.probe(0, 1, 0, -50, 50);
    assert(exact && exact->score == 42 && exact->best->to == 28);
    table.store(1, 2, 0, 30, Bound::Lower, move);
    assert(!table.probe(0, 1, 0, -50, 50));
    assert(!table.probe(1, 2, 0, -50, 31));
    assert(table.probe(1, 2, 0, -50, 30));
    table.store(1, 2, 0, -20, Bound::Upper, move);
    assert(!table.probe(1, 2, 0, -21, 50));
    assert(table.probe(1, 2, 0, -20, 50));
    assert(table.stats.probes == 7 && table.stats.hits == 6 && table.stats.cutoffs == 3);
    for (int sign : {-1, 1}) {
        table.store(2, 3, 5, sign * 99993, Bound::Exact, move);
        table.store(2, 1, 0, 0, Bound::Exact, {});
        assert(table.probe(2, 3, 1, -100001, 100001)->score == sign * 99997);
    }
}
