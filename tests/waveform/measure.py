"""Offline scalar VCD analysis for V6B. Times in microseconds after timestamp reduction."""
import tomllib, argparse, csv, hashlib, json, math, re, statistics
from collections import Counter,defaultdict
from pathlib import Path
from probes import PROFILES,ROOT

DIGITS=[0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90]
GLYPHS=dict(zip('0123456789',DIGITS))
GLYPHS.update(F=0x8e,S=0x92,P=0x8c,A=0x88,U=0xc1,H=0x89,I=0xf9)
VALID=set(DIGITS+[0x8e,0x89,0x88,0xc1,0x8c,0xff])
def read(path,profile):
    with path.open(encoding='utf-8-sig') as stream:
        header=''
        for line in stream:
            header+=line
            if '$enddefinitions' in line:break
        pins=re.findall(r'\$var\s+\S+\s+1\s+(\S+)\s+(\S+)\s+\$end',header)
        if [p[1] for p in pins]!=list(PROFILES[profile]) or len(set(p[0] for p in pins))!=8:
            raise ValueError('Wrong capture channel order: '+str(pins))
        m=re.search(r'\$timescale\s+(\d+)\s*(ps|ns|us)\s+\$end',header)
        if not m: raise ValueError('Missing/unsupported timescale')
        tick=int(m[1])*{'ps':1,'ns':1000,'us':1000000}[m[2]]
        if not 0<tick<=1000000: raise ValueError('Resolution too coarse')
        yield tick/1e6
        keys={p[0]:i for i,p in enumerate(pins)}
        bits=['X']*8
        now=None
        prev=''
        for line in stream:
            for token in line.split():
                if token.startswith('#'):
                    nxt=int(token[1:])
                    if now is not None and nxt<now:raise ValueError('Nonmonotonic timestamps')
                    if now is not None and nxt!=now:
                        value=''.join(bits)
                        if value!=prev:yield now*tick/1e6,value
                        prev=value
                    now=nxt
                elif token[0] in '01xzXZ' and token[1:] in keys:
                    if now is None:now=0
                    bits[keys[token[1:]]]=token[0].upper()
                elif token not in ('$dumpvars','$end','$dumpall','$dumpon','$dumpoff'):
                    raise ValueError('Unexpected scalar token '+token)
        if now is not None:yield now*tick/1e6,''.join(bits)

def summary(x):
    if not x:return None
    ordered=sorted(x)
    return dict(n=len(x),min=min(x),max=max(x),mean=statistics.fmean(x),std=statistics.pstdev(x),
                p99=ordered[math.ceil(.99*len(x))-1])

def table(folder,name,rows):
    if not rows:return
    with (folder/(name+'.csv')).open('w',newline='',encoding='utf8') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)

