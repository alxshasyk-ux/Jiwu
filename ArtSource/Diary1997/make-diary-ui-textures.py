"""Generate realistic diary UI textures (aged ruled pages, leather cover, spiral rings, backdrop).

Run with the DSH bundled Python (Pillow + numpy). Outputs PNGs into
ArtSource/Diary1997/UITextures for import into /Game/Gameplay/Diary/UI/Realistic.
"""
from pathlib import Path
import math
import random

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'ArtSource' / 'Diary1997' / 'UITextures'
OUT.mkdir(parents=True, exist_ok=True)
FONT_PATH = ROOT / 'ArtSource' / 'Diary1997' / 'Fonts' / 'LXGWWenKaiTC-Regular.ttf'

# 2x sizes of the 800x980 UI stage / 760x940 book / 668x896 page.
PAGE_W, PAGE_H = 1336, 1792
CANVAS_W, CANVAS_H = 1600, 1960
BOOK_X, BOOK_Y = 40, 40
PAGE_X, PAGE_Y = 160, 76

TITLE_PX, DATE_PX, BODY_PX, SEAL_PX, FOOT_PX, SPINE_PX = 78, 54, 48, 30, 30, 62
TEXT_LEFT, TEXT_RIGHT = 132, 1228
TEXT_WIDTH = TEXT_RIGHT - TEXT_LEFT
ROW_PX = 84
FIRST_RULE = 400
RULE_ROWS = 15

DATES = [
    '1997年6月18日　星期三',
    '1997年6月25日　星期三',
    '1997年7月7日　星期一',
    '1997年7月10日　星期四',
    '1997年7月11日　星期五',
]
ENTRIES = [
    ['搬來這裡已經有一段時間了。', '雖然大廈有點舊，房間也不算大，但總算有了一個屬於自己的地方。',
     '隔壁的婆婆今天送了我一碗糖水，說我一個人在外面住，要記得照顧好自己。', '這裡的街坊比想像中親切，希望以後能一直住在這裡。'],
    ['今天下班的時候遇到婆婆，她的腿又不舒服了，就順便幫她買了些菜。', '隔壁的小朋友也跑來找我，拿著功課問了我半天。',
     '本來想早點回房間休息，結果又在他們家吃了一頓飯。', '雖然有點累，但今天還是很開心。'],
    ['終於買到一直想要的收音機了！', '以後晚上回來就可以一邊聽歌，一邊做自己的事情。',
     '今天還買了幾張新的海報，等有空就把房間重新佈置一下。', '生活好像正在慢慢變好。'],
    ['最近大廈的水管好像出了問題，晚上總能聽見奇怪的滴水聲。', '街坊們說這棟樓以前就有不少怪事，房東還特意找了一位姓陳的風水先生過來。',
     '陳先生說只是大廈的風水出了問題，不用太擔心。', '希望真的沒甚麼事吧。'],
    ['今天陳先生又來了。', '他問了我的出生年月，還說我的房間有些特別。', '他說明天會再過來一趟，讓我早點回家等他。',
     '總覺得他說話有些奇怪，不過可能是我想多了。', '對了，答應了婆婆星期日陪她去買菜，千萬不要忘記。'],
]


SIMPLIFIED = [
 ['搬来这里已经有一段时间了。','虽然大厦有点旧，房间也不算大，但总算有了一个属于自己的地方。','隔壁的婆婆今天送了我一碗糖水，说我一个人在外面住，要记得照顾好自己。','这里的街坊比想象中亲切，希望以后能一直住在这里。'],
 ['今天下班的时候遇到婆婆，她的腿又不舒服了，就顺便帮她买了些菜。','隔壁的小朋友也跑来找我，拿着功课问了我半天。','本来想早点回房间休息，结果又在他们家吃了一顿饭。','虽然有点累，但今天还是很开心。'],
 ['终于买到一直想要的收音机了！','以后晚上回来就可以一边听歌，一边做自己的事情。','今天还买了几张新的海报，等有空就把房间重新布置一下。','生活好像正在慢慢变好。'],
 ['最近大厦的水管好像出了问题，晚上总能听见奇怪的滴水声。','街坊们说这栋楼以前就有不少怪事，房东还特意找了一位姓陈的风水先生过来。','陈先生说只是大厦的风水出了问题，不用太担心。','希望真的没什么事吧。'],
 ['今天陈先生又来了。','他问了我的出生年月，还说我的房间有些特别。','他说明天会再过来一趟，让我早点回家等他。','总觉得他说话有些奇怪，不过可能是我想多了。','对了，答应了婆婆星期日陪她去买菜，千万不要忘记。']
]


