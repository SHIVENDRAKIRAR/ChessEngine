"""Audit current draw behavior through the CLI, separately from Perft."""
from pathlib import Path
import subprocess
import sys

engine = Path(sys.argv[1]).resolve()

def run(*args, stdin=None):
    return subprocess.check_output([engine, *args], input=stdin, text=True).strip()

stalemate = "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"
assert run("--best", "2", "--fen", stalemate) == "none 0"
assert run("--play", "2", "--fen", stalemate) == "Stalemate"
mate = "7k/6Q1/5K2/8/8/8/8/8 b - - 150 76"
assert run("--best", "2", "--fen", mate) == "none -100000"
assert run("--play", "2", "--fen", mate) == "Checkmate"

def still_playable(fen):
    moves = run("--moves", "--fen", fen).split()
    best = run("--best", "2", "--fen", fen).split()[0]
    assert best in moves
    assert run("--play", "2", "--fen", fen, stdin="quit\n").startswith("Your move")

bare_kings = "7k/8/8/8/8/8/8/K7 w - - 0 1"
still_playable(bare_kings)
for clock in (100, 150):
    still_playable(f"7k/8/8/8/8/R7/8/K7 w - - {clock} 80")

start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
fen = start
for cycle in range(1, 5):
    for move in ("g1f3", "g8f6", "f3g1", "f6g8"):
        fen = run("--play-move", move, "--fen", fen)
    assert fen.split()[:4] == start.split()[:4]
    if cycle in (2, 4):
        still_playable(fen)
# The CLI's depth-one tie order makes Black alternate a1 and b1.
fen = "7K/8/8/8/8/8/8/k7 w - - 0 1"
transcript = run("--play", "1", "--fen", fen, stdin="h8h7\nh7h8\n" * 4 + "quit\n")
assert transcript.count("Engine: ") == 8, transcript
assert transcript.count("Engine: a1b1") == 4 and transcript.count("Engine: b1a1") == 4, transcript
print("Stalemate, checkmate, dead material, move clocks and repetition audited.")
