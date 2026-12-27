"""Host regression and offline Wokwi generator checks. No writes to the active diagram."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import tomllib
import json

root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tests/waveform'))
import probes as p
from measure import measure
assert __debug__
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    core=root/'components'
    exe=tmp/'display.exe'
    subprocess.run([os.environ.get('CC','gcc'),'-std=c17','-Wall','-Wextra','-Werror','-O2',
                    '-Imain','-I',core/'btl_button_core/include','-I',core/'btl_effect_core/include',
                    'tests/unit/display.c','main/button.c','main/app_fsm.c','main/effect_engine.c',
                    'main/screen.c',core/'btl_button_core/button_core.c','-o',exe],check=True,cwd=root)
    subprocess.run([exe],check=True)
    p.ROOT=tmp
    for drv in p.DRIVERS:
        for logic in (True,False):
            p.select('C',logic,drv)
            cfg=tomllib.loads((tmp/'wokwi.toml').read_text())
            old=tmp/cfg['wokwi']['vcdFile']
            old.write_bytes(b'protected')
            p.select('C',logic,drv)
            assert old.read_bytes()==b'protected'
            assert (tmp/tomllib.loads((tmp/'wokwi.toml').read_text())['wokwi']['vcdFile'])!=old
            assert json.loads((tmp/'diagram.json').read_text())==p.diagram('C',logic,drv)
            assert ('pnp' in [c['name'] for c in cfg['chip']])==(drv!='not')
    events=[(0,'11000001'),(100,'01000100'),(300100,'11000001'),(300150,'10000011')]
    res,*_=measure(events,list(p.PROFILES['C']))
    assert res['start']['debounced_candidates']==1 and res['start']['low_intervals'][0]['low_ms']==300
    assert not res['com']['inverse_mismatch_us']
    res,*_=measure([(0,'01000001'),(33000,'11000001')],list(p.PROFILES['C']))
    assert res['com']['inverse_mismatch_us']['COM_L']==33000
print('Display offline checks OK')