def smooth_noise(h, w, cell, rng):
    gh = max(2, int(math.ceil(h / cell)) + 2)
    gw = max(2, int(math.ceil(w / cell)) + 2)
    small = (rng.random((gh, gw)) * 255).astype(np.uint8)
    return np.asarray(Image.fromarray(small, 'L').resize((w, h), Image.BICUBIC)).astype(np.float32) / 255.0


def rounded_mask(w, h, radius, ss=4, inset=0):
    m = Image.new('L', (w * ss, h * ss), 0)
    ImageDraw.Draw(m).rounded_rectangle(
        (inset * ss, inset * ss, (w - inset) * ss - 1, (h - inset) * ss - 1), radius=radius * ss, fill=255)
    return m.resize((w, h), Image.LANCZOS)


def blend_color(rgb, mask, color, strength=1.0):
    a = np.clip(mask * strength, 0.0, 1.0)[..., None]
    return rgb * (1.0 - a) + np.array(color, np.float32) * a


def wrap_text(text, font, max_width):
    closing = '，。、；：！？）」』】》…'
    lines, cur, cur_w = [], '', 0.0
    for ch in text:
        w = font.getlength(ch)
        if cur and cur_w + w > max_width:
            if ch in closing:
                cur += ch
                lines.append(cur)
                cur, cur_w = '', 0.0
                continue
            lines.append(cur)
            cur, cur_w = '', 0.0
        cur += ch
        cur_w += w
    if cur:
        lines.append(cur)
    return lines


def draw_chars(mask, x, baseline, text, font, alpha, rng, jitter=1.7, stroke=0):
    draw = ImageDraw.Draw(mask)
    cx = x
    for ch in text:
        adv = font.getlength(ch)
        if not ch.isspace():
            draw.text((cx + rng.uniform(-0.45, 0.45), baseline + rng.uniform(-jitter, jitter)), ch, font=font,
                      fill=int(255 * alpha * rng.uniform(0.86, 1.0)), anchor='ls', stroke_width=stroke)
        cx += adv
    return cx


def ink_alpha(mask, rng, blur=0.55, absorb=0.14):
    m = np.asarray(mask.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32) / 255.0
    if absorb > 0:
        h, w = m.shape
        tex = smooth_noise(h, w, 11, rng)
        m = m * (1.0 - absorb + absorb * (0.55 + 0.75 * tex))
    return np.clip(m, 0.0, 1.0)


