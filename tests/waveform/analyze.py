"""Phân tích VCD scalar Wokwi, Python 3.11+, chỉ đọc đầu vào. Mọi quyết định ngưỡng trên số nguyên fs."""
from pathlib import Path
import argparse, bisect, csv, hashlib, json, math, re, statistics as st, tomllib
from collections import Counter

US = 10**9
NA = 'NOT AVAILABLE'
PINS = dict(LEFT='esp:4', RIGHT='esp:5', LATCH='esp:13', OE_SEG='esp:15', OE_LED='esp:14',
            COM_L='t1:C', COM_R='t2:C', START='esp:8', MOSI='esp:11', SCLK='esp:12', CASCADE='u1:Q7S')
def digest(f):
    with f.open('rb') as data:
        return hashlib.file_digest(data,'sha256').hexdigest()

def dump(p,data):
    p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf8')

def table(p,rows,keys):
    with p.open('w',encoding='utf8',newline='') as f:
        w=csv.DictWriter(f,fieldnames=keys)
        w.writeheader()
        w.writerows(rows)

def summary(values):
    a=sorted(values)
    if not a:return {'n':0,'status':NA}
    z=dict(n=len(a),min=a[0],mean=st.fmean(a),median=st.median(a),max=a[-1],std=st.pstdev(a))
    for p in (90,95,99,99.9):
        z['p'+str(p)]=a[math.ceil(len(a)*p/100)-1]
    return z

def mapping(diagram,toml,vcd,names):
    doc=json.loads(diagram.read_bytes())
    cfg=tomllib.loads(toml.read_text('utf-8-sig'))['wokwi']
    if Path(cfg['vcdFile']).name!=vcd.name:raise ValueError('VCD khác cấu hình')
    attrs=next(p['attrs'] for p in doc['parts'] if p['id']=='la')
    if attrs['channelNames'].split(',')!=names:raise ValueError('Thứ tự kênh không khớp sơ đồ')
    edges={frozenset(w[:2]) for w in doc['connections']}
    for i,n in enumerate(names):
        if {'la:D'+str(i),PINS[n]} not in edges:raise ValueError(n+' sai net')
    if 'COM_L' in names:
        for i in '12':
            for j in '12':
                if {'t'+i+':C','d'+i+':COM.'+j} not in edges:raise ValueError('COM sai')
    return dict(pins=[(i,k,PINS[k]) for i,k in enumerate(names)],buffer=int(attrs['bufferSize']),
                diagram_sha256=digest(diagram),toml_sha256=digest(toml),vcdFile=cfg['vcdFile'])

def parse(vcd,diagram=None,toml=None):
    # Chỉ giữ các thay đổi có ích cho chọn, COM, OE, chốt và START.
    with vcd.open(encoding='utf-8-sig') as f:
        hdr=''
        for line in f:
            hdr+=line
            if '$enddefinitions' in line:break
        m=re.search(r'\$timescale\s+(\d+)\s*(s|ms|us|ns|ps|fs)\s*\$end',hdr)
        if not m:raise ValueError('Không đọc được timescale')
        tick=int(m[1])*1000**['fs','ps','ns','us','ms','s'].index(m[2])
        wires=re.findall(r'\$var\s+\S+\s+1\s+(\S+)\s+(\S+)\s+\$end',hdr)
        ids=dict(wires); names=list(ids.values())
        if len(wires)!=len(ids) or len(names)!=len(set(names)) or not {'LEFT','RIGHT'}<=set(names):
            raise ValueError('Kênh không đơn nghĩa hoặc thiếu GPIO chọn')
        meta=mapping(diagram,toml,vcd,names) if diagram else {}
        state={v:'x' for v in names if v not in ('MOSI','SCLK','CASCADE')}
        samples=[];time=None;nt=nv=nx=0;dirty=False;conflicts=0;seen={}
        for raw in f:
            l=raw.strip()
            if not l or l in ('$dumpvars','$end','$dumpall'):continue
            if l[0]=='#':
                stamp=int(l[1:])*tick;nt+=1
                if time is not None and stamp<time:raise ValueError('Timestamp giảm')
                if time!=stamp:
                    if time is not None and (dirty or not samples):samples.append((time,state.copy()))
                    time=stamp;dirty=False;seen.clear()
            elif l[0].lower() in '01xz' and l[1:] in ids:
                if time is None:time=0
                k=ids[l[1:]];a=l[0].lower();nv+=1;nx+=a in 'xz'
                if k not in state:continue
                if k in seen and seen[k]!=a:conflicts+=1
                seen[k]=a
                if state[k]!=a:dirty=True;state[k]=a
            else:raise ValueError('Không hỗ trợ bản ghi này, dừng thay vì suy diễn: '+l[:50])
        if time is None:raise ValueError('VCD rỗng')
        samples.append((time,state.copy()))
    meta.update(file=vcd.name,sha256=digest(vcd),timescale_fs=tick,markers=nt,values=nv,xz_events=nx,
                repeated_changes_same_tick=conflicts,first_us=samples[0][0]/US,end_us=time/US,
                duration_us=(time-samples[0][0])/US,possible_buffer_limit=nt>=meta.get('buffer',math.inf))
    return meta,samples