def plot(folder,channels,events,frames,starts,errors):
    def emit(name,body,h):
        (folder/(name+'.svg')).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1100 {h}"><rect width="100%" height="100%" fill="#f7fafc"/><g font-family="Arial" font-size="15" fill="#142b47">'+body+'</g></svg>',encoding='utf8')
    if len(starts)>2:
        t0=starts[0][0]
        ys=[t-t0-i*1000 for i,(t,_) in enumerate(starts)]
        lim=max(1,max(map(abs,ys)))
        pts=' '.join(f'{75+i*964/(len(ys)-1):.2f},{182-y*117/lim:.2f}' for i,y in enumerate(ys))
        emit('phase',f'<text x="40" y="28">VCD · Sai lệch pha (µs) so với lưới 1000 µs · ±{lim:.3f}</text><path d="M75 182H1040" stroke="#91a0b5"/><polyline points="{pts}" fill="none" stroke="#03698a"/><text x="75" y="330">0</text><text x="890" y="330">Lượt {len(ys)-1}</text>',350)
        delta=[b[0]-a[0]-1000 for a,b in zip(starts,starts[1:])]
        lim=max(1,max(map(abs,delta)))
        pts=' '.join(f'{75+i*964/(len(delta)-1):.2f},{182-y*117/lim:.2f}' for i,y in enumerate(delta))
        emit('jitter',f'<text x="40" y="28">VCD · Jitter từng lượt (µs) · ±{lim:.3f}</text><path d="M75 182H1040" stroke="#91a0b5"/><polyline points="{pts}" fill="none" stroke="#d55325"/><text x="75" y="330">0</text><text x="890" y="330">Lượt {len(delta)}</text>',350)
    if len(events)<2:return
    center=starts[1][0] if len(starts)>1 else events[0][0]+20
    for name,lo,hi in [('timing',center-1040,center+120),('blank',center-16,center+6)]:
        x=lambda t:122+(t-lo)*935/(hi-lo)
        body=f'<text x="20" y="26">ĐO VCD · {name} · µs · LATCH đỏ, SPI preload xanh, blank vàng</text>'
        for j in range(9):
            t=lo+j*(hi-lo)/8
            body+=f'<path d="M{x(t)} 56V416" stroke="#cad6e3"/><text x="{x(t)-25}" y="440">{t:.2f}</text>'
        for frame in frames:
            a,b=frame['first_us'],frame['last_us']
            if a is not None and lo<a<b<hi:
                body+=f'<rect x="{x(a)}" y="54" width="{x(b)-x(a)}" height="355" fill="#c2eee2"/>'
        for i,ch in enumerate(channels):
            y=89+i*44
            body+=f'<text x="16" y="{y}">{ch}</text>'
            prev=None; d=''
            for t,bits in events:
                if t>hi:break
                val=bits[i]
                yy=y-(22 if val=='1' else 0 if val=='0' else 11)
                if t<=lo: d=f'M122 {yy}'
                elif prev!=val:
                    d+=f'H{x(t)}V{yy}' if d else f'M{x(t)} {yy}'
                    if ch=='LATCH' and val=='1' and prev=='0':
                        body+=f'<path d="M{x(t)} 45V413" stroke="#c42f17" stroke-dasharray="5 3"/>'
                prev=val
            if d:body+=f'<path d="{d}H1057" fill="none" stroke="#065c80" stroke-width="1.7"/>'
        if 'LEFT' in channels:
            for (t,bits),(end,_) in zip(events,events[1:]):
                if t>hi:break
                if end>lo and bits[channels.index('LEFT')]==bits[channels.index('RIGHT')]=='1':
                    body+=f'<rect x="{x(max(lo,t))}" y="48" width="{x(min(hi,end))-x(max(lo,t))}" height="362" fill="#ffbd29" opacity=".25"/>'
        emit(name,body,460)

