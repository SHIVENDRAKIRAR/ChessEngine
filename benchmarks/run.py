"""Build the Release engine and record a fixed benchmark suite."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MODES = ("plain", "ab", "ordered", "ordered4", "tt")
FLAGS = ["-std=c++17", "-O2", "-DNDEBUG"]
SOURCES = sorted((ROOT / "src").glob("*.cpp"))
HEADERS = sorted((ROOT / "include").glob("*.hpp"))


def run(args, timeout=180, **kwargs):
    return subprocess.check_output(args, cwd=ROOT, text=True, timeout=timeout, **kwargs).strip()


def summary(rows, mode):
    subset = [row for row in rows if row["mode"] == mode]
    totals = [
        sum(row["elapsed_ns"] for row in subset if row["trial"] == trial)
        for trial in sorted({row["trial"] for row in subset})
    ]
    nodes = sum(row["nodes"] for row in subset if row["trial"] == 1)
    return dict(nodes=nodes, median_ns=statistics.median(totals),
                min_ns=min(totals), max_ns=max(totals))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("benchmark-results.json"))
    args = parser.parse_args()
    compiler = shutil.which("g++") or r"C:\msys64\ucrt64\bin\g++.exe"
    env = dict(os.environ, PATH=str(Path(compiler).parent) + os.pathsep + os.environ["PATH"])
    config = json.loads((ROOT / "benchmarks/corpus.json").read_text())
    git = shutil.which("git") or Path(r"C:\Program Files\Git\cmd\git.exe")
    try:
        head = run([git, "rev-parse", "HEAD"])
    except (OSError, subprocess.SubprocessError):
        head = None
    metadata = dict(
        utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        os=platform.platform(), cpu=os.getenv("PROCESSOR_IDENTIFIER") or platform.processor(),
        logical_cpus=os.cpu_count(), compiler=run([compiler, "--version"], env=env).splitlines()[0],
        flags=FLAGS, checkout_head=head,
        sources_sha256={p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes().replace(b"\r\n", b"\n")).hexdigest()
                        for p in SOURCES + HEADERS},
    )
    if os.name == "nt":
        import ctypes
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                            r"HARDWARE\DESCRIPTION\System\CentralProcessor\0") as cpu:
            metadata["cpu"] = winreg.QueryValueEx(cpu, "ProcessorNameString")[0].strip()
        ram_kib = ctypes.c_ulonglong()
        metadata["ram_bytes"] = (ram_kib.value * 1024
            if ctypes.windll.kernel32.GetPhysicallyInstalledSystemMemory(ctypes.byref(ram_kib)) else None)
        try:
            metadata["power_plan"] = run(["powercfg", "/getactivescheme"], timeout=5,
                                         stderr=subprocess.DEVNULL)
        except (OSError, subprocess.SubprocessError):
            metadata["power_plan"] = None
    rows, perft = [], []
    with tempfile.TemporaryDirectory() as temp:
        engine = Path(temp) / ("chess.exe" if os.name == "nt" else "chess")
        run([compiler, *FLAGS, "-I", "include", *SOURCES, "-o", engine], env=env)
        for trial in range(config["repetitions"] + 1):
            for name, fen in config["positions"].items():
                scores = {}
                for mode in MODES if trial % 2 else MODES[::-1]:
                    depth = config["table_depth"] if mode in ("ordered4", "tt") else config["search_depth"]
                    flag = "ordered" if mode == "ordered4" else mode
                    move, score, nodes, *extra, ns, size = run(
                        [engine, "--bench-stats-" + flag, str(depth), "--fen", fen], env=env).split()
                    probes, hits, cutoffs = map(int, extra or [0, 0, 0])
                    scores.setdefault(depth, set()).add(int(score))
                    if trial:
                        rows.append(dict(position=name, depth=depth, trial=trial, mode=mode, move=move,
                                         score=int(score), nodes=int(nodes), elapsed_ns=int(ns),
                                         probes=probes, hits=hits, cutoffs=cutoffs, table_bytes=int(size)))
                if any(len(values) != 1 for values in scores.values()):
                    raise RuntimeError(f"Search scores differ on {name}")
            print(f"Search trial {trial}/{config['repetitions']} complete (0 is warmup).", flush=True)
        for name, (level, expected) in config["perft"].items():
            for trial in range(config["repetitions"] + 1):
                leaves, ns = map(int, run([engine, "--bench-perft", str(level), "--fen",
                                           config["positions"][name]], env=env).split())
                if leaves != expected:
                    raise RuntimeError(f"Perft mismatch on {name}: {leaves} != {expected}")
                if trial:
                    perft.append(dict(position=name, depth=level, trial=trial, expected=expected,
                                      leaves=leaves, elapsed_ns=ns))
            print(f"Perft {name} depth {level} verified.", flush=True)
    totals = {mode: summary(rows, mode) for mode in MODES}
    rates = {name: round(config["perft"][name][1] * 1e9 / statistics.median(
        row["elapsed_ns"] for row in perft if row["position"] == name)) for name in config["perft"]}
    for mode, totals_row in totals.items():
        totals_row["nodes_per_sec"] = round(totals_row["nodes"] * 1e9 / totals_row["median_ns"])
        print(mode, totals_row)
    print("Perft leaves/sec", rates)
    args.output.write_text(json.dumps(dict(metadata=metadata, config=config, search=rows,
        perft=perft, totals=totals, perft_leaves_per_sec=rates), indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
