"""Isolated unit tests. All samples live in RAM. No simulated evidence is exported."""
from pathlib import Path
import sys, unittest
from unittest.mock import Mock,patch
from xml.etree import ElementTree as ET
from io import StringIO
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tests/waveform"))
from measure import read,measure,PROFILES,plot,window
class Decode(unittest.TestCase):
    def test_equal_ticks(self):
        stream=Mock()
        defs=''.join(f'$var wire 1 {i} {s} $end\n' for i,s in enumerate(PROFILES['C']))
        stream.open.return_value=StringIO('$timescale 1ns $end\n'+defs+'$enddefinitions $end\n#0\n10\n11\n#50\n00\n#50\n01\n#100\n10\n')
        tick,x,y,z=read(stream,'C')
        self.assertEqual((tick,x[1][:2],y[1][:2],z[0]),(.001,'11','00',.1))
    def test_overlap(self):
        d,*_=measure([(0,'11111111'),(5,'00111111'),(10,'11111111')],list(PROFILES['C']))
        self.assertEqual(d['overlap_us'],5)
    def test_spi(self):
        data='1010010000000001'
        seq=[(0,'00111000'),(1,'00011000')]
        for i,b in enumerate(data):
            seq.extend([(i+2,b+'0011000'),(i+2.25,b+'1011000'),(i+2.75,b+'0011000')])
        seq.extend([(19,'10111000'),(20,'10101000'),(1015,'10111000')])
        d,f,*_=measure(seq,list(PROFILES['A']),'25',1)
        self.assertEqual(f[0]['word'],'A401')
        self.assertEqual(d['metrics']['active_us']['mean'],995)
        self.assertNotIn('wrong_pair',d['flags'])
        d,*_=measure(seq[:4]+seq[-3:],list(PROFILES['A']))
        self.assertIn('clock_count',d['flags'])
    def test_period(self):
        events=[(0,'11000000')]
        for i in range(6):
            events.extend([(i*1000+2,'11100000'),(i*1000+5,('01' if i%2==0 else '10')+'100000'),
                           (i*1000+10,('01' if i%2==0 else '10')+'000000'),(i*1000+1000,'11000000')])
        d,frames,slots,hist,starts=measure(events,list(PROFILES['C']))
        with patch.object(Path,'write_text') as write:
            plot(Path('unused'),list(PROFILES['C']),hist,frames,starts,[])
            self.assertEqual(write.call_count,4)
            for a in write.call_args_list:ET.fromstring(a.args[0])
        self.assertEqual(d['metrics']['blank_us']['p99'],5)
        self.assertEqual(d['metrics']['refresh_1_Hz']['mean'],500)
        self.assertEqual(d['drift_us_per_slot'],0)
    def test_duty(self):
        names=list(PROFILES['D'])
        samples=[(0,'01110010'),(200,'01111010'),(300,'01101010'),(500,'01100010'),
                 (700,'01101010'),(800,'01111010'),(1000,'01110010')]
        d,*_=measure(samples,names)
        self.assertEqual(d['pwm']['OE_LED']['window_low_pct'],40)
        self.assertEqual(d['pwm']['OE_SEG']['window_low_pct'],50)
        self.assertEqual(d['effective_select_low_and_oe_low_pct'],[50,0])
        self.assertEqual(d['metrics']['OE_LED_Hz']['mean'],2000)
        self.assertEqual(list(window(samples,100,250)),[(100,samples[0][1]),(200,samples[1][1]),(250,samples[1][1])])
    def test_unsafe_latch(self):
        names=list(PROFILES['A'])
        d,*_=measure([(1,'00001000'),(2,'00101000'),(3,'00111000')],names)
        self.assertIn('latch_not_inside_blank',d['flags'])
if __name__ == '__main__':
    unittest.main()