def measure(events,names,pair=None,mask=None):
    err=Counter()
    metrics=defaultdict(list)
    starts=[]; slots=[]; frames=[]; history=[]; seen=Counter()
    last=None; start=None; side=None; previous_off=None; blank=None
    frozen_mask=None; have_left=False; blank_latches=0
    rises=[];falls=[];data=[];cascade=[]; latched=None; latch_t=None; changed=False
    oe={n:dict(low=0.,high=0.,last=None,up=None,unknown=0.) for n in names if n.startswith('OE_')}
    on=[0.,0.]; both=0.; matched=0; latch_count=0
    presses=[]
    signal_start=None
    com_bad=Counter()
    com_high=Counter()
    com_both=0
    for t,bits in events:
        v=dict(zip(names,bits))
        if last is None:
            old=v; last=t; begin=t
        dt=t-last
        if t-begin<5000 or ('LEFT' in names and (len(starts)<2 or t<starts[1][0]+120)):history.append((t,bits))
        def edge(k,a,b): return old.get(k)==a and v.get(k)==b
        if 'START' in names:
            if last==t and t==begin:
                initial=v['START']
                if initial=='0':signal_start=t
            if edge('START','1','0'):signal_start=t
            if old['START']=='0' and v['START']!='0' and signal_start is not None:
                presses.append(dict(start_us=signal_start,low_ms=(t-signal_start)/1000,
                                    release=v['START'],complete=(signal_start!=begin and v['START']=='1')))
                signal_start=None
            if old['START'] not in '01' and dt:err['unknown_START']+=1
        for k in ('LEFT','RIGHT'):
            c='COM_'+k[0]
            if c in names and dt>0:
                if old[c]=='1':com_high[c]+=dt
                if old[c]+old[k] not in ('01','10'):
                    com_bad[c]+=dt
                    err['COM_check']+=1
        if old.get('COM_L')==old.get('COM_R')=='1':com_both+=dt
        for k,state in oe.items():
            state[{'0':'low','1':'high'}.get(old[k],'unknown')]+=dt
            if edge(k,'1','0'):
                if state['last'] is not None:
                    period=t-state['last']
                    metrics[k+'_period_us'].append(period)
                    if state['up'] is not None and period>0:
                        metrics[k+'_low_pct'].append(100*(state['up']-state['last'])/period)
                state['last']=t;state['up']=None
            if edge(k,'0','1'):state['up']=t
        if 'LEFT' not in names:
            if set(bits)<=set('01'):seen[f'0x{int(bits[::-1],2):02X}']+=1
            else:err['unknown_output']+=1
            last=t;old=v;continue
        left,right=v['LEFT'],v['RIGHT']
        if left==right=='0' and (old['LEFT'],old['RIGHT'])!=('0','0'):err['overlap']+=1
        if old['LEFT']==old['RIGHT']=='0':
            both+=dt
            if not err['overlap']:err['overlap']+=1
        if (left+right).strip('01'):err['unknown_select']+=1
        for i,k in enumerate(('LEFT','RIGHT')):
            if old[k]=='0' and old['OE_SEG']=='0':on[i]+=dt
        if 'SCLK' in names:
            if edge('SCLK','0','1'):
                if v['LATCH']!='0':err['clock_latch_high']+=1
                rises.append(t);data.append(v['MOSI']);cascade.append(old['CASCADE'])
                if v['MOSI']!=old['MOSI']:err['mosi_same_tick']+=1
            if edge('SCLK','1','0') and rises:falls.append(t)
        if edge('LATCH','0','1'):
            if left+right!='11' or old['LEFT']+old['RIGHT']!='11':err['latch_not_inside_blank']+=1
            latch_t=t;latch_count+=1
            if previous_off is not None:blank_latches+=1
            if 'SCLK' in names:
                flags=[]
                if len(rises)!=16 or len(falls)!=16:flags.append('clock_count')
                if not falls or falls[-1]>=t or v['SCLK']!='0':flags.append('latch_before_end')
                if set(data)-set('01'):flags.append('unknown_data')
                if len(rises)==16:
                    if previous_off is not None and rises[0]<previous_off<=rises[-1]:
                        err['preload_crossed_off']+=1
                    if previous_off is not None and rises[0]>=previous_off:
                        err['preload_in_blank_or_recovery']+=1
                    if falls:metrics['last_fall_to_latch_us'].append(t-falls[-1])
                    metrics['spi_16period_us'].append((rises[-1]-rises[0])*16/15)
                    metrics['sclk_period_us'].extend(b-a for a,b in zip(rises,rises[1:]))
                if len(rises)==16 and set(data)<=set('01'):
                    if len(cascade)==16 and cascade[8:]!=data[:8]:err['cascade_check']+=1
                    latched=int(''.join(data),2)
                    if latched>>8 not in VALID:flags.append('invalid_glyph')
                    if mask is not None and latched&255!=mask:flags.append('wrong_led')
                    # Q7S can transition at the sample timestamp. Track it separately.
                else:latched=None
                if frames or rises:
                    if not frames and not changed and len(rises)!=16 and begin>0: flags=['partial_first']
                    err.update(flags)
                    frames.append(dict(latch_us=t,first_us=rises[0] if rises else None,last_us=falls[-1] if falls else None,
                        clocks=len(rises),falls=len(falls),word=f'{latched:04X}' if latched is not None else '',
                        cascade=''.join(cascade),flags='|'.join(flags)))
                rises=[];falls=[];data=[];cascade=[]
            changed=True
        current={'01':0,'10':1}.get(left+right)
        if current!=side:
            if side is not None and start is not None:
                active=t-start
                metrics['active_us'].append(active)
                metrics['active_'+str(side)+'_us'].append(active)
                slots.append(dict(start_us=start,side='LR'[side],active_us=active,blank_before_us=blank,word=f'{latched:04X}' if latched is not None else ''))
                previous_off=t;blank_latches=0
            if current is not None:
                start=t if t!=begin else None
                if start is not None:
                    if starts and starts[-1][1]==current:err['wrong_order']+=1
                    starts.append((t,current))
                    if previous_off is not None:
                        if blank_latches>1:err['extra_latch']+=1
                        blank=t-previous_off
                        metrics['blank_us'].append(blank)
                        if latch_t is None or not previous_off<latch_t<t:err['missing_latch']+=1
                        else:
                            metrics['off_to_latch_us'].append(latch_t-previous_off)
                            metrics['latch_to_on_us'].append(t-latch_t)
                    if 'SCLK' in names and latched is not None:
                        if current==0:
                            frozen_mask=latched&255; have_left=True
                        elif have_left and (latched&255)!=frozen_mask:err['mask_torn']+=1
                    if pair and 'SCLK' in names and latched is not None:
                        matched+=1
                        if latched>>8!=GLYPHS[pair[current]]:err['wrong_pair']+=1
            side=current
        if current is not None and v['OE_SEG']=='0' and pair:
            for i,k in enumerate('ABCDEFG'):
                if k in names and old.get(k)!=None:
                    expected=str(GLYPHS[pair[current]]>>i&1)
                    if v[k]!=expected:err['segment_'+k]+=1
                    matched+=1
        last=t;old=v
    if last is None or last<=begin:raise ValueError('No interval in window')
    if rises:err['partial_end']+=1
    if 'LEFT' in names and not starts:err['no_select_edges']+=1
    for (a,_),(b,_) in zip(starts,starts[1:]):
        dt=b-a
        metrics['slot_us'].append(dt);metrics['jitter_us'].append(dt-1000)
        if dt>=1500:err['inferred_missing_slots']+=max(1,round(dt/1000)-1)
    for i,(t,s) in enumerate(starts):
        metrics['phase_error_us'].append(t-starts[0][0]-i*1000)
    for side in (0,1):
        times=[t for t,s in starts if s==side]
        for i,(a,b) in enumerate(zip(times,times[1:])):
            metrics['refresh_'+str(side)+'_Hz'].append(1e6/(b-a))
        by_start={r['start_us']:r for r in slots}
        for a,b in zip(times,times[1:]):
            if a in by_start:metrics['duty_'+str(side)+'_pct'].append(100*by_start[a]['active_us']/(b-a))
    if 'SCLK' in names and not frames:err['no_spi_frames']+=1
    period=metrics.get('slot_us',[])
    for k,state in oe.items():
        state['window_low_pct']=100*state['low']/(last-begin)
        freq=metrics.get(k+'_period_us')
        if freq:metrics[k+'_Hz']=[1e6/x for x in freq]
    result=dict(begin_us=begin,end_us=last,overlap_us=both,latches=latch_count,decoded_frames=len(frames),
                pair_checks=matched,flags=dict(err),pwm=oe,outputs=dict(seen),
                drift_us_per_slot=(statistics.fmean(period)-1000 if period else None),
                metrics={k:summary(x) for k,x in metrics.items()})
    result['nominal_exceedances']={'active_above_995us':sum(x>995.000001 for x in metrics.get('active_us',[])),
       'duty_above_49_75pct':sum(x>49.750001 for k in ('duty_0_pct','duty_1_pct') for x in metrics.get(k,[]))}
    if 'OE_SEG' in names:result['effective_select_low_and_oe_low_pct']=[100*x/(last-begin) for x in on]
    if 'START' in names:
        if signal_start is not None:
            presses.append(dict(start_us=signal_start,low_ms=(last-signal_start)/1000,
                                release='open',complete=False))
        result['start']=dict(initial=initial,final=old['START'],low_intervals=presses,
            debounced_candidates=sum(p['complete'] and p['low_ms']>=30 for p in presses))
    if 'COM_R' in names:
        result['com']=dict(high_us=dict(com_high),inverse_mismatch_us=dict(com_bad),
                           both_high_us=com_both if 'COM_L' in names else None)
    return result,frames,slots,history,starts

