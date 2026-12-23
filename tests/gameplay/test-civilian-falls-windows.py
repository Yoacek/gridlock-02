"""Verify civilian on-foot and doorway falls using the native renderer and an isolated E: profile."""
from pathlib import Path
import runpy
if __name__=="__main__":
    runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))["main"]("civilian_falls","civilianQA")

