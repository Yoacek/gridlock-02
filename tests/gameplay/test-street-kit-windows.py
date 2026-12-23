"""Validate street-kit gameplay and native drawing on a private Windows desktop."""
from pathlib import Path
import importlib.util
import os

here = Path(__file__).resolve().parent
root = here.parents[1]
toolchain = ".windows-tools/llvm-mingw-20261215-ucrt-x86_64/bin/clang++.exe"
for candidate in (root / toolchain, root.parent.parent / toolchain):
    if candidate.is_file():
        os.environ.setdefault("GRIDLOCK_CXX", str(candidate))
        break
spec = importlib.util.spec_from_file_location("gridlock_native", here / "test-arsenal-windows.py")
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
mod.main(fixture="street_kit", callback="streetKitQA")
