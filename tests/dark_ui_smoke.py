"""Run after a Debug x64 build with /p:WinPckUiSmokeTest=true.

Uses only Python's standard library. Creates its own synthetic archive and
closes only the process it launches. Run from the solution directory.
"""
import ctypes
import hashlib
from pathlib import Path
import subprocess
import time


def main():
    workspace = Path(__file__).resolve().parents[1]
    output = workspace / "build" / "dark-fixture"
    source = output / "root" / "configs"
    source.mkdir(parents=True, exist_ok=True)
    for name, text, repetitions in (
        ("element_client.cfg", "[client]\nname=synthetic\n", 60),
        ("gshop.data", "synthetic gshop\n", 300),
        ("gshop_sev.data", "synthetic server\n", 220),
        ("world_targets.txt", "synthetic target\n", 40),
        ("skill.data", "synthetic skill\n", 800),
        ("surfaces/texture.txt", "synthetic texture\n", 1),
        ("models/model.txt", "synthetic model\n", 1),
    ):
        target = source / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(text * repetitions, encoding="utf-8")

    archive = output / "configs.pck"
    dll = ctypes.CDLL(str(workspace / "Debug" / "pckdll_x64.dll"))
    create = dll.do_CreatePckFile
    create.argtypes = [ctypes.c_wchar_p, ctypes.c_wchar_p, ctypes.c_int, ctypes.c_int]
    create.restype = ctypes.c_int
    # This dedicated test output can be regenerated without touching user PCKs.
    archive.unlink(missing_ok=True)
    create(str(source.parent), str(archive), 0, 6)
    assert archive.is_file(), "Failed to create the synthetic fixture"
    digest = hashlib.sha256(archive.read_bytes()).digest()

    report = workspace / "build" / "dark-native-smoke.log"
    report.write_text("WAITING\n", encoding="ascii")
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 0
    process = subprocess.Popen(
        [str(workspace / "Debug" / "WinPCK_x64.exe"), str(archive)],
        cwd=workspace, startupinfo=startup,
    )
    try:
        result = ""
        deadline = time.monotonic() + 20
        while time.monotonic() < deadline:
            assert process.poll() is None, "Application exited during the test"
            try:
                result = report.read_text(encoding="ascii")
            except PermissionError:
                pass  # Native CRT holds the report while writing the assertions.
            if "RESULT" in result:
                break
            time.sleep(0.1)
        print(result)
        assert "RESULT PASS" in result and "FAIL" not in result, "Native GUI assertions failed or test build was not enabled"

        user32 = ctypes.WinDLL("user32", use_last_error=True)
        callback = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_ssize_t)
        user32.GetWindowThreadProcessId.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_ulong)]
        user32.GetWindowTextW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_int]
        user32.PostMessageW.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t]
        user32.EnumWindows.argtypes = [callback, ctypes.c_ssize_t]

        @callback
        def close_own_window(window, _):
            owner = ctypes.c_ulong()
            user32.GetWindowThreadProcessId(window, ctypes.byref(owner))
            title = ctypes.create_unicode_buffer(128)
            user32.GetWindowTextW(window, title, len(title))
            if owner.value == process.pid and title.value.startswith("WinPCK 64bit"):
                user32.PostMessageW(window, 0x0010, 0, 0)  # WM_CLOSE
            return True

        user32.EnumWindows(close_own_window, 0)
        assert process.wait(timeout=10) == 0, "Application did not exit cleanly"
        assert hashlib.sha256(archive.read_bytes()).digest() == digest, "Fixture changed during UI navigation"
        print("Native GUI regression and unchanged fixture: PASS")
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=5)


if __name__ == "__main__":
    main()
