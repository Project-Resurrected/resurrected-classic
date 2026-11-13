"""Resurrected Classic's entry point into the pinned toolkit. Never installs on import."""
from __future__ import annotations
import argparse
import subprocess
import sys
from pathlib import Path
from toolkit_path import find_toolkit

ROOT = Path(__file__).resolve().parents[1]

def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("doctor", "fetch", "build", "validate"))
    args = parser.parse_args(argv)
    toolkit = find_toolkit(ROOT)
    if args.command == "doctor":
        print(f"Toolkit: {toolkit}")
        print(f"Project: {ROOT}")
        print("Native build and game checks require a Windows test environment.")
        return 0
    command = [sys.executable, "-m", "modkit", args.command]
    if args.command != "fetch":
        command.append(str(ROOT))
    return subprocess.run(command, cwd=toolkit, check=False).returncode

if __name__ == "__main__":
    raise SystemExit(main())

