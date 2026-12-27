"""Run as python3 tests/defer.py path/to/ftlc [path/to/ftlc-wasm32-wasi]."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

test = Path(__file__).resolve().with_suffix(".c")
native = Path(sys.argv[1]).resolve()
wasm = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
os.environ["FTLC_NOCACHE"] = "1"


def run(*args, error=False):
    r = subprocess.run(args, text=True, capture_output=True, timeout=20)
    if error:
        if r.returncode not in (1, 2) or "error:" not in r.stderr or "internal:" in r.stderr:
            raise AssertionError((args, r.returncode, r.stderr))
    elif r.returncode:
        raise AssertionError((args, r.returncode, r.stdout, r.stderr))
    return r.stdout


wasi = """
const { WASI } = require('node:wasi');
const wasi = new WASI({version: 'preview1'});
const m = new WebAssembly.Module(require('node:fs').readFileSync('test.wasm'));
process.exitCode = wasi.start(new WebAssembly.Instance(m, wasi.getImportObject()));
"""
invalid = [
    "goto L; _Defer ++x; L: ;",
    "goto L; _Defer { L: ++x; }",
    "_Defer { goto L; } L: ;",
    "_Defer { return x; }",
    "while (x) { _Defer { break; } --x; }",
    "while (x) { _Defer { continue; } --x; }",
    "switch (x) { case 0: _Defer ++x; break; default: ; }",
    "switch (x) { _Defer { case 1: ++x; } }",
    "void *p = &&L; goto *p; _Defer ++x; L: ;",
    "void *p = &&L; { _Defer ++x; goto *p; } L: ;",
    "goto *&&L; _Defer ++x; L: ;",
    "_Defer int i;",
    "_Defer label: ++x;",
    "int _Defer = 1;",
]
with tempfile.TemporaryDirectory() as directory:
    os.chdir(directory)
    for opt in ("-O0", "-O2", "-O3", "-Os"):
        run(native, "-fdefer-ts", opt, test, "-o", "test")
        assert run("./test") == "defer ok\n"
        if wasm:
            run(wasm, "-fdefer-ts", opt, test, "-o", "test.wasm")
            assert run("node", "-e", wasi) == "defer ok\n"
    for body in invalid:
        Path("bad.c").write_text("int f(int x) { " + body + " return x; }\n")
        run(native, "-fdefer-ts", "-fsyntax-only", "bad.c", error=True)
    Path("on.c").write_text("""
#if !__has_include(<stddefer.h>)
#error missing header
#endif
#include <stddefer.h>
int one(void) {
    int x = 0;
    { defer x += 40; goto *&&after; }
after:
    { void *p = &&two; defer x += 2; goto *p; two: ; }
    return x;
}
""")
    off = """
#include <stddefer.h>
#if defined(defer) || defined(__STDC_DEFER_TS25755__) || defined(__STDC_VERSION_STDDEFER_H__)
#error defer leaked into this file
#endif
#ifdef __cplusplus
extern "C"
#endif
int one(void);
int main(void) { int _Defer = 1, defer = 2; return one() + _Defer + defer != 45; }
"""
    Path("off.c").write_text(off)
    Path("off.cpp").write_text(off)
    run(native, "-fdefer-ts", "-fno-defer-ts", "-fsyntax-only", "off.c")
    run(native, "-fsyntax-only", "on.c", error=True)
    run(native, "-fdefer-ts", "-c", "on.c", "-o", "on.o")
    for files in [("on.o", "off.c"), ("off.c", "on.o"), ("-fdefer-ts", "on.c", "off.cpp")]:
        run(native, *files, "-o", "test")
        run("./test")
print("defer runtime, diagnostics, header and separate compilation checks passed")
