#!/usr/bin/env python3
"""Pretendard TTF -> LovyanGFX VLW(smooth font) C 배열 생성기.

사용법:
  python3 tools/make_fonts.py --font-dir <Pretendard ttf 폴더> --sketch firmware/HwangnamMeal

스케치 소스(.ino/.h)에 등장하는 한글·기호를 자동으로 모아 UI용 폰트에 넣고,
메뉴 폰트에는 KS X 1001 완성형 한글 2,350자를 모두 넣습니다.
"""
import argparse
import glob
import os
import struct

import freetype

KS_HANGUL = []
for hi in range(0xB0, 0xC9):
    for lo in range(0xA1, 0xFF):
        try:
            ch = bytes([hi, lo]).decode("euc-kr")
        except UnicodeDecodeError:
            continue
        if "가" <= ch <= "힣":
            KS_HANGUL.append(ch)

ASCII = [chr(c) for c in range(0x20, 0x7F)]
EXTRA = list("·…•※★☆♡♥~℃°×÷→←↑↓「」『』《》〈〉‘’“”")


def scan_ui_chars(sketch_dir):
    chars = set()
    for path in glob.glob(os.path.join(sketch_dir, "*.ino")) + glob.glob(os.path.join(sketch_dir, "*.h")):
        if os.path.basename(path) in ("fonts_gen.h", "webpage.h", "quotes.h"):
            continue
        with open(path, encoding="utf-8") as f:
            for ch in f.read():
                if ord(ch) > 0x7E and ord(ch) <= 0xFFFF:
                    chars.add(ch)
    return chars


def make_vlw(ttf, size, chars):
    face = freetype.Face(ttf)
    face.set_pixel_sizes(0, size)
    ascent = face.size.ascender >> 6
    descent = -(face.size.descender >> 6)
    glyphs = []
    for ch in sorted(set(chars), key=ord):
        cp = ord(ch)
        if face.get_char_index(cp) == 0 and cp != 0x20:
            continue
        face.load_char(ch, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_NORMAL)
        g = face.glyph
        bm = g.bitmap
        w, h = bm.width, bm.rows
        data = bytearray()
        for row in range(h):
            data += bytes(bm.buffer[row * bm.pitch: row * bm.pitch + w])
        adv = (g.advance.x + 32) >> 6
        if w > 255 or adv > 255:
            raise SystemExit(f"glyph too wide: {ch} {w} {adv}")
        glyphs.append((cp, h, w, adv, g.bitmap_top, g.bitmap_left, bytes(data)))
    out = bytearray(struct.pack(">6i", len(glyphs), 11, size, 0, ascent, descent))
    for cp, h, w, adv, top, left, _ in glyphs:
        out += struct.pack(">7i", cp, h, w, adv, top, left, 0)
    for *_, data in glyphs:
        out += data
    return bytes(out), len(glyphs)


def c_array(name, data):
    lines = [f"static const uint8_t {name}[{len(data)}] = {{"]
    for i in range(0, len(data), 40):
        lines.append(",".join(str(b) for b in data[i:i + 40]) + ",")
    lines.append("};")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--font-dir", required=True)
    ap.add_argument("--sketch", required=True)
    args = ap.parse_args()

    def ttf(weight):
        for p in (f"Pretendard-{weight}.ttf", f"Pretendard-{weight}.otf"):
            full = os.path.join(args.font_dir, p)
            if os.path.exists(full):
                return full
        raise SystemExit(f"font not found: {weight}")

    ui = scan_ui_chars(args.sketch)
    base = ASCII + EXTRA + sorted(ui)
    specs = [
        ("FONT_SMALL", "Medium", 17, base),
        ("FONT_LABEL", "SemiBold", 21, base),
        ("FONT_MENU", "SemiBold", 27, base + KS_HANGUL),
        ("FONT_BODY", "Medium", 21, base + KS_HANGUL),
        ("FONT_HEAD", "Bold", 30, base),
        ("FONT_TITLE", "Bold", 36, base),
        ("FONT_MID", "ExtraBold", 76, list("0123456789:-")),
        ("FONT_CLOCK", "ExtraBold", 108, list("0123456789:-")),
        ("FONT_BIG4", "ExtraBold", 148, list("0123456789:-")),
        ("FONT_BIG7", "ExtraBold", 246, list("0123456789:-")),
    ]
    parts = ["// 자동 생성 파일 (tools/make_fonts.py) — 직접 수정하지 마세요.",
             "// Font: Pretendard (SIL Open Font License 1.1)", "#pragma once", "#include <stdint.h>", ""]
    total = 0
    for name, weight, size, chars in specs:
        data, count = make_vlw(ttf(weight), size, chars)
        total += len(data)
        print(f"{name:11s} {weight:9s} {size:3d}px  {count:5d} glyphs  {len(data)/1024:8.1f} KB")
        parts.append(c_array(name, data))
        parts.append("")
    out = os.path.join(args.sketch, "fonts_gen.h")
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(parts))
    print(f"total {total/1024/1024:.2f} MB -> {out}")


if __name__ == "__main__":
    main()
