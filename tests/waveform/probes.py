"""Create the Wokwi project offline, keeping acquisition profiles physically identical."""
from pathlib import Path
import json
ROOT=Path(__file__).resolve().parents[2]
A=dict(MOSI="esp:11",SCLK="esp:12",LATCH="esp:13",LEFT="esp:4",RIGHT="esp:5",
       OE_LED="esp:14",OE_SEG="esp:15",CASCADE="u1:Q7S")
COMMON={k:A[k] for k in ("LEFT","RIGHT","LATCH","OE_SEG")}
PROFILES={"A":A,"B1":dict(COMMON,**{k:"u2:Q"+str(i) for i,k in enumerate("ABCD")}),
          "B2":dict(COMMON,E="u2:Q4",F="u2:Q5",G="u2:Q6",COM_R="t2:C"),
          "C":dict(COMMON,OE_LED="esp:14",COM_L="t1:C",COM_R="t2:C",START="esp:8"),
          "D":dict(COMMON,OE_LED="esp:14",COM_L="t1:C",COM_R="t2:C",MODE="esp:2"),
          "E":A,"Q":{f"Q{i}":f"u1:Q{i}" for i in range(8)}}

DRIVERS = ("original", "direct", "not")

def diagram(profile,logic=False,driver="original"):
    if driver not in DRIVERS:
        raise ValueError(driver)
    parts=[]; wires=[]
    def part(model,name,x,y,rotate=0,**attrs):
        p=dict(type=model,id=name,left=x,top=y,attrs=attrs)
        if rotate:p['rotate']=rotate
        parts.append(p)
    def wire(a,b,color,*route):wires.append([a,b,color,list(route)])
    def res(name,x,y,value,rotate=0):part("wokwi-resistor",name,x,y,rotate,value=str(value))
    part("board-esp32-s3-devkitc-1","esp",0,90,flashSize="16",psramSize="8",psramType="octal")
    wire("esp:TX","$serialMonitor:RX","")
    wire("esp:RX","$serialMonitor:TX","")
    for i in range(8):
        x=205+i*68
        part("wokwi-led",f"l{i+1}",x,-211,color="red",label=f"L{i+1}",fps="500")
        res(f"r{i+1}",x-5,-137,470,90)
        wire(f"l{i+1}:A",f"r{i+1}:1","orange","v9")
        wire(f"r{i+1}:2",f"u1:Q{i}","orange",f"v{14+i*6}","*",f"v{13+i*6}" if i!=7 else "v-20")
        if i:wire(f"l{i+1}:C",f"l{i}:C","black","v6","*","v6")
    wire("l1:C","esp:GND.1","black","v6","h-53","*","h-28")
    for n,y in [(1,27),(2,245)]:
        u=f"u{n}"
        part("wokwi-74hc595",u,365,y)
        part("chip-c100n",f"c{n}",530,y)
        res(f"oe{n}",504,y-53,10000)
        wire(u+":MR",u+":VCC","red","v-19","*","v-19")
        wire(u+":VCC",f"c{n}:VCC","red","v-25","*","h-8")
        wire(u+":GND",f"c{n}:GND","black","v18","*","h9")
        wire(f"oe{n}:2",u+":VCC","red","h8","*","v-25")
        wire(f"oe{n}:1",u+":OE","#d946ef","h-20","*","v-12")
        wire(f"esp:{13+n}",u+":OE","#d946ef" if n==1 else "#8b5cf6",f"h{-57-8*n}", "*",f"v{-40-10*n}")
    wire("esp:3V3.1","u1:VCC","red","h-38","*","v-25")
    wire("esp:GND.2","u1:GND","black","h25","*","v18")
    for pin,color,dy in [("VCC","red",30),("GND","black",40),("STCP","#0ea5e9",56),("SHCP","#ef9e00",64)]:
        wire("u1:"+pin,"u2:"+pin,color,f"v{-dy if pin!='GND' else dy}",f"h{-165-dy}","*",f"v{-dy if pin!='GND' else dy}")
    for i,(pin,color) in enumerate([("DS","#08916a"),("SHCP","#ef9e00"),("STCP","#0ea5e9")]):
        wire("esp:"+str(11+i),"u1:"+pin,color,f"h{-26-i*8}","*",f"v{-30-i*9}")
    wire("u1:Q7S","u2:DS","#08916a","v-16","h-40","*","v-19")
    for i,seg in enumerate("ABCDEFG"):
        res("rs"+seg,644,70+36*i,470)
        wire(f"u2:Q{i}","rs"+seg+":1","green",f"v{16+i*6}","*",f"h{-17-6*i}")
        wire("rs"+seg+":2","d1:"+seg,"green",f"h{12+i*7}","*",f"v{(-1 if seg in 'ABFG' else 1)*(12+i*6)}")
        wire("d1:"+seg,"d2:"+seg,"green",f"v{(-1 if seg in 'ABFG' else 1)*(12+i*6)}","*",f"v{(-1 if seg in 'ABFG' else 1)*(12+i*6)}")
    for n,x in [(1,811),(2,957)]:
        part("wokwi-7segment",f"d{n}",x,132,digits="1",common="anode",color="red")
        part("chip-pnp",f"t{n}",x,352)
        res(f"rb{n}",x-88,360,1000)
        res(f"be{n}",x-12,439,10000)
        wire(f"esp:{3+n}",f"rb{n}:1","#2563eb" if n==1 else "#06b6d4",f"h{-84-n*9}", "*",f"h{-35-12*n}")
        wire(f"rb{n}:2",f"t{n}:B","blue","h5")
        wire(f"be{n}:1",f"t{n}:B","blue","h-16","*","h-10")
        wire(f"be{n}:2",f"t{n}:E","red","h12","*","h-5")
        wire(f"t{n}:E","u2:VCC" if n==1 else "t1:E","red",f"h{-19*n}","*","v-25" if n==1 else "h-19")
        for k in (1,2):
            wire(f"t{n}:C",f"d{n}:COM.{k}","blue",f"h{29+9*k}","*","v-49" if k==1 else "v42")
    for i,(pin,label,color) in enumerate([(8,"START / PAUSE","green"),(2,"MODE / AUTO","blue"),(10,"SPEED / LIGHT","yellow"),(18,"RESET","red")],1):
        x=14+174*(i-1)
        part("wokwi-pushbutton",f"sw{i}",x,606,key=str(i),color=color,label=f"{i}  {label}")
        res(f"pu{i}",x-29,535,10000,90)
        wire(f"pu{i}:1","esp:3V3.2" if i==1 else f"pu{i-1}:1","red","v-16","*","h-40" if i==1 else "v-16")
        wire(f"pu{i}:2",f"sw{i}:1.l","yellow","v16")
        wire(f"esp:{pin}",f"sw{i}:1.l","yellow",f"h{-11*i}","*",f"h{-12*i}")
        if i>1:wire(f"sw{i}:2.r","esp:GND.3" if i==2 else f"sw{i-1}:2.r","black","v22","*","h46" if i==2 else "v22")
    res("rd1",122,668,1000)
    wire("sw1:2.r","rd1:1","black","v22")
    wire("rd1:2","sw2:2.r","black","h14","*","v22")
    if logic:wire("sw1:2.r","sw2:2.r","black","v10","*","v10")
    # Direct drive avoids the ambiguous two-resistor input to each digital B.
    # Both controls still come from the scanner. Neither COM is held on.
    if driver == "direct":
        for n in (1, 2):
            wire(f"rb{n}:1", f"rb{n}:2", "#0e7490", "v-10", "*", "v-10")
    elif driver == "not":
        # Independent control experiment. Remove the whole base network, including
        # power wires, so no B/E/C pin or dangling resistor is left in the netlist.
        remove = {"rb1","rb2","be1","be2","t1","t2"}
        parts[:] = [p for p in parts if p["id"] not in remove]
        wires[:] = [w for w in wires if not any(pin.split(":")[0] in remove for pin in w[:2])]
        for n,x in [(1,811),(2,957)]:
            part("wokwi-gate-not",f"inv{n}",x,352)
            wire(f"esp:{3+n}",f"inv{n}:IN","blue")
            for k in (1,2):
                wire(f"inv{n}:OUT",f"d{n}:COM.{k}","blue")
    probes=PROFILES[profile]
    part("wokwi-logic-analyzer","la",-282,195,180,channelNames=",".join(probes),bufferSize="2000000")
    wire("la:GND","esp:GND.1","black","h12","*","h-22")
    for i,pin in enumerate(probes.values()):
        if driver=="not":
            pin={"t1:C":"inv1:OUT","t2:C":"inv2:OUT"}.get(pin,pin)
        wire(f"la:D{i}",pin,"#94a3b8",f"h{14+i*7}","*",f"h{-101+i*6}")
    return dict(version=1,author="HUST | V6B-DUAL-7SEG",editor="wokwi",parts=parts,connections=wires)

def select(profile,logic=True,driver="direct"):
    # Each selection reserves a fresh path. Stop before switching. If you start
    # twice without selecting again, Wokwi may reuse the current path.
    folder = ROOT / "captures"
    folder.mkdir(exist_ok=True)
    tag = "logic" if logic else "rd1"
    i = 1
    while True:
        path = folder / f"{profile}_probe_{tag}_{driver}_{i:03}.vcd"
        if not path.exists():
            break
        i += 1
    (ROOT/"diagram.json").write_text(json.dumps(diagram(profile,logic,driver),indent=2)+"\n")
    toml=f'''[wokwi]
version = 1
firmware = "build/flasher_args.json"
elf = "build/v6b_dual.elf"
vcdFile = "captures/{path.name}"

[[chip]]
name = "pnp"
binary = "pnp.chip.wasm"

[[chip]]
name = "c100n"
binary = "c100n.chip.wasm"
'''
    if driver=="not":
        toml=toml[:toml.index("[[chip]]")]+toml[toml.rindex("[[chip]]"):]
    (ROOT/"wokwi.toml").write_text(toml)
    print(profile, path.relative_to(ROOT), "RD1 bypass" if logic else "RD1 series", driver)
