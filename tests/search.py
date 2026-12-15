"""Exercise the CLI against tactical positions."""
import subprocess
import sys
from pathlib import Path

engine = Path(sys.argv[1]).resolve()
def run(*args, stdin=None):
    return subprocess.check_output([engine, *args], input=stdin, text=True).strip()

mate = "7k/8/5KQ1/8/8/8/8/1q6 w - - 0 1"
legal = run("--moves", "--fen", mate).split()
assert "g6b1" in legal  # A queen capture is available.
best, score = run("--best", "1", "--fen", mate).split()
assert int(score) == 99999
end = run("--play-move", best, "--fen", mate)
assert run("--status", end) == "check" and not run("--moves", "--fen", end)
assert run("--best", "1", "--fen", end) == "none -100000"
assert run("--best", "2", "--fen", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1") == "none 0"
assert run("--best", "1", "--fen", "k7/8/8/8/8/8/7q/K6R b - - 0 1") == "h2h1 900"
transcript = run("--play", "2", stdin="e2e5\ne2e4\nquit\n")
assert "Illegal move." in transcript
reply = transcript.split("Engine: ")[1].split()[0]
assert reply in run("--moves", "--fen", "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1").split()
print("Search and interactive play passed.")

# Black must answer the attack on f7. Verify the threat and the defended
# position through actual search outcomes, so equally good defenses can pass.
threat = "r1bqkbnr/pppp1ppp/2n5/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq - 4 3"
blunder = run("--play-move", "g8f6", "--fen", threat)
assert run("--best", "1", "--fen", blunder) == "h5f7 99999"
defense = run("--best", "4", "--fen", threat).split()[0]
defended = run("--play-move", defense, "--fen", threat)
assert int(run("--best", "1", "--fen", defended).split()[1]) < 99999
print("Scholar's Mate threat recognized and defended.")
