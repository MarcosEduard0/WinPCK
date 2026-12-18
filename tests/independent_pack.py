"""Synthetic regression for Compactar pasta; temporary PCKs are removed on exit.

Run from the solution directory: python tests/independent_pack.py Debug [Release]
Only the small JSON report is retained in build/.
"""
import ctypes as C
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
import threading
import time


def run(configuration):
    workspace = Path(__file__).resolve().parents[1]
    build = (workspace / "build").resolve()
    build.mkdir(exist_ok=True)
    report = {"configuration": configuration, "checks": [], "passed": False}
    dll = C.CDLL(str(workspace / configuration / "pckdll_x64.dll"))

    def bind(name, args=(), result=C.c_int):
        function = getattr(dll, name)
        function.argtypes = args
        function.restype = result
        return function

    create = bind("do_CreatePckFile", [C.c_wchar_p, C.c_wchar_p, C.c_int, C.c_int])
    open_pck = bind("pck_open", [C.c_wchar_p])
    close = bind("pck_close")
    valid = bind("pck_IsValidPck")
    root_node = bind("pck_getRootNode", result=C.c_void_p)
    node = bind("pck_getFileEntryByPath", [C.c_wchar_p], C.c_void_p)
    version = bind("pck_getVersion")
    get_level = bind("pck_getCompressLevel")
    set_level = bind("pck_setCompressLevel", [C.c_uint32], None)
    get_threads = bind("pck_getMaxThread")
    set_threads = bind("pck_setMaxThread", [C.c_uint32], None)
    get_memory = bind("pck_getMTMaxMemory")
    working = bind("pck_isThreadWorking")
    memory_used = bind("pck_getMTMemoryUsed")
    cancel = bind("pck_forceBreakThreadWorking", result=None)
    read = bind("pck_GetSingleFileData", [C.c_void_p, C.c_void_p, C.c_size_t])
    list_callback = C.CFUNCTYPE(None, C.c_void_p, C.c_int32, C.c_wchar_p, C.c_int32, C.c_uint64, C.c_uint64, C.c_void_p)
    search = bind("pck_searchByName", [C.c_wchar_p, C.c_void_p, list_callback])
    feedback_type = C.CFUNCTYPE(C.c_int32, C.c_void_p, C.c_int32, C.c_size_t, C.c_ssize_t)
    register = bind("pck_regMsgFeedback", [C.c_void_p, feedback_type], None)
    events = []

    @feedback_type
    def feedback(_, event, wparam, lparam):
        events.append(event)
        return 0

    register(None, feedback)

    def check(condition, name):
        report["checks"].append({"name": name, "passed": bool(condition)})
        print(("PASS " if condition else "FAIL ") + name, flush=True)
        assert condition, name

    def catalog():
        entries = []

        @list_callback
        def visit(_, index, name, kind, size, compressed, pointer):
            if name != "<--":
                entries.append((name.replace("\\", "/"), size, pointer))

        search("", None, visit)
        result = {}
        for name, size, pointer in entries:
            buffer = C.create_string_buffer(max(size, 1))
            if size:
                assert read(pointer, buffer, size) == 0, name
            result[name] = buffer.raw[:size]
        return result

    try:
        with tempfile.TemporaryDirectory(prefix="independent-pack-", dir=build) as directory:
            root = Path(directory).resolve()
            assert root.is_relative_to(build), "Temporary cleanup must stay inside build"
            report["temporary_directory"] = str(root)
            original_folder = root / "opened"
            selected = root / "selected"
            original_folder.mkdir()
            (original_folder / "nested").mkdir()
            selected.mkdir()
            old = {"opened/old.txt": b"old archive only\n", "opened/nested/binary.bin": bytes(range(256)) * 4}
            expected = {"selected/new.txt": "conteudo novo\n".encode(), "selected/empty.txt": b""}
            for path, data in {**old, **expected}.items():
                (root / path).write_bytes(data)
            original = root / "original.pck"
            check(create(str(original_folder), str(original), 0, 6) == 0, "create original fixture")
            check(not valid(), "creating without an open package keeps browser empty")
            original_hash = hashlib.sha256(original.read_bytes()).hexdigest()

            for mode in ("empty", "opened_root", "opened_nested", "repeated"):
                close()
                old_root = old_nested = None
                if mode != "empty":
                    check(open_pck(str(original)) == 0, mode + ": open original")
                    old_root = root_node()
                    old_nested = node("opened\\nested")
                    check(bool(old_nested), mode + ": nested browser node exists")
                set_level(4)
                set_threads(2)
                before = (version(), get_level(), get_threads(), get_memory())
                events.clear()
                output = root / (mode + ".pck")
                check(create(str(selected), str(output), 1, 6) == 0, mode + ": independent creation succeeds")
                check(events == [], mode + ": no open/close notifications affect browser")
                check((version(), get_level(), get_threads(), get_memory()) == before, mode + ": browser version and compression settings preserved")
                check(not working(), mode + ": busy flag released")
                if old_root:
                    check(root_node() == old_root and node("opened\\nested") == old_nested, mode + ": browser pointers remain valid")
                    check(catalog() == old, mode + ": open archive content remains readable")
                else:
                    check(not valid(), "empty: package remains closed")
                check(hashlib.sha256(original.read_bytes()).hexdigest() == original_hash, mode + ": original bytes unchanged")
                if mode == "repeated":
                    check(create(str(selected), str(output), 1, 9) == 0, "repeat independent creation into same output")
                    check(catalog() == old and root_node() == old_root, "repeat preserves opened context")
                close()
                check(open_pck(str(output)) == 0, mode + ": output reopens")
                check(version() == 1, mode + ": destination uses selected version")
                check(catalog() == expected, mode + ": output has only selected files with exact bytes")
                close()

            check(open_pck(str(original)) == 0, "open original for failure cases")
            before_root = root_node()
            for name, source, destination, target_version in (
                ("invalid version", selected, root / "invalid.pck", -1),
                ("missing source", root / "missing", root / "missing.pck", 0),
                ("unwritable destination", selected, root / "missing-parent" / "out.pck", 0),
                ("opened archive as destination", selected, original, 0),
            ):
                # MapViewFile asserts on failed CreateFile in the legacy Debug library.
                # Release exercises that I/O failure without an interactive CRT dialog.
                if configuration == "Debug" and name == "unwritable destination":
                    continue
                events.clear()
                check(create(str(source), str(destination), target_version, 6) != 0, name + ": rejected")
                check(root_node() == before_root and catalog() == old and not working() and not events,
                      name + ": browser survives failure")
                check(hashlib.sha256(original.read_bytes()).hexdigest() == original_hash, name + ": original bytes unchanged")
            alias = root / "alias.pck"
            os.link(original, alias)
            check(create(str(selected), str(alias), 0, 6) != 0, "hard link to opened archive cannot be overwritten")
            check(hashlib.sha256(original.read_bytes()).hexdigest() == original_hash, "hard link rejection preserves original bytes")

            # Force cancellation while compression owns memory, keeping all files synthetic.
            large = root / "large"
            large.mkdir()
            (large / "data.bin").write_bytes(os.urandom(12 * 1024 * 1024))
            set_threads(1)
            outcome = []
            worker = threading.Thread(target=lambda: outcome.append(create(str(large), str(root / "canceled.pck"), 0, 9)))
            worker.start()
            deadline = time.monotonic() + 10
            while worker.is_alive() and not (working() and memory_used()) and time.monotonic() < deadline:
                time.sleep(0.001)
            check(worker.is_alive() and working(), "independent operation exposes active progress")
            check(open_pck(str(original)) == 2, "other operations stay blocked during creation")
            check(create(str(selected), str(root / "busy.pck"), 0, 6) == 2, "second creation stays blocked during creation")
            cancel()
            worker.join(20)
            check(not worker.is_alive() and not working(), "cancellation finishes and releases busy flag")
            check(root_node() == before_root and catalog() == old, "cancellation preserves browser context and data")
            check(hashlib.sha256(original.read_bytes()).hexdigest() == original_hash, "cancellation preserves original package bytes")
            check(create(str(selected), str(root / "after-cancel.pck"), 0, 6) == 0, "fresh independent creation works after cancellation")
            events.clear()
            close()
            check(bool(events), "browser callback remains registered after independent operations")
            report["passed"] = True
    finally:
        close()
        register(None, feedback_type())
        report["temporary_files_removed"] = not Path(report.get("temporary_directory", "__missing__")).exists()
        (build / ("independent-pack-" + configuration.lower() + "-report.json")).write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(configuration + ": PASS " + str(len(report["checks"])) + " checks; temporary PCKs removed.", flush=True)


if __name__ == "__main__":
    for configuration in sys.argv[1:] or ["Debug"]:
        if configuration not in ("Debug", "Release"):
            raise SystemExit("Choose Debug or Release")
        run(configuration)
