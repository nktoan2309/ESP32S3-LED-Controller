"""Tính lại thống kê từ histogram và kiểm tra từng ví dụ đo được."""
import csv
from decimal import Decimal as D
from pathlib import Path
from statistics import mean, median
if not __debug__:
    raise SystemExit("Hãy bỏ tùy chọn -O")
def load(name):
    with Path(__file__).with_name(name).open(encoding="utf-8") as f:
        return list(csv.DictReader(f))
data = [int(r["blank_ns"]) for r in load("histogram_C.csv") for _ in range(int(r["count"]))]
assert len(data) == 40498 and (min(data),median(data),max(data))==(4991,7421,9221)
for high, expected in [(6000,25536),(10000,0)]:
    fails = sum(not 4000 <= x <= high for x in data)
    assert fails == expected
    print("C", high, "ns max,", fails, "violations")
for r in load("examples.csv"):
    off, on = D(r["off_us"]), D(r["next_on_us"])
    assert on-off == D(r["blank_us"])
    if r["latch_us"]:
        assert off < D(r["latch_us"]) < on
    if r["profile"] == "C":
        assert (on-off)*1000 in data
print("C mean (us)",mean(data)/1000)
print("Mẫu A > 10 us, gồm LL",sum(r["profile"]=="A" and D(r["blank_us"])>10 for r in load("examples.csv")))
