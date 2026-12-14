"""Run with python tests/ordinary_moves.py ./chess.exe after building the CLI."""
from pathlib import Path
import random
import subprocess
import sys

engine = Path(sys.argv[1]).resolve()


def check(fen, expected):
    output = subprocess.check_output([engine, "--ordinary-moves", "--fen", fen], text=True)
    actual = sorted(output.splitlines())
    assert actual == sorted(expected), (fen, actual, sorted(expected))


def name(file, rank):
    return chr(97 + file) + str(rank + 1)


def expected_moves(board, white):
    """Check each square pair by displacement and intervening occupied squares."""
    for (f, r), piece in board.items():
        if piece.isupper() != white:
            continue
        for x in range(8):
            for y in range(8):
                target = board.get((x, y))
                if target and (target.isupper() == white or target.upper() == "K"):
                    continue
                dx, dy = x - f, y - r
                a, b = abs(dx), abs(dy)
                kind = piece.upper()
                if kind == "P":
                    step = 1 if white else -1
                    home = 1 if white else 6
                    if y in (0, 7) or r in (0, 7):
                        continue
                    if a == 1:
                        valid = target and dy == step
                    else:
                        double = r == home and dy == 2 * step and (f, r + step) not in board
                        valid = a == 0 and not target and (dy == step or double)
                elif kind == "N":
                    valid = a*a + b*b == 5
                elif kind == "K":
                    valid = max(a, b) == 1
                else:
                    straight = (a == 0) != (b == 0)
                    diagonal = a == b and a > 0
                    valid = (kind in "RQ" and straight) or (kind in "BQ" and diagonal)
                    length = max(a, b)
                    if valid:
                        valid = all((f + i*dx//length, r + i*dy//length) not in board
                                    for i in range(1, length))
                if valid:
                    yield name(f, r) + name(x, y)


def verify(board, white):
    ranks = []
    for r in reversed(range(8)):
        row = "".join(board.get((f, r), ".") for f in range(8))
        for n in reversed(range(1, 9)):
            row = row.replace("." * n, str(n))
        ranks.append(row)
    fen = "/".join(ranks) + (" w" if white else " b") + " - - 0 1"
    check(fen, expected_moves(board, white))


for white in (True, False):
    for piece in "PNBRQK":
        for f, r in [(0, 0), (7, 7), (3, 3)]:
            verify({(f, r): piece if white else piece.lower()}, white)
    for distance in (1, 2):
        home, step = (1, 1) if white else (6, -1)
        verify({(0, home): "P" if white else "p",
                (0, home + step * distance): "n" if white else "N",
                (1, home + step): "b" if white else "B"}, white)

rng = random.Random(3)
for _ in range(100):
    board = {(i % 8, i // 8): rng.choice("PNBRQKpnbrqk")
             for i in rng.sample(range(64), 20)}
    for white in (True, False):
        verify(board, white)

assert len(subprocess.check_output([engine, "--ordinary-moves"], text=True).splitlines()) == 20
print("All ordinary move checks passed.")
