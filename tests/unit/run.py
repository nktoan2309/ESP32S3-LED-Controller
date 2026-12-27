"""Run the pure C modules with a host compiler. No device access."""
import os
import subprocess
import tempfile
from pathlib import Path
root = Path(__file__).resolve().parents[2]
modules = "effect_engine app_fsm button uart_cmd command_queue storage screen".split()
core = root / "components/btl_button_core"
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "dual_host.exe"
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c17", "-Wall", "-Wextra", "-Werror", "-pedantic",
                    "-O2", "-Imain", "-I", core/"include", core/"button_core.c",
                    "-I", core.parent/"btl_effect_core/include", "tests/unit/host.c", *(f"main/{m}.c" for m in modules), "-o", exe],
                   cwd=root, check=True)
    subprocess.run([exe], cwd=root, check=True)
