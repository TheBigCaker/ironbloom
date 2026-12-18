# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE CCP transpiler entry point.
Delegates to the canonical ccp.transpiler implementation.
"""
import sys
import os

# Ensure CCP-C-Cython-Python is on the path
_CCP_ROOT = os.path.join(os.path.dirname(__file__), '..', 'CCP-C-Cython-Python')
if os.path.isdir(_CCP_ROOT) and _CCP_ROOT not in sys.path:
    sys.path.insert(0, os.path.abspath(_CCP_ROOT))

from ccp.transpiler import transpile_ccp, transpile_file, CCPParseError


def transpile(src_path: str, dest_path: str) -> None:
    """Transpile a .ccp source file to Python at dest_path."""
    transpile_file(
        __import__('pathlib').Path(src_path),
        py_out=__import__('pathlib').Path(dest_path),
    )


def main() -> None:
    import pathlib
    root = pathlib.Path(__file__).parent
    for src in root.rglob("*.ccp"):
        if any(p in src.parts for p in ("temp_run", ".git", "Sol-Mech-Repos")):
            continue
        dest = root / "temp_run" / src.relative_to(root).with_suffix(".py")
        print(f"Transpiling {src} -> {dest}")
        transpile_file(src, py_out=dest)


if __name__ == "__main__":
    main()
