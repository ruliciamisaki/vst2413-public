# RetroDotGothicN98 から、画面で使う16ドットの字形(ASCII、半角カナ、JIS X 0208)を取り出す
# 使い方: python make_font.py RetroDotGothicN98-Regular.ttf ../source/FontData.cpp   (Pillow が必要)
import sys
from PIL import Image, ImageDraw, ImageFont

src, dst = sys.argv[1:3]
font = ImageFont.truetype(src, 16)
TOP = 5  # 字形の上端。これより上の行は全て空き
cps = set(range(0x20, 0x7f)) | set(range(0xff61, 0xffa0))
for hi in range(0x81, 0xfd):
    for lo in range(0x40, 0xfd):
        try:
            s = bytes((hi, lo)).decode('cp932')
        except UnicodeDecodeError:
            continue
        if len(s) == 1 and ord(s) < 0x10000 and not 0xe000 <= ord(s) < 0xf900:
            cps.add(ord(s))

def render(ch):
    im = Image.new('1', (16, 16))
    d = ImageDraw.Draw(im)
    d.fontmode = '1'
    d.text((0, -TOP), ch, font=font, fill=1)
    return [sum(bool(im.getpixel((x, y))) << (15 - x) for x in range(16)) for y in range(16)]

missing = render('\U0010ffff')
out = []
for cp in sorted(cps):
    w = int(font.getlength(chr(cp)))
    rows = render(chr(cp))
    if w not in (8, 16) or rows == missing:
        continue
    out.append('{0x%04x,%d,{%s}},' % (cp, w, ','.join('0x%x' % r for r in rows)))
with open(dst, 'w', encoding='utf-8', newline='\n') as f:
    f.write('// tools/make_font.py が RetroDotGothicN98 から生成。SIL Open Font License 1.1 (THIRD_PARTY_NOTICES.md を参照)\n'
            '#include "Font.h"\nconst Glyph kGlyphs[] = {\n' + '\n'.join(out) + '\n};\nconst int kNumGlyphs = %d;\n' % len(out))
print(len(out))
