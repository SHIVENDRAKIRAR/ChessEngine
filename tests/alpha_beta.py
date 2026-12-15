"""Compare Session 8 and Session 9 with identical evaluation and move order."""
from pathlib import Path
import subprocess
import sys

engine = Path(sys.argv[1]).resolve()
cases = [
    ("Start", 3, None),
    ("Kiwipete", 3, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"),
    ("Rook endgame", 3, "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"),
    ("Black capture", 3, "k7/8/8/8/8/8/7q/K6R b - - 0 1"),
    ("Mate in one", 1, "7k/8/5KQ1/8/8/8/8/1q6 w - - 0 1"),
    ("Stalemate", 3, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"),
]
for label, depth, fen in cases:
    args = ["--fen", fen] if fen else []
    def search(flag):
        move, score, nodes = subprocess.check_output(
            [engine, flag, str(depth), *args], text=True).split()
        return move, int(score), int(nodes)
    plain, pruned = search("--stats-plain"), search("--stats-ab")
    assert plain[:2] == pruned[:2], (label, plain, pruned)
    assert 1 <= pruned[2] <= plain[2]
    if label == "Start":
        assert plain[2] == 1 + 20 + 400 + 8902 and pruned[2] < plain[2]
    if label == "Stalemate":
        assert plain == ("none", 0, 1)
    ordered = search("--stats-ordered")
    assert ordered[1] == plain[1] and 1 <= ordered[2] <= plain[2]
    print(label, depth, plain[1], plain[2], pruned[2], ordered[2])
    cached = subprocess.check_output(
        [engine, "--stats-tt", str(depth), *args], text=True).split()
    move, score, nodes, probes, hits, cutoffs = cached
    assert (move, int(score)) == ordered[:2]
    assert int(probes) == int(nodes) and 0 <= int(cutoffs) <= int(hits) <= int(probes)
    if label == "Start":
        assert int(cutoffs) > 0
    print("  cached: nodes/probes/hits/cutoffs", nodes, probes, hits, cutoffs)
