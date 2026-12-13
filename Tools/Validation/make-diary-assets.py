"""Build deterministic paper and paper-turn audio; verify the bundled TC font."""
import math
import random
import struct
import wave
import zlib
from pathlib import Path

root = Path(__file__).resolve().parents[2]
out = root / 'ArtSource' / 'Diary1997'
out.mkdir(parents=True, exist_ok=True)
rng = random.Random(19970711)
w, h = 1200, 900
pixels = bytearray()
for y in range(h):
    pixels.append(0)
    for x in range(w):
        edge = min(x, y, w - 1 - x, h - 1 - y)
        age = 22 * math.exp(-edge / 25)
        gutter = 9 * math.exp(-((x - 43) / 18) ** 2)
        fiber = 0.8 * math.sin(y * 2.3) + rng.gauss(0, 1.3)
        stain = 4 * math.exp(-((x - 1100) ** 2 + (y - 90) ** 2) / 18000)
        for base, factor in ((239, .7), (227, .9), (198, 1.3)):
            pixels.append(max(0, min(255, round(base - age * factor - gutter - stain + fiber))))
def chunk(kind, data):
    return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
png += chunk(b'IDAT', zlib.compress(pixels, 8)) + chunk(b'IEND', b'')
(out / 'T_DiaryPaper.png').write_bytes(png)

for variant in range(3):
    rng = random.Random(1997 + variant)
    rate, duration = 48000, .48 + variant * .035
    frames, smooth, high = [], 0., 0.
    for i in range(int(rate * duration)):
        t = i / rate
        n = rng.uniform(-1, 1)
        smooth += .23 * (n - smooth)
        high += .035 * (smooth - high)
        friction = smooth - high
        envelope = math.sin(math.pi * t / duration) ** 1.5
        flutter = .42 + .58 * math.sin(2 * math.pi * (17 + variant * 3) * t) ** 2
        creases = sum(math.exp(-((t - p) / .007) ** 2) for p in (.12, .23, .34))
        value = friction * envelope * (flutter * 1.2 + creases * .4)
        frames.append(struct.pack('<h', round(max(-.95, min(.95, value)) * 32767)))
    with wave.open(str(out / f'S_DiaryPageTurn_{variant + 1:02}.wav'), 'wb') as audio:
        audio.setparams((1, 2, rate, len(frames), 'NONE', 'not compressed'))
        audio.writeframes(b''.join(frames))

font = out / 'Fonts' / 'LXGWWenKaiTC-Regular.ttf'
if font.exists():
    data = font.read_bytes()
    tables = {}
    for i in range(struct.unpack_from('>H', data, 4)[0]):
        tag, _, offset, size = struct.unpack_from('>4sIII', data, 12 + i * 16)
        tables[tag] = (offset, size)
    cmap = tables[b'cmap'][0]
    coverage = set()
    for i in range(struct.unpack_from('>H', data, cmap + 2)[0]):
        _, _, relative = struct.unpack_from('>HHI', data, cmap + 4 + i * 8)
        start = cmap + relative
        if struct.unpack_from('>H', data, start)[0] == 12:
            for j in range(struct.unpack_from('>I', data, start + 12)[0]):
                first, last, _ = struct.unpack_from('>III', data, start + 16 + j * 12)
                coverage.update(range(first, last + 1))
    source = (root / 'Plugins/PhoneBlueprintBridge/Source/PhoneStoryRuntime/Private/DiaryInspection.cpp').read_text(encoding='utf-8')
    needed = {ord(c) for c in source if '\u3000' <= c <= '\u9fff'}
    missing = needed - coverage
    assert coverage, 'No Unicode format-12 cmap found'
    assert not missing, 'Font lacks: ' + ''.join(map(chr, sorted(missing)))
    print(f'Font coverage verified: {len(needed)} diary/UI characters; no missing glyphs.')
print('Built diary paper and three page-turn sounds in', out)
