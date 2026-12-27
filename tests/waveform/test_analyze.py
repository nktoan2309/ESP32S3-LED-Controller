"""Các fixture nằm trong thư mục tạm. Chỉ kiểm bộ phân tích, không làm bằng chứng V6B."""
import unittest,tempfile
from pathlib import Path
from analyze import parse,analyze,summary,NA

class Test(unittest.TestCase):
    def trace(self,changes,scale='1 us',track='CTRL'):
        names='LEFT RIGHT LATCH OE_SEG COM_L COM_R'.split()
        data='$timescale '+scale+' $end\n'+''.join('$var wire 1 '+str(i)+' '+k+' $end\n' for i,k in enumerate(names))+'$enddefinitions $end\n'
        for t,state in changes:
            for j,c in enumerate(state):
                if c!='-':data+=f'#{t}\n{c}{j}\n'
        with tempfile.TemporaryDirectory() as tmp:
            f=Path(tmp)/'test.vcd'
            f.write_text(data,encoding='utf8')
            _,s=parse(f)
            return analyze(s,track)
    def blank(self,width,unit='1us'):
        return self.trace([(0,'110000'),(2,'01--10'),(10,'11--00'),(12,'--1'),(10+width,'10--01'),(30,'11--00')],unit)
    def test_inclusive(self):
        for x,old,new in [(3,0,0),(4,1,1),(6,1,1),(7,0,1),(10,0,1),(11,0,0)]:
            s,m,_,_=self.blank(x)
            self.assertEqual((m[0]['R0'],m[0]['R1']),(old,new))
            self.assertEqual(s['complete'],1)
    def test_scale(self):
        self.assertEqual(self.blank(5,'10 ns')[1][0]['blank_us'],0.05)
    def test_simultaneous(self):
        for track in ('CTRL','COM'):
            s,m,_,_=self.trace([(0,'110000'),(2,'10--01'),(4,'01--10'),(5,'11--00')],track=track)
            self.assertEqual((s['overlap_count'],m[0]['blank_us'],m[0]['R1']),(0,0,0))
    def test_overlap(self):
        s,m,_,_=self.trace([(0,'110100'),(2,'01'),(4,'00'),(5,'---0'),(8,'10'),(9,'11')])
        self.assertEqual((s['overlap_count'],s['overlap_max_us'],s['overlap_oe2_low_us'],len(m)),(1,4,3,0))
    def test_unknown(self):
        for ch in 'xZ':
            s,m,_,_=self.trace([(0,'1100'),(1,'01'),(2,ch+'1'),(6,'11'),(7,'10'),(10,'11')])
            self.assertEqual((s['unknown_us'],len(m)),(4,0))
    def test_missing_latch(self):
        s,m,_,_=self.trace([(0,'1100'),(1,'01'),(2,'11'),(7,'10')])
        self.assertEqual((s['events']['latch_count'],m[0]['latch_us'],m[0]['blank_us']),(1,'',5))
    def test_truncated(self):
        s,m,_,_=self.trace([(0,'0100'),(2,'11'),(7,'10'),(9,'10')])
        self.assertEqual((s['events']['open_start'],s['events']['open_end'],len(m),s['slots']['n']),(1,1,1,0))
    def test_missing_side(self):
        s,m,_,_=self.trace([(0,'1100'),(1,'01'),(2,'11'),(2001,'01')])
        self.assertEqual((s['events']['long_slot'],s['events']['same_side'],s['complete'],m[0]['R1']),(1,1,0,0))
    def test_period(self):
        s,m,f,_=self.trace([(0,'1100'),(1,'01'),(801,'11'),(1003,'10'),(1900,'11'),(2101,'01')])
        self.assertAlmostEqual(f[0]['duty_pct'],100*800/2100)
        self.assertAlmostEqual(f[0]['refresh_Hz'],1e6/2100)
        self.assertEqual(m[0]['blank_us'],202)
    def test_percentile(self):
        self.assertEqual(summary(range(1,101))['p95'],95)
        self.assertEqual(summary([])['status'],NA)
    def test_com_distinct(self):
        x=[(0,'110000'),(1,'01--10'),(2,'11'),(3,'----00'),(6,'10'),(8,'----01')]
        self.assertEqual([self.trace(x,track=m)[1][0]['blank_us'] for m in ['CTRL','COM']],[4,5])
    def test_missing_com(self):
        self.assertEqual(analyze([(0,dict(LEFT='1',RIGHT='1'))],'COM')[0]['status'],NA)
if __name__=='__main__':unittest.main(verbosity=2)