def window(stream,lo,hi):
    prev=previous=None
    for t,b in stream:
        if t<lo:prev=previous=b;continue
        if prev is not None and t>lo:yield lo,prev
        prev=None
        if t>hi:
            if hi>lo and previous is not None:yield hi,previous
            break
        previous=b
        yield t,b

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('profile',choices=PROFILES)
    p.add_argument('--file',type=Path)
    p.add_argument('--from-ms',type=float,default=0)
    p.add_argument('--to-ms',type=float,default=math.inf)
    p.add_argument('--tail-ms',type=float,help='analyze a declared suffix, relative to the final timestamp')
    p.add_argument('--pair')
    p.add_argument('--mask',type=lambda x:int(x,0))
    p.add_argument('--led',type=int,choices=range(0,101,20))
    p.add_argument('--display',type=int,choices=range(0,101,20))
    a=p.parse_args()
    if a.pair and (len(a.pair)!=2 or any(c not in GLYPHS for c in a.pair)):p.error('Need two supported glyphs')
    path=a.file
    if not path:
        active=ROOT/tomllib.loads((ROOT/'wokwi.toml').read_text(encoding='utf8'))['wokwi']['vcdFile']
        if active.stem.split('_')[0]!=a.profile:
            p.error('Different active profile. Specify --file captures/<name>.vcd')
        path=active
    if not path.is_file():p.exit(2,'MANUAL TEST REQUIRED: '+str(path)+'\n')
    if a.tail_ms is not None:
        if a.tail_ms<=0 or a.from_ms or math.isfinite(a.to_ms):p.error('Use a positive --tail-ms alone')
        src=read(path,a.profile);next(src)
        end=None
        for end,_ in src:pass
        if end is None:p.error('empty capture')
        a.from_ms=max(0,end/1000-a.tail_ms)
    stream=read(path,a.profile);tick=next(stream)
    names=list(PROFILES[a.profile])
    data,frames,slots,history,starts=measure(window(stream,a.from_ms*1000,a.to_ms*1000),names,a.pair,a.mask)
    digest=hashlib.sha256(path.read_bytes()).hexdigest()
    folder=ROOT/'results'/f'{a.profile}_{digest[:10]}_{a.from_ms}_{a.to_ms}_{a.pair}_{a.mask}_{a.led}_{a.display}'
    folder.mkdir(exist_ok=True,parents=True)
    data.update(sha256=digest,profile=a.profile,tick_us=tick,expected_pair=a.pair,expected_led_mask=a.mask)
    errors=[]; review=[]
    if 'start' in data:
        print("START",data['start'])
        if not data['start']['debounced_candidates']:review.append("no complete START pulse >=30ms")
    if 'com' in data:
        print("COM",data['com'])
        if data['com']['both_high_us']:errors.append("COM overlap")
    metrics=data['metrics']
    def bounds(k,lo,hi,n=1):
        m=metrics.get(k)
        if not m or m['n']<n:review.append('insufficient '+k)
        elif m['min']<lo-1e-6 or m['max']>hi+1e-6:errors.append(k)
    if 'LEFT' in names:
        bounds('slot_us',998,1002,1000 if a.profile=='C' else 2)
        bounds('blank_us',4,6)
        bounds('active_us',993,997)
        for i in '01':
            bounds('refresh_'+i+'_Hz',499,501)
            bounds('duty_'+i+'_pct',49.60,49.90)
        if abs(data['drift_us_per_slot'] or 0)>.01:errors.append('drift')
        if tick>.1:review.append('resolution')
    if 'SCLK' in names:bounds('sclk_period_us',.99,1.01,15)
    if a.profile=='D' and (a.led is None or a.display is None):review.append('specify both expected levels')
    if a.profile in ('B1','B2') and not a.pair:review.append('specify --pair')
    if a.pair and not data['pair_checks']:review.append('no pair samples')
    for k,expected in [('OE_LED',a.led),('OE_SEG',a.display)]:
        if expected is None:continue
        signal=data['pwm'].get(k)
        if not signal or signal['unknown']:review.append(k);continue
        if expected in (0,100):
            if signal['window_low_pct']!=expected:errors.append(k+' DC')
        else:
            bounds(k+'_Hz',1980,2020,10);bounds(k+'_low_pct',expected-1,expected+1,10)
    for flag in data['flags']:
        (review if flag in ('mosi_same_tick','partial_first','partial_end','unknown_select','COM_check','cascade_check') else errors).append(flag)
    data.update(out_of_bounds=errors,review=review,expected_pwm=[a.led,a.display])
    table(folder,'spi',frames);table(folder,'slots',slots)
    plot(folder,names,history,frames,starts,errors)
    (folder/'summary.json').write_text(json.dumps(data,indent=2))
    print(folder,'\nFlags',data['flags'],'\nOutside limits',errors,'\nReview',review)
    for k in ('slot_us','blank_us','active_us','jitter_us','phase_error_us'):
        if k in metrics:print(k,metrics[k])
    return 1 if errors else 2 if review else 0

if __name__=='__main__':raise SystemExit(main())
