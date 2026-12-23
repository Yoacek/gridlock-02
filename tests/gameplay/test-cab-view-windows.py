"""Capture the actual back-seat camera, free look, night and restored exterior on a private Windows desktop."""
from pathlib import Path
import runpy
runner=runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))
if __name__=="__main__":runner["main"]("cab_view","cabVisualQA")
