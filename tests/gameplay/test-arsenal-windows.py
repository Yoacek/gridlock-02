"""Test arsenal gameplay, native inputs, save compatibility and item rendering on a private Windows desktop.
No third-party packages; requires the same compiler and GPU driver as the game.
"""
import ctypes as C
from ctypes import wintypes as W
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

def main(fixture="arsenal", callback="arsenalQA"):
    if os.name != "nt":
        raise SystemExit("Windows/OpenGL 4.1 required for the native playtest.")
    root = Path(__file__).resolve().parents[2]
    visual = fixture=="arsenal" and "--visual" in sys.argv
    if visual: callback="arcadePresentationQA"
    base = root / "build-windows" / ("arcade-presentation-tests" if visual else fixture+"-native-tests")
    base.mkdir(parents=True, exist_ok=True)
    job = Path(tempfile.mkdtemp(prefix="run-", dir=base))
    (job / "tmp").mkdir()
    profile = job / "profile" / "GRIDLOCK 02"
    profile.mkdir(parents=True)
    for name in ("TMP", "TEMP", "TMPDIR"):
        os.environ[name] = str(job / "tmp")
    os.environ["LOCALAPPDATA"] = str(profile.parent)
    (profile / "graphics.txt").write_text("world_resolution native\n", encoding="ascii")
    shutil.copytree(root / "windows", job / "windows")
    if (root / "west").is_dir():
        shutil.copytree(root / "west", job / "west")
    (job / "gridlock.cpp").write_text("#include <fstream>\n" + (root / "gridlock.cpp").read_text(encoding="utf-8"), encoding="utf-8", newline="\n")
    shutil.copyfile(root / "tests/gameplay" / (fixture+"_fixture.inc"), job / "windows" / (fixture+"_fixture.inc"))
    if fixture=="cab_view":
        shutil.copyfile(root/"tests/gameplay/taxi_fixture.inc",job/"windows/taxi_fixture.inc")
    if visual:
        f=job/"windows/arsenal_fixture.inc"
        with f.open("a",encoding="utf-8",newline="\n") as o:
            o.write("\n"+(root/"tests/gameplay/arcade_presentation_fixture.inc").read_text(encoding="utf-8"))
    w = job / "windows/window.inc"
    source = w.read_text(encoding="utf-8")
    if fixture=="cab_view":
        # The offline mixer is tested separately; the visual fixture need not play audio.
        source=source.replace("snd.start();","")
    patches = [
        ("static void run(){", '#include "'+fixture+'_fixture.inc"\nstatic void run(){'),
        ('trace("Title ready");int prev=-1;', 'trace("Title ready");try{'+callback+'();}catch(const std::exception& e){trace("GAMEPLAY_QA_FAIL");trace(e.what());}quit=true;int prev=-1;')
    ]
    for old, new in patches:
        if source.count(old) != 1:
            raise RuntimeError("Test bridge must be updated for the current Win32 host.")
        source = source.replace(old, new)
    w.write_text(source, encoding="utf-8", newline="\n")
    compiler = os.environ.get("GRIDLOCK_CXX", str(root / ".windows-tools/llvm-mingw-20261215-ucrt-x86_64/bin/clang++.exe"))
    exe = job / "Gridlock02-checks.exe"
    subprocess.run([compiler, "-std=c++17", "-O0", "-Wno-narrowing", "-mwindows", "-Wl,--stack,16777216", "-static", str(job / "gridlock.cpp"), "-o", str(exe), "-lopengl32", "-lgdiplus", "-lwinmm", "-lgdi32", "-luser32"], check=True)

    user, kernel = C.WinDLL("user32", use_last_error=True), C.WinDLL("kernel32", use_last_error=True)
    class Startup(C.Structure):
        _fields_ = [("cb", W.DWORD), ("reserved", W.LPWSTR), ("desktop", W.LPWSTR), ("title", W.LPWSTR),
                    *[(name, W.DWORD) for name in ("x", "y", "cx", "cy", "cols", "rows", "attr", "flags")],
                    ("show", W.WORD), ("nbytes", W.WORD), ("bytes", C.c_void_p),
                    ("stdin", W.HANDLE), ("stdout", W.HANDLE), ("stderr", W.HANDLE)]
    class Process(C.Structure):
        _fields_ = [("process", W.HANDLE), ("thread", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]
    user.CreateDesktopW.argtypes = [W.LPCWSTR, W.LPCWSTR, C.c_void_p, W.DWORD, W.DWORD, C.c_void_p]
    user.CreateDesktopW.restype = W.HANDLE
    user.CloseDesktop.argtypes = [W.HANDLE]
    kernel.CreateProcessW.argtypes = [W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p, W.BOOL, W.DWORD, C.c_void_p, W.LPCWSTR, C.POINTER(Startup), C.POINTER(Process)]
    kernel.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]
    kernel.TerminateProcess.argtypes = [W.HANDLE, W.UINT]
    kernel.GetExitCodeProcess.argtypes = [W.HANDLE, C.POINTER(W.DWORD)]
    kernel.CloseHandle.argtypes = [W.HANDLE]
    name = "Gridlock_"+fixture+"_QA_" + str(os.getpid())
    desk = user.CreateDesktopW(name, None, None, 0, 0x1ff, None)
    if not desk:
        raise C.WinError(C.get_last_error())
    si, pi = Startup(), Process()
    si.cb, si.desktop = C.sizeof(Startup), name
    try:
        if not kernel.CreateProcessW(str(exe), None, None, None, False, 0, None, str(job), C.byref(si), C.byref(pi)):
            raise C.WinError(C.get_last_error())
        if kernel.WaitForSingleObject(pi.process, 300000) != 0:
            # This handle came directly from creating THIS disposable test process.
            # Never enumerate, post to, close, or terminate a user's game.
            kernel.TerminateProcess(pi.process, 2)
            kernel.WaitForSingleObject(pi.process, 5000)
            raise TimeoutError("Isolated test exceeded five minutes.")
        code = W.DWORD()
        kernel.GetExitCodeProcess(pi.process, C.byref(code))
        log = (profile / "windows.log").read_text(errors="replace")
        print(log)
        if code.value or "GAMEPLAY_QA_PASS" not in log or "GAMEPLAY_QA_FAIL" in log or "Closed normally" not in log:
            raise RuntimeError(fixture+" fixture failed: " + str(job))
        print("PASS. Test log, isolated save and rendered frames:", profile)
    finally:
        if pi.thread:
            kernel.CloseHandle(pi.thread)
        if pi.process:
            kernel.CloseHandle(pi.process)
        user.CloseDesktop(desk)
if __name__ == "__main__":
    main()