def spans(samples,fn):
    intervals=[];start=samples[0][0];status=fn(samples[0][1])
    for t,s in samples[1:]:
        new=fn(s)
        if new!=status:
            intervals.append((start,t,status));start=t;status=new
    intervals.append((start,samples[-1][0],status))
    return intervals

def channel(s,n,active):
    a=s.get(n,'x')
    return None if a in 'xz' else a==active

def both(v):
    if None in v:return '?'
    return ['off','R','L','both'][2*int(v[0])+int(v[1])]

def ratios(ns):
    a=sorted(ns);n=len(a)
    if not n:return {'n':0,'status':NA}
    c={'lt4':sum(x<4*US for x in a),'gt10':sum(x>10*US for x in a)}
    for label,lo,hi in [('R0',4,6),('R1',4,10)]:
        c[label]=sum(lo*US<=x<=hi*US for x in a)
        c[label+'_fail']=n-c[label]
    return {'n':n,'counts':c,'percent':{k:100*v/n for k,v in c.items()}}

def analyze(samples,track):
    left,right,on=('LEFT','RIGHT','0') if track=='CTRL' else ('COM_L','COM_R','1')
    if not {left,right}<=samples[0][1].keys():return {'status':NA},[],[],[]
    sig=spans(samples,lambda s:both([channel(s,k,on) for k in [left,right]]))
    oe=spans(samples,lambda s:channel(s,'OE_SEG','0'))
    oe_times=[a for a,b,v in oe]
    def enabled(a,b):
        j=bisect.bisect_right(oe_times,a)-1
        total=0
        while j<len(oe) and oe[j][0]<b:
            x,y,state=oe[j];j+=1
            if state is None:return None
            if state:total+=min(y,b)-max(x,a)
        return total
    latch=[t for (_,p),(t,s) in zip(samples,samples[1:]) if p.get('LATCH')=='0' and s.get('LATCH')=='1']
    bad_latch=[(a,b) for a,b,w in spans(samples,lambda s:s.get('LATCH','x') in 'xz') if w]
    rises_while_selected=sum(1 for a,b,w in sig if w in ('L','R','both')
                             for _ in range(bisect.bisect_right(latch,a),bisect.bisect_left(latch,b)))
    events=[];overlap=[];chunks=[];periods=[];rows=[];unknown=0
    def event(kind,a,b,reason):
        events.append(dict(track=track,event=kind,start_us=a/US,end_us=b/US,duration_us=(b-a)/US,note=reason))
    run=[]
    for i,(a,b,w) in enumerate(sig):
        if w in ('?','both'):
            if run:chunks.append(run);run=[]
            if w=='?':
                unknown+=b-a;event('XZ',a,b,'Chưa biết mức, không nối qua khoảng này')
            else:
                en=enabled(a,b)
                event('overlap',a,b,'Không phải blank. OE2 LOW (µs) '+str(NA if en is None else en/US))
                if b>a:overlap.append((b-a,en))
            continue
        if w=='off':
            if i==0:event('startup',a,b,'Trước lượt bật đầu tiên, chưa có cạnh tắt cũ')
            elif i==len(sig)-1:event('trailing_off',a,b,'Thiếu lượt bật sau')
            elif sig[i-1][2] in ('?','both') or sig[i+1][2] in ('?','both'):
                event('unpaired_off',a,b,'Kề X/Z hoặc overlap')
            continue
        start_ok=i>0 and sig[i-1][2] not in ('?','both')
        end_ok=i+1<len(sig) and sig[i+1][2] not in ('?','both')
        if not start_ok:event('open_start',a,b,'Không thấy bật hợp lệ. Không tính active và chu kỳ từ cạnh này')
        if not end_ok:event('open_end',a,b,'Không thấy tắt hợp lệ. Không tính active, vẫn dùng cạnh bật nếu có')
        run.append((a,b,w,start_ok,end_ok))
    if run:chunks.append(run)
    blanks=[];active={'L':[],'R':[]};selections=0;slots=[];first=None
    for block,run in enumerate(chunks):
        last={};phase0=None;index=0
        for j,(a,b,w,ok,closed) in enumerate(run):
            if ok:
                selections+=1
                if first is None:first=a
                if phase0 is None:phase0=a
                phase=(a-phase0)-index*1000*US;index+=1
                if closed:active[w].append((b-a)/US)
                if w in last:
                    p,stop,prev_j=last[w];frame=a-p
                    if frame>0:
                        periods.append(dict(track=track,side=w,on_us=p/US,next_on_us=a/US,frame_us=frame/US,
                                            active_us=(stop-p)/US,refresh_Hz=1e15/frame,duty_pct=100*(stop-p)/frame,
                                            skipped_or_repeated=(j-prev_j!=2 or not 1500*US<frame<2500*US)))
                if closed:last[w]=(a,b,j)
            if not closed or j+1==len(run):continue
            c,_,n,n_ok,_=run[j+1]
            if not n_ok:continue
            slot=c-a;blank=c-b;tag=w+n;en=enabled(b,c)
            gate=NA if en is None else 'LOW' if en==blank else 'HIGH' if en==0 else 'mixed'
            if w==n:event('same_side',b,c,'Không xen kẽ. Giữ để kiểm tra, không gọi là đổi số')
            if ok:
                slots.append(slot/US)
                if slot>=1500*US:event('long_slot',a,c,'≥1,5 ms. Giữ số đo, không suy ra bộ đếm ISR')
            if blank==0:event('zero_blank',b,c,'Đổi ngay cùng timestamp')
            ls=latch[bisect.bisect_right(latch,b):bisect.bisect_left(latch,c)]
            boundary=any(bisect.bisect_right(latch,x)>bisect.bisect_left(latch,x) for x in (b,c))
            clean=not any(x<=c and y>=b for x,y in bad_latch)
            valid=len(ls)==1 and not boundary and clean
            if not valid:event('latch_unknown' if not clean else 'latch_count',b,c,'Không xác định được duy nhất một cạnh chốt bên trong')
            if w!=n:blanks.append(blank)
            rows.append(dict(track=track,block=block,direction=tag,on_us=a/US if ok else '',off_us=b/US,
                             latch_us=ls[0]/US if valid else '',next_on_us=c/US,blank_us=blank/US,
                             off_latch_us=(ls[0]-b)/US if valid else '',latch_on_us=(c-ls[0])/US if valid else '',
                             active_us=(b-a)/US if ok else '',slot_us=slot/US if ok else '',
                             jitter_us=(slot-1000*US)/US if ok else '',phase_us=phase/US if ok else '',
                             ratio_actual_pct=100*blank/slot if ok else '',oe2_blank=gate,
                             oe2_low_active_us=enabled(a,b)/US if ok and enabled(a,b)!=None else '',
                             R0=int(4*US<=blank<=6*US),R1=int(4*US<=blank<=10*US)))
    swaps=[x for x in rows if x['direction'] in ('LR','RL')]
    z=dict(selections=selections,complete=len(swaps),startup_or_first_on_us=first/US if first!=None else NA,
           events=dict(Counter(e['event'] for e in events)),unknown_us=unknown/US,
           overlap_count=len(overlap),overlap_max_us=max([n for n,_ in overlap],default=0)/US,
           overlap_us=sum(n for n,_ in overlap)/US,
           overlap_oe2_low_us=sum(n for _,n in overlap)/US if all(n!=None for _,n in overlap) and 'OE_SEG' in samples[0][1] else NA,
           latch_rises=len(latch) if 'LATCH' in samples[0][1] else NA,rises_inside_selection=rises_while_selected,
           ranges=ratios(blanks),oe2_split=dict(Counter(x['oe2_blank'] for x in swaps)))
    for seg in ['LR','RL','all']:
        v=swaps if seg=='all' else [x for x in swaps if x['direction']==seg]
        z[seg]={k:summary(x[k] for x in v if x[k]!='') for k in
                ['blank_us','off_latch_us','latch_on_us','ratio_actual_pct','phase_us']}
        z[seg]['ranges']=ratios([round(x['blank_us']*US) for x in v])
    z['slots']=summary(slots);z['jitter']=summary(x-1000 for x in slots)
    z['deltas']={'slot_violation':sum(abs(x-1000)>2 for x in slots),
                 'active_violation':sum(abs(x-995)>2 for x in active['L']+active['R']),
                 'estimated_lost_slots':sum(max(0,math.floor(x/1000+.5)-1) for x in slots),
                 'ratio_actual_over1':sum(x['ratio_actual_pct']!='' and x['ratio_actual_pct']>1 for x in swaps),
                 'mean_slot_minus_1000_us':st.fmean(slots)-1000 if slots else NA}
    for side in 'LR':
        v=[p for p in periods if p['side']==side]
        z[side]={k:summary(p[k] for p in v) for k in ['refresh_Hz','duty_pct','frame_us']}
        z[side].update(active_us=summary(active[side]),refresh_fail=sum(not 499<=p['refresh_Hz']<=501 for p in v),
                       duty_fail=sum(not 49.60<=p['duty_pct']<=49.90 for p in v),
                       duty_lt495=sum(p['duty_pct']<49.5 for p in v),active_fail=sum(not 993<=x<=997 for x in active[side]))
    z['duty_L_minus_R_pp']=z['L']['duty_pct']['mean']-z['R']['duty_pct']['mean'] if all(z[i]['duty_pct']['n'] for i in 'LR') else NA
    return z,rows,periods,events

