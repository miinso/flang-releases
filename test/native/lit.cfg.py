"""runs the programs of this folder with an install tree of flang.

python <llvm source>/llvm/utils/lit/lit.py -v test/native --param install=<install dir>
"""

import os
import platform
import subprocess
import tempfile

import lit.formats

config.name = "native"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = [".f90", ".F90"]
config.excludes = ["Inputs"]
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = lit_config.params.get("work") or tempfile.mkdtemp()

install = os.path.abspath(lit_config.params["install"])
system = platform.system().lower()  # linux, darwin or windows
config.available_features.add(system)

# the linker of msvc finds its libraries through the environment
config.environment = dict(os.environ)
if system == "darwin":
    config.environment["SDKROOT"] = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()

config.substitutions += [
    ("%flang", os.path.join(install, "bin", "flang")),
    ("%cc", "cc"),
    ("%resources", os.path.join(install, "lib", "clang")),
    ("%inputs", os.path.join(config.test_source_root, "Inputs")),
    ("%compile_c", "cl /nologo /c" if system == "windows" else "cc -c"),
    ("%object", "/Fo" if system == "windows" else "-o "),
]
