"""Compare the UART, button, FSM and LED state trace against the frozen trace digest."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
root=here.parents[1]
expected='a23ed72c6519b9ae64b8a7bc63fa124bbade16deec674a7c8f8c709600a184c8'
modules = ['button','effect_engine','app_fsm','uart_cmd']
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'trace.exe'
    source=root/'main'
    args=[os.environ.get('CC','gcc'),'-std=c17','-Wall','-Wextra','-Werror','-O2','-DTRACE_DUAL',
          '-I',source,here/'trace.c',*[source/(m+'.c') for m in modules]]
    for comp in (root/'components').glob('btl_*'):
        args.extend(['-I',comp/'include',*comp.glob('*.c')])
    subprocess.run([*args,'-o',exe],check=True)
    lines=subprocess.check_output([exe]).splitlines()
    digest=hashlib.sha256(b'\n'.join(lines)).hexdigest()
    if len(lines)!=18599 or digest!=expected:raise SystemExit('Trace mismatch '+digest)
    print(len(lines),'samples, 27 combinations, SHA256',digest)
