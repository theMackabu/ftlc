"""Compare two FTLC hosts targeting the same WASI width, then run the modules.

Usage: python3 tests/wasm-mulh.py path/to/compiler path/to/other-host-wrapper
A wrapper receives relative file names and must share the working directory.
"""

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

runner = """
const { WASI } = require("node:wasi");
const wasi = new WASI({version: "preview1", returnOnExit: true});
const mod = new WebAssembly.Module(require("node:fs").readFileSync("case.wasm"));
process.exitCode = wasi.start(new WebAssembly.Instance(mod, wasi.getImportObject()));
"""

if len(sys.argv) != 3:
    raise SystemExit(__doc__)

compilers = [Path(arg).resolve() for arg in sys.argv[1:]]
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    shutil.copyfile(Path(__file__).with_suffix(".c"), work / "case.c")
    for opt in ("-O0", "-O3", "-Os"):
        images = []
        for compiler in compilers:
            subprocess.run(
                [compiler, opt, "case.c", "-o", "case.wasm"],
                cwd=work,
                env={**os.environ, "FTLC_NOCACHE": "1"},
                check=True,
                timeout=60,
            )
            subprocess.run(["node", "--no-warnings", "-e", runner], cwd=work, check=True, timeout=30)
            module = work / "case.wasm"
            images.append(module.read_bytes())
            module.unlink()
        if images[0] != images[1]:
            raise SystemExit(f"{opt} modules differ between compiler hosts")
        print(f"{opt} identical modules, signed and unsigned products passed")
