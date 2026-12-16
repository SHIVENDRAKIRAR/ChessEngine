"""Build with warnings as errors, then run every engine regression suite."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
compiler = shutil.which("g++") or r"C:\msys64\ucrt64\bin\g++.exe"
env = dict(os.environ, PATH=str(Path(compiler).parent) + os.pathsep + os.environ["PATH"])
flags = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-I", root / "include"]

def run(*args):
    subprocess.run(args, cwd=root, env=env, check=True)

with tempfile.TemporaryDirectory() as tmp:
    engine = Path(tmp) / "engine.exe"
    run(compiler, *flags, *sorted((root / "src").glob("*.cpp")), "-o", engine)
    for suite in sorted((root / "tests").glob("*.py")):
        if suite.name != "run.py":
            run(sys.executable, suite, engine)
    for suite in sorted((root / "tests").glob("*.cpp")):
        test = Path(tmp) / (suite.stem + ".exe")
        run(compiler, *flags, suite, "src/position.cpp", "src/movegen.cpp", "-o", test)
        run(test)
        print(suite.name, "passed", flush=True)
