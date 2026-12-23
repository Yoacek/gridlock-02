"""Isolated Windows/OpenGL inspector for continuous officer ragdoll transition and vehicle disembarkation."""
import os,runpy
from pathlib import Path
if __name__=="__main__":
    os.environ.setdefault("PYTHONDONTWRITEBYTECODE","1")
    runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))["main"]("officer_falls","officerQA")