def run(vcd,diagram,toml,dest):
    meta,samples=parse(vcd,diagram,toml)
    dest.mkdir(parents=True,exist_ok=True)
    report={'input':meta}
    oe=[]
    for a,b,w in spans(samples,lambda s:channel(s,'OE_SEG','0')):
        oe.append(dict(start_us=a/US,end_us=b/US,level=NA if w==None else 'LOW' if w else 'HIGH',duration_us=(b-a)/US))
    table(dest/'oe2.csv',oe,oe[0].keys())
    report['oe2_us']={k:sum(x['duration_us'] for x in oe if x['level']==k) for k in ('LOW','HIGH',NA)}
    if 'START' in samples[0][1]:
        pulses=spans(samples,lambda s:channel(s,'START','0'))
        report['start_low_ge30ms']=[(a/US/1000,(b-a)/US/1000) for a,b,w in pulses if w and b-a>=30000*US]
    if 'COM_L' in samples[0][1]:
        def mismatch(s):
            pairs=[(channel(s,n,'0'),channel(s,m,'1')) for n,m in [('LEFT','COM_L'),('RIGHT','COM_R')]]
            return any(a!=b and a!=None and b!=None for a,b in pairs)
        report['mismatch_us']=sum(b-a for a,b,w in spans(samples,mismatch) if w)/US
    for track in ['CTRL','COM']:
        result,rows,periods,events=analyze(samples,track)
        report[track]=result
        for name,data in [('transitions',rows),('frames',periods),('events',events)]:
            if data:table(dest/(track+'_'+name+'.csv'),data,data[0].keys())
    dump(dest/'summary.json',report)
    print(meta['file'],report['CTRL'].get('ranges'),report['COM'].get('ranges',NA))
    return report

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('vcd',type=Path)
    a.add_argument('output',type=Path,help='Thư mục mới')
    args=a.parse_args()
    root=Path(__file__).resolve().parents[2]
    if args.output.exists():raise SystemExit('Chọn thư mục mới')
    run(args.vcd,root/'diagram.json',root/'wokwi.toml',args.output)
