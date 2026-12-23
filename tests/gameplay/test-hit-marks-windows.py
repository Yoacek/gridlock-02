"""Isolated Windows/OpenGL test for the blood-effects presentation option and actual character collision rendering."""
import os
import runpy
from pathlib import Path
if __name__=="__main__":
    os.environ.setdefault("PYTHONDONTWRITEBYTECODE","1")
    runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))["main"]("hit_marks", "marksQA")

