"""tools/quotes_data.py → firmware/HwangnamMeal/quotes.h (오늘의 한마디 글귀, 순서를 섞어 저장)"""
import random, sys, os
sys.path.insert(0, os.path.dirname(__file__))
from quotes_data import Q
items = list(Q)
random.Random(2026).shuffle(items)
def esc(t): return t.replace("\\", "\\\\").replace('"', '\\"')
out = ["// 자동 생성: tools/gen_quotes.py (직접 고치지 마세요) — 오늘의 한마디 글귀 %d개" % len(items), "#pragma once", "struct Quote { const char* t; const char* a; };", "static const Quote QUOTES[] = {"]
out += ['  {"%s", "%s"},' % (esc(t), esc(a)) for t, a in items]
out += ["};", "static const int QUOTE_N = sizeof(QUOTES) / sizeof(QUOTES[0]);", ""]
open(os.path.join(os.path.dirname(__file__), "..", "firmware", "HwangnamMeal", "quotes.h"), "w", encoding="utf-8").write("\n".join(out))
print(len(items))
