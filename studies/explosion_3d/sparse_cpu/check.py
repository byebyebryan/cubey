"""Check the retained CPU study without local replay captures or a Vulkan device."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent


def run(*args):
    subprocess.run(["rtk", "proxy", *map(str, args)], cwd=HERE, check=True)


def check(source, executable):
    run("clang++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wpedantic",
        source, "-o", executable)
    run(executable)


def main():
    run("python3", "topology/generate.py")
    with TemporaryDirectory(prefix="cubey-sparse-cpu-check-") as scratch:
        directory = Path(scratch)
        check("topology/compare.cpp", directory / "topology")
        try:
            for strategy in ("map", "sort", "stream"):
                run("python3", "wake/generate_header.py", "--strategy", strategy)
                check("wake/span_contract_test.cpp", directory / "wake")
        finally:
            run("python3", "wake/generate_header.py", "--strategy", "map")


if __name__ == "__main__":
    main()
