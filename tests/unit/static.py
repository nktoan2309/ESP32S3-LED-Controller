"""Check protected originals, pins, net equivalence, image and ISR architecture. Offline only."""
from pathlib import Path
import hashlib, json, sys, tomllib
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/"tests/waveform"))
from probes import PROFILES,diagram,DRIVERS

if not __debug__:raise SystemExit("Run without -O")
cfg=tomllib.loads((root/'wokwi.toml').read_text())
capture=Path(cfg['wokwi']['vcdFile'])
profile=capture.stem.split('_')[0]
assert capture==Path('C_scan.vcd') and capture.suffix=='.vcd'
doc=json.loads((root/'diagram.json').read_bytes())
variants=[(logic,drv) for logic in (False,True) for drv in DRIVERS]
active=[(logic,drv) for logic,drv in variants if doc==diagram(profile,logic,drv)]
assert len(active)==1
logic,drv=active[0]
assert active==[(True,'direct')] and profile=='C'
assert {c['name'] for c in cfg['chip']}==({'c100n'} if drv=='not' else {'pnp','c100n'})
# Keep the original electrical checks below, then exercise every simulation variant.
for code in PROFILES:
    d=diagram(code)
    parts={p['id']:p for p in d['parts']}
    assert len(parts)==len(d['parts'])
    assert sum(p['type']=='wokwi-74hc595' for p in parts.values())==2
    assert all(p['attrs']['common']=='anode' for p in parts.values() if p['type']=='wokwi-7segment')
    edges={frozenset([a,b]) for a,b,*_ in d['connections']}
    assert len(edges)==len(d['connections'])
    nets={}
    for a,b,*_ in d['connections']:
        s=nets.get(a,{a})|nets.get(b,{b})
        for p in s:nets[p]=s
    def connected(*items):
        assert set(items)<=nets[items[0]],items
    def resistor(r,ohm,x,y):
        assert int(parts[r]['attrs']['value'])==ohm
        connected(r+':1',x);connected(r+':2',y)
    for i,ref in enumerate(PROFILES[code].values()):connected(f'la:D{i}',ref)
    pins=['esp:'+str(i) for i in [11,12,13,14,15,4,5,8,2,10,18]]
    assert len({frozenset(nets[p]) for p in pins+['esp:3V3.1','esp:GND.2','u1:Q7S','t1:C','t2:C']})==16
    connected('u1:DS','esp:11');connected('u1:Q7S','u2:DS')
    connected('u1:SHCP','u2:SHCP','esp:12');connected('u1:STCP','u2:STCP','esp:13')
    assert all(k not in nets for k in ('u2:Q7','u2:Q7S','d1:DP','d2:DP','esp:0','esp:35','esp:36','esp:37'))
    for n in (1,2):
        u=f'u{n}'; t=f't{n}'
        connected(u+':VCC','esp:3V3.1',u+':MR',t+':E',f'c{n}:VCC')
        connected(u+':GND','esp:GND.2',f'c{n}:GND')
        connected(u+':OE',f'esp:{13+n}')
        connected(t+':C',f'd{n}:COM.1',f'd{n}:COM.2')
        resistor(f'be{n}',10000,t+':B',t+':E')
        resistor(f'rb{n}',1000,f'esp:{3+n}',t+':B')
        resistor(f'oe{n}',10000,u+':OE',u+':VCC')
    for i in range(8):
        resistor(f'r{i+1}',470,f'l{i+1}:A',f'u1:Q{i}')
        connected(f'l{i+1}:C','esp:GND.1')
    for i,k in enumerate('ABCDEFG'):
        resistor('rs'+k,470,f'u2:Q{i}','d1:'+k)
        connected('d1:'+k,'d2:'+k)
    for i,p in enumerate([8,2,10,18],1):
        connected(f'esp:{p}',f'sw{i}:1.l')
        resistor(f'pu{i}',10000,'esp:3V3.2',f'esp:{p}')
        if i>1:connected(f'sw{i}:2.r','esp:GND.3')
    resistor('rd1',1000,'sw1:2.r','esp:GND.3')
    assert len({frozenset(nets[f'u{i}:Q{j}']) for i in [1,2] for j in range(9-i)})==15
    for bypass,driver in variants:
        variant=diagram(code,bypass,driver)
        rows=variant['connections']
        graph=set()
        ids={p['id'] for p in variant['parts']}
        for a,b,*_ in rows:
            assert all(pin.split(':')[0] in ids|{'$serialMonitor'} for pin in [a,b])
            graph.add(frozenset([a,b]))
        assert len(graph)==len(rows)
        assert (set(['sw1:2.r','sw2:2.r']) in graph)==bypass
        for i,target in enumerate(PROFILES[code].values()):
            if driver=='not':
                target={'t1:C':'inv1:OUT','t2:C':'inv2:OUT'}.get(target,target)
            assert {f'la:D{i}',target} in graph
        for n in (1,2):
            assert ({f'rb{n}:1',f'rb{n}:2'} in graph)==(driver=='direct')
            source=f't{n}:C'
            if driver=='not':
                source=f'inv{n}:OUT'
                assert f't{n}' not in ids and {f'esp:{3+n}',f'inv{n}:IN'} in graph
            for i in (1,2):
                assert {source,f'd{n}:COM.{i}'} in graph
print('Verified',len(variants)*len(PROFILES),'variants. Active:',active)
print('Wiring and probe sets:',*PROFILES,'active',profile)
for chip in cfg['chip']:
    p=root/chip['binary']
    assert p.read_bytes()[:4]==b'\0asm' and p.with_suffix('.json').exists()
flash=json.loads((root/cfg['wokwi']['firmware']).read_bytes())
assert flash['extra_esptool_args']['chip']=='esp32s3'
assert flash['flash_settings']==dict(flash_size='16MB',flash_mode='dio',flash_freq='80m')
for file in flash['flash_files'].values():assert (root/'build'/file).stat().st_size
app=(root/'build'/flash['app']['file']).read_bytes()
assert b'V6B-DUAL-7SEG' in app and app[176:208]==hashlib.sha256((root/cfg['wokwi']['elf']).read_bytes()).digest()
src=(root/'main/scanner.c').read_text(encoding='utf8')
isr=src[src.index('static bool IRAM_ATTR alarm_cb'):src.index('void scanner_start')]
assert not any(x in isr for x in ['printf','spi_device_', 'malloc','vTaskDelay','while ('])
assert 'gptimer_set_raw_count' not in src and 'auto_reload_on_alarm = true' not in src
assert 'GPTIMER_COUNT_UP' in src and 'GPTIMER_CLK_SRC_APB' in src and 'SPI2_HOST' in src
assert 'OFF();' in isr and isr.index('OFF();')<isr.index('blank_edge(')<isr.index('REG_WRITE(GPIO_OUT_W1TS_REG, LATCH)')
assert 'gptimer_set_alarm_action' in src and 'auto_reload_on_alarm = false' in src
assert 'PIN_OE' not in src
assert all(flag in (root/'sdkconfig').read_text() for flag in ['CONFIG_GPTIMER_ISR_CACHE_SAFE=y','CONFIG_GPTIMER_CTRL_FUNC_IN_IRAM=y','# CONFIG_SPIRAM is not set'])
print("STATIC CHECK PASSED",hashlib.sha256(app).hexdigest())
