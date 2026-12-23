"""Run native controls, full western map and merged art hooks on an isolated Windows desktop."""
from pathlib import Path
import runpy

if __name__ == "__main__":
    runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))["main"]("westward_release", "westwardReleaseQA")
