# The action glyphs' PNGs as rows of bits: deps/common/retroui/pad_glyphs_builtin.cpp
import glob, os, struct, sys, zlib
def alpha(path):
    d = open(path, 'rb').read(); i = 8; idat = b''
    while i < len(d):
        n, t = struct.unpack('>I4s', d[i:i+8]); b = d[i+8:i+8+n]; i += 12 + n
        if t == b'IHDR': w, h, depth, color = struct.unpack('>IIBB', b[:10])
        if t == b'IDAT': idat += b
    assert depth == 8 and color in (4, 6), (path, depth, color)
    c = 4 if color == 6 else 2; raw = zlib.decompress(idat); s = w * c; out = []; prev = bytearray(s)
    for y in range(h):
        f = raw[y*(s+1)]; row = bytearray(raw[y*(s+1)+1:(y+1)*(s+1)])
        for x in range(s):
            a = row[x-c] if x >= c else 0; u = prev[x]; ul = prev[x-c] if x >= c else 0
            if f == 1: p = a
            elif f == 2: p = u
            elif f == 3: p = (a+u)//2
            elif f == 4:
                q = a+u-ul; pa, pb, pc = abs(q-a), abs(q-u), abs(q-ul)
                p = a if pa <= pb and pa <= pc else u if pb <= pc else ul
            else: p = 0
            row[x] = (row[x]+p) & 255
        prev = row; out.append(sum(1 << (31-x) for x in range(w) if row[x*c+c-1] >= 128))
    assert w == 32 and h == 32; return out
print('// The shipped action glyphs, a bit per pixel (the leftmost is the highest). Made from\n// glyphs/actions/*.png by tools/make_pad_glyphs.py: change a PNG and run it again.\n')
print('#include "pad_glyphs.h"\n\nconst PadGlyphBits PAD_GLYPHS_BUILTIN[] = {')
n = 0
for p in sorted(glob.glob(sys.argv[1] + '/*.png')):
    r = alpha(p); n += 1
    print('    {"%s",\n     {' % os.path.basename(p)[:-4] + ',\n      '.join(', '.join('0x%08Xu' % v for v in r[i:i+8]) for i in range(0, 32, 8)) + '}},')
print('};\n\nconst uint32_t PAD_GLYPHS_BUILTIN_COUNT = %d;' % n)