def make_paper(seed, page_index, simple=False):
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:PAGE_H, 0:PAGE_W].astype(np.float32)

    base = np.empty((PAGE_H, PAGE_W, 3), np.float32)
    base[..., 0] = 216
    base[..., 1] = 195
    base[..., 2] = 154
    # mid-frequency paper mottling, fine grain, fibre
    lo = smooth_noise(PAGE_H, PAGE_W, 170, rng) - 0.5
    mid = smooth_noise(PAGE_H, PAGE_W, 54, rng) - 0.5
    fine = smooth_noise(PAGE_H, PAGE_W, 9, rng) - 0.5
    grain = rng.normal(0.0, 1.0, (PAGE_H, PAGE_W)).astype(np.float32)
    fibre = 0.6 * np.sin(yy * 0.83 + xx * 0.07) + 0.4 * np.sin(yy * 0.31 - xx * 0.11)
    lum = lo * 26 + mid * 11 + fine * 5 + grain * 2.2 + fibre * 1.3
    base += lum[..., None] * np.array([1.0, 0.93, 0.82], np.float32)

    # irregular brown age blotches
    blotch = np.clip((smooth_noise(PAGE_H, PAGE_W, 240, rng) - 0.53) * 0.55, 0.0, 1.0)
    base = blend_color(base, blotch, (122, 94, 58), 0.55)

    # darker, ragged, yellowed edges
    edge = np.minimum.reduce([xx, yy, PAGE_W - 1 - xx, PAGE_H - 1 - yy])
    edge_n = smooth_noise(PAGE_H, PAGE_W, 64, rng)
    edge_t = np.clip(np.exp(-edge / 30.0) * (0.50 + 0.50 * edge_n), 0.0, 1.0)
    base = blend_color(base, edge_t, (102, 79, 50), 0.62)

    # warm desk-lamp lighting: brighter top-left, slightly darker bottom-right
    light = 1.055 - 0.085 * (xx / PAGE_W) - 0.080 * (yy / PAGE_H) + (smooth_noise(PAGE_H, PAGE_W, 320, rng) - 0.5) * 0.055
    base *= light[..., None]

    # binding shadow along the left edge
    bind = np.exp(-xx / 52.0) * 0.36 + np.exp(-xx / 13.0) * 0.15
    base *= (1.0 - np.clip(bind, 0.0, 0.55))[..., None]

    img = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    overlay = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))

    # damp stains / water rings
    stain = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(stain)
    spots = [(1150, 120, 330, 300, (112, 80, 42, 26)), (60, 1420, 420, 380, (104, 74, 40, 22)),
             (980, 1560, 280, 230, (118, 88, 50, 18))]
    for (sx, sy, sw, sh, color) in spots:
        sd.ellipse((sx - sw // 2, sy - sh // 2, sx + sw // 2, sy + sh // 2), fill=color)
    stain = stain.filter(ImageFilter.GaussianBlur(26))
    img.alpha_composite(stain)
    ring = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    rd = ImageDraw.Draw(ring)
    rd.ellipse((940, 120, 1320, 430), outline=(92, 68, 40, 26), width=7)
    ring = ring.filter(ImageFilter.GaussianBlur(6))
    img.alpha_composite(ring)

    # foxing specks
    fox = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(fox)
    pr = random.Random(seed * 3 + 1)
    for _ in range(190):
        fx, fy = pr.randint(0, PAGE_W - 1), pr.randint(0, PAGE_H - 1)
        r = pr.choice([1, 1, 1, 2, 2, 3])
        fd.ellipse((fx - r, fy - r, fx + r, fy + r), fill=(106, 74, 38, pr.randint(16, 58)))
    fox = fox.filter(ImageFilter.GaussianBlur(0.8))
    img.alpha_composite(fox)

    # subtle creases: one near the top-right corner, one long soft diagonal
    crease = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    cd = ImageDraw.Draw(crease)
    cd.line([(1186, 0), (1336, 148)], fill=(70, 54, 34, 30), width=2)
    cd.line([(1188, 2), (1336, 150)], fill=(255, 246, 224, 28), width=2)
    cd.line([(0, 1330), (1336, 1470)], fill=(70, 54, 34, 15), width=2)
    cd.line([(0, 1332), (1336, 1472)], fill=(255, 246, 224, 16), width=2)
    crease = crease.filter(ImageFilter.GaussianBlur(1.0))
    img.alpha_composite(crease)

    # ruled lines, faint red margin
    rules = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    rd = ImageDraw.Draw(rules)
    rng_l = random.Random(seed * 5 + 2)
    for i in range(RULE_ROWS):
        y = FIRST_RULE + i * ROW_PX
        alpha = 46 + rng_l.randint(-6, 8)
        rd.line([(46, y), (1292, y)], fill=(88, 96, 104, alpha), width=2)
        rd.line([(46, y + 1), (1292, y + 1)], fill=(160, 150, 126, 22), width=1)
    rd.line([(100, 300), (100, 1718)], fill=(132, 62, 54, 46), width=2)
    rd.line([(101, 300), (101, 1718)], fill=(198, 160, 140, 18), width=1)
    img.alpha_composite(rules)

    # spiral punched holes with torn rims and shadows
    holes = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    hd = ImageDraw.Draw(holes)
    shadow = Image.new('RGBA', (PAGE_W, PAGE_H), (0, 0, 0, 0))
    shd = ImageDraw.Draw(shadow)
    for i in range(13):
        cy = 104 + 132 * i
        shd.ellipse((2, cy - 20, 34, cy + 20), fill=(0, 0, 0, 85))
        hd.ellipse((6, cy - 15, 28, cy + 15), fill=(29, 21, 14, 246))
        hd.ellipse((5, cy - 16, 29, cy + 16), outline=(98, 73, 47, 175), width=2)
        hd.line([(0, cy), (6, cy)], fill=(52, 38, 22, 150), width=2)
    shadow = shadow.filter(ImageFilter.GaussianBlur(2.2))
    img.alpha_composite(shadow)
    img.alpha_composite(holes)

    # ---------- handwriting ----------
    page_rgb = np.asarray(img.convert('RGB')).astype(np.float32)
    title_font = ImageFont.truetype(str(FONT_PATH), TITLE_PX)
    date_font = ImageFont.truetype(str(FONT_PATH), DATE_PX)
    body_font = ImageFont.truetype(str(FONT_PATH), BODY_PX)
    foot_font = ImageFont.truetype(str(FONT_PATH), FOOT_PX)

    if page_index < 5:
        ink = Image.new('L', (PAGE_W, PAGE_H), 0)
        trng = random.Random(seed * 7 + 5)
        # title
        draw_chars(ink, TEXT_LEFT, 174, '日记' if simple else '日記', title_font, 0.98, trng, jitter=1.0, stroke=1)
        # date
        draw_chars(ink, TEXT_LEFT, 262, DATES[page_index], date_font, 0.96, trng, jitter=1.2)
        # hand-drawn underline under the date
        pts = []
        width_px = date_font.getlength(DATES[page_index])
        for t in range(0, 101):
            x = TEXT_LEFT + width_px * t / 100.0
            y = 276 + 1.4 * math.sin(x / 31.0) + (x - TEXT_LEFT) * 0.005
            pts.append((x, y))
        ImageDraw.Draw(ink).line(pts, fill=170, width=3)
        # paragraph layout on the ruled rows
        row = 0
        max_row = 0
        for para in (SIMPLIFIED if simple else ENTRIES)[page_index]:
            lines = wrap_text(para, body_font, TEXT_WIDTH)
            for line in lines:
                draw_chars(ink, TEXT_LEFT, FIRST_RULE + row * ROW_PX - 2, line, body_font, 0.94, trng)
                max_row = row
                row += 1
            row += 1
        assert max_row <= RULE_ROWS - 1, f'page {page_index + 1} overflows: row {max_row}'
        a = ink_alpha(ink, rng)
        page_rgb = page_rgb * (1.0 - a[..., None]) + np.array((28, 36, 48), np.float32) * a[..., None]

        # faint page number
        foot = Image.new('L', (PAGE_W, PAGE_H), 0)
        frng = random.Random(seed * 11 + 3)
        draw_chars(foot, TEXT_LEFT, 1700, f'— {page_index + 1} —', foot_font, 0.62, frng, jitter=1.0)
        a = ink_alpha(foot, rng)
        page_rgb = page_rgb * (1.0 - a[..., None]) + np.array((96, 80, 59), np.float32) * a[..., None]

        # worn red year seal, top right
        seal = Image.new('RGBA', (226, 102), (0, 0, 0, 0))
        sd = ImageDraw.Draw(seal)
        sd.rounded_rectangle((6, 8, 219, 93), radius=8, fill=(148, 45, 35, 228))
        sf = ImageFont.truetype(str(FONT_PATH), SEAL_PX)
        sd.text((113, 51), '一九九七', font=sf, fill=(244, 232, 205, 240), anchor='mm')
        seal = seal.rotate(-2.2, resample=Image.BICUBIC, expand=True)
        sarr = np.asarray(seal).astype(np.float32)
        hh, ww = sarr.shape[:2]
        wear = smooth_noise(hh, ww, 13, np.random.default_rng(seed + 41))
        sarr[..., 3] *= 0.55 + 0.45 * np.clip((wear - 0.12) * 1.6, 0.0, 1.0)
        seal = Image.fromarray(np.clip(sarr, 0, 255).astype(np.uint8), 'RGBA')
        seal_img = Image.fromarray(np.clip(page_rgb, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
        seal_img.alpha_composite(seal, (1012, 86))
        page_rgb = np.asarray(seal_img.convert('RGB')).astype(np.float32)

    # final glue: page edge shadow on the left + warm warm multiply
    page_rgb *= (1.0 - np.clip(np.exp(-xx / 26.0) * 0.12, 0.0, 0.2))[..., None]

    final = Image.fromarray(np.clip(page_rgb, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    final.putalpha(rounded_mask(PAGE_W, PAGE_H, 14))
    return final


def leather_texture(w, h, seed):
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    base = np.empty((h, w, 3), np.float32)
    base[..., 0] = 71
    base[..., 1] = 46
    base[..., 2] = 31
    lo = smooth_noise(h, w, 180, rng) - 0.5
    mid = smooth_noise(h, w, 34, rng) - 0.5
    fine = smooth_noise(h, w, 7, rng) - 0.5
    grain = rng.normal(0.0, 1.0, (h, w)).astype(np.float32)
    pores = smooth_noise(h, w, 3, rng)
    v = 1.0 + lo * 0.30 + mid * 0.22 + fine * 0.18 + grain * 0.04
    v -= np.clip((0.42 - pores) * 0.65, 0.0, 0.20)
    base *= v[..., None]
    # soft grain/wrinkle lines
    img = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    wr = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    wd = ImageDraw.Draw(wr)
    pr = random.Random(seed * 3 + 7)
    for _ in range(42):
        x0, y0 = pr.uniform(0, w), pr.uniform(0, h)
        angle = pr.uniform(0, math.tau)
        length = pr.uniform(80, 360)
        x1, y1 = x0 + math.cos(angle) * length, y0 + math.sin(angle) * length
        cx, cy = (x0 + x1) / 2 + pr.uniform(-40, 40), (y0 + y1) / 2 + pr.uniform(-40, 40)
        pts = []
        for t in range(0, 21):
            u = t / 20.0
            px = (1 - u) ** 2 * x0 + 2 * (1 - u) * u * cx + u ** 2 * x1
            py = (1 - u) ** 2 * y0 + 2 * (1 - u) * u * cy + u ** 2 * y1
            pts.append((px, py))
        if pr.random() < 0.55:
            wd.line(pts, fill=(28, 18, 11, pr.randint(35, 75)), width=pr.choice([1, 1, 2]))
        else:
            wd.line(pts, fill=(146, 108, 74, pr.randint(20, 45)), width=1)
    wr = wr.filter(ImageFilter.GaussianBlur(1.1))
    img.alpha_composite(wr)
    arr = np.asarray(img.convert('RGB')).astype(np.float32)

    # rubbed, lighter edges
    edge = np.minimum.reduce([xx, yy, w - 1 - xx, h - 1 - yy])
    wear = np.clip(1.0 - edge / 64.0, 0.0, 1.0) * (0.25 + 0.75 * smooth_noise(h, w, 38, rng))
    arr = blend_color(arr, wear, (109, 82, 57), 0.42)

    # warm highlight upper-left, darker lower-right
    light = 1.12 - 0.10 * (xx / w) - 0.12 * (yy / h)
    arr *= light[..., None]
    arr += (smooth_noise(h, w, 260, rng) - 0.5)[..., None] * 8.0
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGB')


def make_book_base():
    rng = np.random.default_rng(1997)
    W, H = CANVAS_W, CANVAS_H
    canvas = Image.new('RGBA', (W, H), (0, 0, 0, 0))

    # cast shadows (largest, softest first)
    shadow = Image.new('L', (W, H), 0)
    sd = ImageDraw.Draw(shadow)
    sd.rounded_rectangle((BOOK_X + 20, BOOK_Y + 28, BOOK_X + 1520 + 20, BOOK_Y + 1880 + 28), radius=58, fill=150)
    shadow = shadow.filter(ImageFilter.GaussianBlur(34))
    canvas.alpha_composite(Image.merge('RGBA', (Image.new('L', (W, H), 0),) * 3 + (shadow,)))
    shadow = Image.new('L', (W, H), 0)
    sd = ImageDraw.Draw(shadow)
    sd.rounded_rectangle((BOOK_X + 6, BOOK_Y + 9, BOOK_X + 1520 + 6, BOOK_Y + 1880 + 9), radius=46, fill=120)
    shadow = shadow.filter(ImageFilter.GaussianBlur(9))
    canvas.alpha_composite(Image.merge('RGBA', (Image.new('L', (W, H), 0),) * 3 + (shadow,)))

    # leather cover with rounded corners
    cover = leather_texture(1520, 1880, 101).convert('RGBA')
    mask = rounded_mask(1520, 1880, 46)
    cover.putalpha(mask)
    # stitched / worn border line
    bd = ImageDraw.Draw(cover)
    bd.rounded_rectangle((9, 9, 1520 - 10, 1880 - 10), radius=40, outline=(24, 14, 8, 120), width=4)
    bd.rounded_rectangle((15, 15, 1520 - 16, 1880 - 16), radius=36, outline=(160, 120, 80, 34), width=2)
    canvas.alpha_composite(cover, (BOOK_X, BOOK_Y))

    # darker spine band, clipped to the rounded cover
    spine_w = 124
    spine_tex = leather_texture(spine_w, 1880, 202).convert('RGB')
    sarr = np.asarray(spine_tex).astype(np.float32) * 0.70
    sx = np.arange(spine_w, dtype=np.float32)[None, :, None] / spine_w
    sarr *= 1.10 - 0.30 * sx
    sarr += (1.0 - np.clip(sx, 0, 1)) * 10
    spine_tex = Image.fromarray(np.clip(sarr, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    spine_tex.putalpha(rounded_mask(spine_w, 1880, 46).crop((0, 0, spine_w, 1880)))
    canvas.alpha_composite(spine_tex, (BOOK_X, BOOK_Y))

    # gold foil title on the spine (vertical, two characters)
    glyph = ImageFont.truetype(str(FONT_PATH), SPINE_PX)
    gold = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(gold)
    cx = BOOK_X + 48
    y = BOOK_Y + 300
    for ch in '日記':
        gd.text((cx + 2, y + 2), ch, font=glyph, fill=(8, 5, 3, 160), anchor='ms')
        y += SPINE_PX + 20
    y = BOOK_Y + 300
    for ch in '日記':
        gd.text((cx, y), ch, font=glyph, fill=(204, 168, 98, 230), anchor='ms')
        y += SPINE_PX + 20
    y = BOOK_Y + 300
    for ch in '日記':
        gd.text((cx - 1, y - 1), ch, font=glyph, fill=(244, 220, 154, 95), anchor='ms')
        y += SPINE_PX + 20
    garr = np.asarray(gold).astype(np.float32)
    gh, gw = garr.shape[:2]
    wear = smooth_noise(gh, gw, 17, np.random.default_rng(31))
    garr[..., 3] *= 0.55 + 0.45 * np.clip((wear - 0.20) * 1.5, 0, 1)
    gold = Image.fromarray(np.clip(garr, 0, 255).astype(np.uint8), 'RGBA')
    # clip gold to the spine mask
    clip = Image.new('L', (W, H), 0)
    ImageDraw.Draw(clip).rectangle((BOOK_X, BOOK_Y, BOOK_X + spine_w - 1, BOOK_Y + 1880 - 1), fill=255)
    clip = clip.filter(ImageFilter.GaussianBlur(0.5))
    alpha = ImageChops.multiply(gold.getchannel('A'), clip)
    gold.putalpha(alpha)
    canvas.alpha_composite(gold)

    # seam shadow between spine and page block
    seam = np.zeros((H, W), np.float32)
    xx = np.arange(W, dtype=np.float32)[None, :]
    seam_row = np.exp(-np.abs(xx - (BOOK_X + spine_w - 6)) / 7.0) * 120
    seam[BOOK_Y:BOOK_Y + 1880, :] = seam_row
    seam_img = Image.fromarray(np.clip(seam, 0, 255).astype(np.uint8), 'L')
    canvas.alpha_composite(Image.merge('RGBA', (Image.new('L', (W, H), 0),) * 3 + (seam_img,)))

    # shadow cast by the page stack
    stack_shadow = Image.new('L', (W, H), 0)
    ImageDraw.Draw(stack_shadow).rounded_rectangle(
        (PAGE_X + 12, PAGE_Y + 16, PAGE_X + PAGE_W + 30, PAGE_Y + PAGE_H + 32), radius=26, fill=140)
    stack_shadow = stack_shadow.filter(ImageFilter.GaussianBlur(14))
    canvas.alpha_composite(Image.merge('RGBA', (Image.new('L', (W, H), 0),) * 3 + (stack_shadow,)))

    # stacked page edges, larger layers first
    draw = ImageDraw.Draw(canvas)
    stack_rng = random.Random(11)
    for i in range(16, 0, -1):
        exp = i * 2
        jitter = stack_rng.randint(-2, 2)
        rect = (PAGE_X + jitter, PAGE_Y + jitter, PAGE_X + PAGE_W - 1 + exp, PAGE_Y + PAGE_H - 1 + exp)
        if 0 < i <= 3:
            fill = (222, 209, 179, 255)
        elif i % 3 == 0:
            fill = (166, 151, 122, 255)
        elif i % 3 == 1:
            fill = (208, 194, 163, 255)
        else:
            fill = (184, 170, 142, 255)
        draw.rounded_rectangle(rect, radius=12 + i, fill=fill, outline=(92, 76, 54, 120), width=1)

    # subtle overall bottom-right falloff on the whole notebook
    arr = np.asarray(canvas).astype(np.float32)
    H2, W2 = arr.shape[:2]
    yy, xx2 = np.mgrid[0:H2, 0:W2].astype(np.float32)
    fall = 1.02 - 0.07 * (xx2 / W2) - 0.08 * (yy / H2)
    arr[..., :3] *= fall[..., None]
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGBA')


def make_ring_tile(seed=0):
    w, h = 80, 36
    ss = 4
    W, H = w * ss, h * ss
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    cx, cy = W / 2.0, H / 2.0

    def ell(rx, ry, ox=0.0, oy=0.0):
        m = Image.new('L', (W, H), 0)
        ImageDraw.Draw(m).ellipse((cx - rx + ox, cy - ry + oy, cx + rx + ox, cy + ry + oy), fill=255)
        return np.asarray(m).astype(np.float32) / 255.0

    outer = ell(39 * ss, 17 * ss)
    inner = ell((39 - 7) * ss, (17 - 7) * ss)
    front = np.clip(outer - inner, 0, 1)

    # second wire loop slightly behind
    outer2 = ell(39 * ss, 17 * ss, 4 * ss, 4 * ss)
    inner2 = ell((39 - 7) * ss, (17 - 7) * ss, 4 * ss, 4 * ss)
    back = np.clip(outer2 - inner2, 0, 1)

    shade = 0.56 + 0.42 * (-(yy - cy) / (H / 2.0)) + 0.16 * (-(xx - cx) / (W / 2.0))
    steel = np.array((176, 166, 148), np.float32)
    rgb_front = steel[None, None, :] * np.clip(shade, 0.28, 1.35)[..., None]
    spec = np.clip((shade - 0.96) / 0.35, 0, 1) * np.clip((0.45 - (xx - cx) / W), 0.0, 1.0)
    rgb_front += np.array((255, 244, 218), np.float32) * (spec * 0.30)[..., None]
    rgb_back = steel[None, None, :] * np.clip(shade * 0.62, 0.18, 0.95)[..., None]

    color = rgb_back.copy()
    color = color * (1 - front[..., None]) + rgb_front * front[..., None]
    alpha = np.clip(np.maximum(front, back * 0.86), 0, 1)

    shadow = Image.new('L', (W, H), 0)
    ImageDraw.Draw(shadow).ellipse((cx - 39 * ss + 4 * ss, cy - 17 * ss + 7 * ss,
                                    cx + 39 * ss + 4 * ss, cy + 17 * ss + 7 * ss), fill=110)
    shadow = shadow.filter(ImageFilter.GaussianBlur(3 * ss))
    color_img = Image.fromarray(np.clip(color, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
    color_img.putalpha(Image.fromarray((alpha * 255).astype(np.uint8), 'L'))
    color_img = color_img.resize((w, h), Image.LANCZOS)
    shadow_img = shadow.resize((w, h), Image.LANCZOS)
    tile = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    tile.alpha_composite(Image.merge('RGBA', (Image.new('L', (w, h), 0),) * 3 + (shadow_img,)))
    tile.alpha_composite(color_img)
    return tile


def make_rings_overlay():
    W, H = CANVAS_W, CANVAS_H
    overlay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    tile = make_ring_tile()
    for i in range(13):
        cy = 180 + 132 * i
        overlay.alpha_composite(tile, (164 - 40, cy - 18))
    return overlay


def make_backdrop():
    W, H = 1280, 720
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    nx = (xx / (W - 1) - 0.5) * 2.0
    ny = (yy / (H - 1) - 0.45) * 2.0
    r = np.sqrt(nx ** 2 + ny ** 2 * 0.88)
    vignette = np.clip(r / 1.18, 0.0, 1.0)
    noise = smooth_noise(H, W, 90, np.random.default_rng(7))
    alpha = np.clip(0.60 + 0.36 * vignette ** 1.5 + (noise - 0.5) * 0.035, 0.55, 0.97)
    col = np.zeros((H, W, 3), np.float32)
    col[..., 0] = 17 - 10 * vignette
    col[..., 1] = 13 - 8 * vignette
    col[..., 2] = 10 - 6 * vignette
    col += (noise - 0.5)[..., None] * 3.0
    arr = np.dstack([np.clip(col, 0, 255), alpha * 255.0]).astype(np.uint8)
    return Image.fromarray(arr, 'RGBA')


def main():
    for i in range(5):
        p = make_paper(19970711 + i * 17, i)
        make_paper(19970711 + i * 17, i, True).save(OUT / f'T_DiarySimple_{i + 1}.png')
        p.save(OUT / f'T_DiaryPage_{i + 1}.png')
    blank = make_paper(19970711 + 5 * 17, 5)
    blank.save(OUT / 'T_DiaryPage_Blank.png')
    make_book_base().save(OUT / 'T_DiaryBookBase.png')
    make_rings_overlay().save(OUT / 'T_DiaryRings.png')
    make_backdrop().save(OUT / 'T_DiaryBackdrop.png')
    print('Diary UI textures written to', OUT)


if __name__ == '__main__':
    main()
