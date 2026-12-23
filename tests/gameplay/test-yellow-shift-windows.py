"""Run the native driver-shift fixture on a private Windows desktop / disposable save."""
from pathlib import Path
import runpy
runner = runpy.run_path(str(Path(__file__).with_name("test-arsenal-windows.py")))
if __name__ == "__main__":
    runner["main"]("yellow_shift", "yellowShiftNativeQA")
