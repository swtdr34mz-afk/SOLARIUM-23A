#!/usr/bin/env python3
"""SOLARIUM-23A clear-case concept: one drone section, the joystick and an LFO, as a picture."""
import numpy as np, math, random, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy.ndimage import gaussian_filter, shift as nd_shift

SS = 2
W, H = 1600, 1000
w, h = W * SS, H * SS
FONT = "/tmp/w2/SOLARIUM-23A/fonts/FiraSans-Bold.ttf"
FONTX = "/tmp/w2/SOLARIUM-23A/fonts/FiraSans-ExtraBold.ttf"
MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
L = np.array([-0.55, -0.68, 0.48]); L /= np.linalg.norm(L)
rng = np.random.default_rng(23)
random.seed(23)

def S(v): return int(round(v * SS))
def col(hexs): return np.array([int(hexs[i:i + 2], 16) / 255 for i in (0, 2, 4)])
def mask_draw():
    im = Image.new("L", (w, h), 0); return im, ImageDraw.Draw(im)
def m2a(im): return np.asarray(im, dtype=np.float32) / 255.0
def over(base, c, a):
    a = a[..., None]; base[:] = base * (1 - a) + np.asarray(c, np.float32) * a
def blur(a, s): return gaussian_filter(a, s * SS) if a.ndim == 2 else np.stack([gaussian_filter(a[..., i], s * SS) for i in range(3)], -1)
def font(p, size): return ImageFont.truetype(p, S(size))

yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)

# ---------------------------------------------------------------- the board under the acrylic
pcb = np.zeros((h, w, 3), np.float32)
base = col("0b3321")
lo = gaussian_filter(rng.standard_normal((h // 16, w // 16)), 3)
lo = np.kron(lo, np.ones((16, 16)))[:h, :w]
grain = rng.standard_normal((h, w)) * 0.012
pcb[:] = base * (1 + 0.10 * lo[..., None] / (np.abs(lo).max() + 1e-6)) + grain[..., None]

# copper traces under the mask: a lighter green, a little raised
tr_im, tr = mask_draw()
def trace(x, y, n):
    pts = [(x, y)]
    for _ in range(n):
        d = random.choice([(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)])
        ln = random.uniform(30, 160)
        x, y = x + d[0] * ln, y + d[1] * ln
        pts.append((x, y))
    tr.line([(S(a), S(b)) for a, b in pts], fill=255, width=S(random.choice([3, 3, 4, 6])), joint="curve")
    return pts
def bus(x, y, n, segs):
    dirs = []
    d = random.choice([(1, 0), (0, 1), (-1, 0), (0, -1)])
    pts = [(x, y)]
    for k in range(segs):
        ln = random.uniform(40, 220)
        x, y = x + d[0] * ln, y + d[1] * ln; pts.append((x, y))
        # turn by 45 degrees, then on to the next straight
        d = random.choice([(d[0] + d[1], d[1] - d[0]), (d[0] - d[1], d[1] + d[0])])
        d = (int(np.sign(d[0])), int(np.sign(d[1])))
    P = np.array(pts)
    for i in range(n):
        off = (i - (n - 1) / 2) * 9
        Q = []
        for j in range(len(P)):
            a = P[max(j - 1, 0)]; b = P[min(j + 1, len(P) - 1)]
            t = b - a; t = t / (np.linalg.norm(t) + 1e-6)
            Q.append((P[j][0] - t[1] * off, P[j][1] + t[0] * off))
        tr.line([(S(a), S(b)) for a, b in Q], fill=255, width=S(3), joint="curve")
        e = Q[-1]; tr.ellipse([S(e[0] - 4.5), S(e[1] - 4.5), S(e[0] + 4.5), S(e[1] + 4.5)], fill=255)
for _ in range(38):
    bus(random.uniform(0, W), random.uniform(0, H), random.randint(2, 6), random.randint(2, 4))
for _ in range(40):
    p = trace(random.uniform(0, W), random.uniform(0, H), random.randint(1, 3))
# a ground pour in one corner, hatched
for i in range(0, 900, 14):
    tr.line([(S(870 + i), S(960)), (S(870 + i - 300), S(660))], fill=110, width=S(2))
t = m2a(tr_im)
tb = blur(t, 0.8)
gy, gx = np.gradient(tb)
shade = np.clip(-(gx * L[0] + gy * L[1]) * 18, -0.4, 0.4)
over(pcb, col("1f5a37"), t * 0.9)
pcb += (shade * 0.25)[..., None]

# vias
vi_im, vi = mask_draw(); vh_im, vh = mask_draw()
for _ in range(240):
    x, y = random.uniform(0, W), random.uniform(0, H)
    vi.ellipse([S(x - 5), S(y - 5), S(x + 5), S(y + 5)], fill=255)
    vh.ellipse([S(x - 2.2), S(y - 2.2), S(x + 2.2), S(y + 2.2)], fill=255)
over(pcb, col("8f9a5a"), m2a(vi_im) * 0.9)
over(pcb, col("05110b"), m2a(vh_im))

# silkscreen: outlines and names
sk_im, sk = mask_draw()
fm = font(MONO, 11)
for _ in range(70):
    x, y = random.uniform(20, W - 60), random.uniform(20, H - 30)
    sk.text((S(x), S(y)), random.choice("RCUQDL") + str(random.randint(1, 99)), font=fm, fill=200)
sk.text((S(1210), S(965)), "SOLARIUM-23A  REV C  1994", font=font(MONO, 13), fill=220)
sk.text((S(70), S(965)), "DRONE BOARD 1/6   (C) SWTDR34MZ", font=font(MONO, 13), fill=220)
SK = sk_im

# parts drawn on the board, each with a small shadow of its own
parts = np.zeros((h, w, 3), np.float32); pa = np.zeros((h, w), np.float32)
def part(maskim, rgbfun, height=4):
    global pa
    m = m2a(maskim)
    parts[:] = parts * (1 - m[..., None]) + rgbfun(m) * m[..., None]
    pa = np.maximum(pa, m)
    sh = blur(nd_shift(m, (S(height * 0.9), S(height * 0.7)), order=0), height * 0.5)
    pcb[:] = pcb * (1 - 0.55 * sh[..., None])

def lit_box(x0, y0, x1, y1, c, gloss=0.2, bevel=3):
    """a box seen from above: its top lit from the upper left, bevelled edges"""
    m, d = mask_draw(); d.rounded_rectangle([S(x0), S(y0), S(x1), S(y1)], radius=S(bevel), fill=255)
    def f(mm):
        e = blur(mm, bevel * 0.6); gy, gx = np.gradient(e)
        s = np.clip(-(gx * L[0] + gy * L[1]) * 9 * SS, -1, 1)
        out = np.asarray(c)[None, None, :] * (0.85 + 0.35 * s[..., None])
        hl = np.exp(-(((xx - S(x0 + (x1 - x0) * 0.3)) / S((x1 - x0) * 0.5 + 1)) ** 2 + ((yy - S(y0 + (y1 - y0) * 0.3)) / S((y1 - y0) * 0.5 + 1)) ** 2))
        return np.clip(out + gloss * hl[..., None], 0, 1)
    part(m, f)

def ic(x, y, n, name):
    wd, ht = 30, n * 9 + 6
    lm, ld = mask_draw()
    for i in range(n):
        for sx in (x - 6, x + wd):
            ld.rectangle([S(sx), S(y + 5 + i * 9), S(sx + 6), S(y + 9 + i * 9)], fill=255)
    part(lm, lambda m: np.full((h, w, 3), 0.72, np.float32) + 0.15 * blur(m, 0.6)[..., None], 1.5)
    lit_box(x, y, x + wd, y + ht, col("1a1a1c"), 0.12, 2)
    d = ImageDraw.Draw(SK); d.ellipse([S(x + 4), S(y + 4), S(x + 9), S(y + 9)], fill=90)
    t = Image.new("L", (S(ht), S(14)), 0); ImageDraw.Draw(t).text((S(3), 0), name, font=font(MONO, 10), fill=170)
    SK.paste(Image.new("L", t.size, 255).rotate(0), (0, 0), None) if False else None
    tt = t.rotate(90, expand=True); SK.paste(tt, (S(x + 10), S(y + 2)), tt)

def resistor(x, y, vert=False):
    lm, ld = mask_draw()
    a, b = ((x, y - 26), (x, y + 26)) if vert else ((x - 26, y), (x + 26, y))
    ld.line([(S(a[0]), S(a[1])), (S(b[0]), S(b[1]))], fill=255, width=S(2))
    part(lm, lambda m: np.full((h, w, 3), 0.78, np.float32), 1)
    bm, bd = mask_draw()
    box = [x - 5, y - 14, x + 5, y + 14] if vert else [x - 14, y - 5, x + 14, y + 5]
    bd.rounded_rectangle([S(v) for v in box], radius=S(5), fill=255)
    bands = [col(random.choice(["8b4513", "d01818", "f07a10", "e8d020", "202020", "6030a0"])) for _ in range(3)] + [col("c9a24a")]
    def f(m):
        out = np.zeros((h, w, 3), np.float32) + col("d9c49a")
        for i, c in enumerate(bands):
            p = -9 + i * 6 if i < 3 else 10
            if vert: bm2 = (np.abs(yy - S(y + p)) < S(1.6))
            else: bm2 = (np.abs(xx - S(x + p)) < S(1.6))
            out[bm2] = c
        e = blur(m, 2.0); gy, gx = np.gradient(e)
        s = np.clip(-(gx * L[0] + gy * L[1]) * 14 * SS, -1, 1)
        return np.clip(out * (0.8 + 0.4 * s[..., None]), 0, 1)
    part(bm, f, 3)

def cap(x, y, r, c, top="c0c4c8"):
    m, d = mask_draw(); d.ellipse([S(x - r), S(y - r), S(x + r), S(y + r)], fill=255)
    def f(mm):
        dx, dy = (xx - S(x)) / S(r), (yy - S(y)) / S(r); dd = np.sqrt(dx * dx + dy * dy)
        out = np.zeros((h, w, 3), np.float32) + np.asarray(c)
        inner = dd < 0.78
        out[inner] = col(top)
        cross = inner & ((np.abs(dx - dy) < 0.08) | (np.abs(dx + dy) < 0.08) | (np.abs(dy) < 0.06))
        out[cross] *= 0.55
        sh = np.clip(0.75 - 0.45 * (dx * L[0] + dy * L[1]) * dd, 0.3, 1.3)
        spec = np.exp(-((dx + 0.35) ** 2 + (dy + 0.4) ** 2) / 0.06) * 0.5
        return np.clip(out * sh[..., None] + spec[..., None], 0, 1)
    part(m, f, 7)

def block(x, y, wd, ht, c):
    """a neon plastic standoff with its screw"""
    lit_box(x, y, x + wd, y + ht, c, 0.25, 6)
    for sx, sy in ((x + wd * 0.5, y + ht * 0.5),):
        cap(sx, sy, min(wd, ht) * 0.22, col("b8bcc0"), "a8acb0")

def wire(pts, c, wd=7):
    m, d = mask_draw()
    # a smooth curve through the points
    P = np.array(pts, float); out = []
    for i in range(len(P) - 1):
        p0, p1 = P[max(i - 1, 0)], P[i]; p2, p3 = P[i + 1], P[min(i + 2, len(P) - 1)]
        for tt in np.linspace(0, 1, 30):
            t2, t3 = tt * tt, tt * tt * tt
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * tt + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    d.line([(S(a), S(b)) for a, b in out], fill=255, width=S(wd), joint="curve")
    def f(mm):
        e = blur(mm, wd * 0.25); gy, gx = np.gradient(e)
        s = np.clip(-(gx * L[0] + gy * L[1]) * 10 * SS, -1, 1)
        return np.clip(np.asarray(c)[None, None] * (0.75 + 0.45 * s[..., None]) + 0.25 * np.clip(s, 0, 1)[..., None] ** 3, 0, 1)
    part(m, f, 6)

def pot_body(x, y, sz=22):
    lm, ld = mask_draw()
    for i in (-1, 0, 1):
        ld.rectangle([S(x + i * 8 - 1.5), S(y + sz * 0.6), S(x + i * 8 + 1.5), S(y + sz * 0.6 + 10)], fill=255)
    part(lm, lambda m: np.full((h, w, 3), 0.75, np.float32), 1)
    lit_box(x - sz * 0.6, y - sz * 0.6, x + sz * 0.6, y + sz * 0.6, col("23418c"), 0.18, 3)
    cap(x, y, sz * 0.32, col("9aa0a6"), "b5bac0")

def led(x, y, on, glow):
    cap(x, y, 8, col("ff2a1a") if on else col("5a1210"), "ff6a50" if on else "6a1a14")
    if on:
        g = np.exp(-(((xx - S(x)) ** 2 + (yy - S(y)) ** 2) / (S(26) ** 2)))
        glow[:] += g[..., None] * col("ff3018") * 0.55

# ---------------- the layout (shared by both layers)
SEC = [("DRONE 1", 60, 70, 860, 940, "ff3d8b"), ("JOYSTICK", 900, 70, 1560, 590, "18d6d0"), ("LFO A", 900, 630, 1560, 940, "ffd21a")]
COLS = [200 + i * 90 for i in range(5)]
ROWS = [("ON", 235), ("TUNE", 320), ("PAN", 405)]
knobs = []   # (x, y, r, colour, label)
for i, cx in enumerate(COLS):
    for n, ry in ROWS:
        knobs.append((cx, ry, 25, "ff3d8b", None))
knobs += [(735, 300, 72, "ff3d8b", "VOLT"),
          (170, 610, 46, "ff3d8b", "ATT"), (300, 610, 46, "ff3d8b", "RLS"),
          (460, 610, 36, "ff3d8b", "TONE"), (590, 610, 36, "ff3d8b", "DRIFT"), (720, 610, 36, "ff3d8b", "SWIRL"),
          (170, 810, 26, "ff3d8b", "LEVEL"),
          (1400, 250, 44, "18d6d0", "X AMT"), (1400, 440, 44, "18d6d0", "Y AMT"),
          (1010, 790, 46, "ffd21a", "RATE"), (1160, 790, 46, "ffd21a", "DEPTH"), (1310, 790, 36, "ffd21a", "SHAPE")]
toggles = [(310, 810, "HOLD"), (1450, 790, "SYNC")]

# the board's parts: a pot under every knob, chips, caps, resistors, wires, standoffs, the speaker
for x, y, r, c, lab in knobs:
    pot_body(x, y, 22 if r < 30 else (30 if r < 50 else 40))
ic(470, 470, 7, "TL074"); ic(600, 470, 7, "LM13700"); ic(560, 690, 4, "TL072"); ic(1000, 680, 7, "CD4060"); ic(1500, 120, 4, "LM358")
for i in range(7):
    resistor(150 + i * 40, 505)
for i in range(5):
    resistor(822, 150 + i * 62, vert=True)
for i in range(4):
    resistor(1210 + i * 36, 690, vert=True)
for x, y in [(380, 700), (480, 860), (610, 880), (1100, 680), (1260, 690), (1520, 520), (950, 140)]:
    cap(x, y, random.choice([12, 15, 18]), col(random.choice(["1d3f8a", "141414", "1d3f8a"])), "c3c7cb")
for x, y in [(640, 780), (680, 780), (1350, 680), (1060, 140)]:
    lit_box(x - 8, y - 12, x + 8, y + 12, col("e8c21a"), 0.25, 3)
block(70, 85, 46, 36, col("ff4fa0")); block(800, 880, 46, 46, col("f4e21c")); block(910, 85, 46, 36, col("f4e21c"))
block(1505, 545, 46, 36, col("ff4fa0")); block(910, 895, 46, 36, col("31d4e0")); block(1505, 645, 46, 36, col("ff4fa0"))
wire([(100, 140), (130, 520), (100, 880), (240, 930)], col("29c7d6"))
wire([(860, 160), (880, 420), (950, 560), (1100, 600), (1300, 620), (1480, 700)], col("f2e21e"), 6)
wire([(620, 930), (760, 900), (880, 960)], col("ff4f9a"), 6)
# the speaker behind the joystick's corner
jx, jy = 1090, 290
spx, spy, spr = 1215, 470, 70
m, d = mask_draw(); d.ellipse([S(spx - spr), S(spy - spr), S(spx + spr), S(spy + spr)], fill=255)
def spk(mm):
    dx, dy = (xx - S(spx)) / S(spr), (yy - S(spy)) / S(spr); dd = np.sqrt(dx * dx + dy * dy)
    ridge = 0.5 + 0.5 * np.cos(dd * 38)
    slope = np.where(dd < 0.3, -0.8, 0.5)
    lam = 0.75 + 0.35 * (-(dx * L[0] + dy * L[1]) / (dd + 1e-3)) * slope * np.clip(dd, 0, 1) + 0.08 * ridge
    c = col("e8307a") * lam[..., None]
    c[dd > 0.9] = col("c42a66") * (0.8 + 0.3 * ridge[dd > 0.9])[..., None]
    spec = np.exp(-((dx + 0.15) ** 2 + (dy + 0.2) ** 2) / 0.02) * 0.35
    return np.clip(c + spec[..., None], 0, 1)
part(m, spk, 10)
lit_box(jx - 82, jy - 82, jx + 82, jy + 82, col("141416"), 0.10, 8)
for ox, oy in ((-66, -66), (66, -66), (-66, 66), (66, 66)):
    cap(jx + ox, jy + oy, 6, col("9aa0a6"), "b5bac0")
glow = np.zeros((h, w, 3), np.float32)
for i, cx in enumerate(COLS):
    led(cx, 170, i < 3, glow)
led(1300, 735, True, glow)
pcb[:] = pcb * (1 - pa[..., None]) + parts * pa[..., None]
over(pcb, (0.92, 0.94, 0.9), m2a(SK) * 0.85)
pcb += glow

# ---------------------------------------------------------------- what sits on the acrylic
top = np.zeros((h, w, 3), np.float32); ta = np.zeros((h, w), np.float32)   # knobs, switches, the stick
frost_im, fr = mask_draw()        # the frosted print: pads, frames, title bars
ink_im, ink = mask_draw()         # the ink on the frost
F = font(FONT, 17); FT = font(FONTX, 20); FS = font(FONT, 13)
def pad(cx, cy, text, f=F, padx=10, pady=5):
    b = ink.textbbox((0, 0), text, font=f); tw, th = (b[2] - b[0]) / SS, (b[3] - b[1]) / SS
    fr.rounded_rectangle([S(cx - tw / 2 - padx), S(cy - th / 2 - pady), S(cx + tw / 2 + padx), S(cy + th / 2 + pady + 1)], radius=S(4), fill=255)
    ink.text((S(cx - tw / 2) - b[0], S(cy - th / 2) - b[1]), text, font=f, fill=255)
for name, x0, y0, x1, y1, c in SEC:
    fr.rounded_rectangle([S(x0), S(y0), S(x1), S(y1)], radius=S(10), outline=255, width=S(3))
    b = ink.textbbox((0, 0), name, font=FT); tw = (b[2] - b[0]) / SS
    fr.rounded_rectangle([S(x0 + 12), S(y0 - 16), S(x0 + 40 + tw), S(y0 + 16)], radius=S(5), fill=255)
    ink.text((S(x0 + 26) - b[0], S(y0) - (b[1] + b[3]) // 2), name, font=FT, fill=255)
for i, cx in enumerate(COLS):
    pad(cx, 132, str(i + 1), FS, 7, 3)
for n, ry in ROWS:
    pad(115, ry, n, FS, 8, 4)
for x, y, r, c, lab in knobs:
    if lab: pad(x, y + r + 26, lab)
pad(735, 418, "down | fm", FS, 8, 3)
for x, y, lab in toggles: pad(x, y + 70, lab)
pad(1090, 420, "X  CUT L+R   /   Y  FX X", FS, 10, 4)
# the maker's tag, frosted, bottom right of the LFO
pad(1440, 905, "///SWTDR34MZ", font(FONTX, 18), 10, 5)

def knob(x, y, r, c, seed):
    R = random.Random(seed)
    c = np.asarray(col(c)) * R.uniform(0.94, 1.03)
    ang = math.radians(R.uniform(-140, 140))
    x0, x1, y0, y1 = S(x - r - 2), S(x + r + 2), S(y - r - 2), S(y + r + 2)
    X, Y = xx[y0:y1, x0:x1], yy[y0:y1, x0:x1]
    dx, dy = (X - S(x)) / S(r), (Y - S(y)) / S(r); dd = np.sqrt(dx * dx + dy * dy)
    a = np.clip((1 - dd) * S(r) * 0.9, 0, 1)
    th = np.arctan2(dy, dx)
    capr = 0.74
    # the skirt: a cone sloping outwards, knurled
    knurl = 0.5 + 0.5 * np.cos(th * (36 if r > 40 else 24))
    nz = np.where(dd < capr, np.sqrt(np.clip(1 - (dd / capr) ** 2 * 0.35, 0, 1)), 0.55)
    nxy = np.where(dd < capr, dd / capr * 0.59, 0.83)
    nx, ny = dx / (dd + 1e-5) * nxy, dy / (dd + 1e-5) * nxy
    lam = np.clip(nx * L[0] + ny * L[1] + nz * L[2], 0, 1)
    rough = np.where(dd < capr, 1.0, 0.82 + 0.18 * knurl)
    out = c[None, None] * (0.22 + 0.95 * lam)[..., None] * rough[..., None]
    # the soft subsurface glow of neon plastic at the rim
    out += c[None, None] * (np.clip(dd - 0.86, 0, 1) * 1.2)[..., None] * 0.6
    # the pointer: a white line, a hair sunk
    px, py = math.cos(ang), math.sin(ang)
    along = dx * px + dy * py; across = np.abs(-dx * py + dy * px)
    pm = (along > 0.12) & (along < capr - 0.04) & (across < 0.055)
    out[pm] = np.array([0.95, 0.95, 0.92]) * (0.7 + 0.3 * lam[pm])[:, None]
    # gloss, the lamp in the cap, a thumb's polish where it is turned most
    hv = L + np.array([0, 0, 1.0]); hv /= np.linalg.norm(hv)
    spec = np.clip(nx * hv[0] + ny * hv[1] + nz * hv[2], 0, 1) ** 60 * R.uniform(0.5, 0.8)
    tpx, tpy = R.uniform(-0.3, 0.3), R.uniform(-0.3, 0.3)
    thumb = np.exp(-((dx - tpx) ** 2 + (dy - tpy) ** 2) / 0.08) * (dd < capr) * R.uniform(0.04, 0.10)
    out += (spec + thumb)[..., None]
    # grime in the knurl and the seam, its own amount
    gr = R.uniform(0.15, 0.5)
    noise = rng.random(dd.shape)
    dirt = ((dd > capr) & (knurl < 0.25) & (noise < gr * 0.5)) | ((np.abs(dd - capr) < 0.03) & (noise < gr))
    out[dirt] *= 0.45
    out = np.clip(out, 0, 1)
    sl = (slice(y0, y1), slice(x0, x1))
    top[sl] = top[sl] * (1 - a[..., None]) + out * a[..., None]
    ta[sl] = np.maximum(ta[sl], a)

def toggle(x, y, seed):
    R = random.Random(seed)
    def disc(cx, cy, r, c0, c1, ring=False):
        x0, x1, y0, y1 = S(cx - r - 2), S(cx + r + 2), S(cy - r - 2), S(cy + r + 2)
        X, Y = xx[y0:y1, x0:x1], yy[y0:y1, x0:x1]
        dx, dy = (X - S(cx)) / S(r), (Y - S(cy)) / S(r); dd = np.sqrt(dx * dx + dy * dy)
        a = np.clip((1 - dd) * S(r) * 0.9, 0, 1)
        t = np.clip(0.5 - 0.5 * (dx * 0.7 + dy * 0.7) / (dd + 0.3), 0, 1)
        o = np.asarray(c0) * t[..., None] + np.asarray(c1) * (1 - t[..., None])
        if ring: o *= (0.85 + 0.25 * np.cos(dd * 20))[..., None]
        sl = (slice(y0, y1), slice(x0, x1))
        top[sl] = top[sl] * (1 - a[..., None]) + np.clip(o, 0, 1) * a[..., None]; ta[sl] = np.maximum(ta[sl], a)
    disc(x, y, 30, (0.92, 0.93, 0.95), (0.35, 0.36, 0.38), True)       # washer
    # hex nut
    m, d = mask_draw(); d.regular_polygon((S(x), S(y), S(22)), 6, rotation=R.uniform(0, 60), fill=255)
    nm = m2a(m); gy, gx = np.gradient(blur(nm, 1.2))
    s = np.clip(-(gx * L[0] + gy * L[1]) * 12 * SS, -1, 1)
    o = np.clip(0.62 + 0.35 * s - 0.15 * ((yy - S(y)) / S(22)), 0, 1)
    top[:] = top * (1 - nm[..., None]) + o[..., None] * nm[..., None] * np.array([1, 1, 1.03]); ta[:] = np.maximum(ta, nm)
    disc(x, y, 12, (0.95, 0.95, 0.97), (0.3, 0.3, 0.32))              # the bushing
    # the lever: a chrome rod towards the bottom, a ball at its end
    ex, ey = x + R.uniform(-4, 4), y + 40
    x0, x1, y0, y1 = S(x - 12), S(x + 12), S(y), S(ey + 2)
    X, Y = xx[y0:y1, x0:x1], yy[y0:y1, x0:x1]
    tt = np.clip((Y - S(y)) / (S(ey) - S(y)), 0, 1); cx = S(x) + (S(ex) - S(x)) * tt
    rr = S(6.5) - tt * S(2)
    u = (X - cx) / rr
    a = np.clip((1 - np.abs(u)) * rr * 0.5, 0, 1)
    o = np.clip(0.25 + 0.75 * np.exp(-((u + 0.35) ** 2) / 0.05) + 0.2 * (1 - np.abs(u)), 0, 1)
    sl = (slice(y0, y1), slice(x0, x1))
    top[sl] = top[sl] * (1 - a[..., None]) + o[..., None] * a[..., None]; ta[sl] = np.maximum(ta[sl], a)
    disc(ex, ey, 9, (1, 1, 1), (0.28, 0.28, 0.3))

for i, (x, y, r, c, lab) in enumerate(knobs):
    knob(x, y, r, c, 100 + i)
for i, (x, y, lab) in enumerate(toggles):
    toggle(x, y, 7 + i)

# the joystick: a hole in the acrylic with a bright bevel, the black boot, a teal ball
jx, jy = 1090, 290
hole = np.clip((S(92) - np.sqrt((xx - S(jx)) ** 2 + (yy - S(jy)) ** 2)) / SS, 0, 1)
dj = np.sqrt((xx - S(jx)) ** 2 + (yy - S(jy)) ** 2) / S(92); thj = np.arctan2(yy - S(jy), xx - S(jx))
boot = np.clip((S(80) - np.sqrt((xx - S(jx)) ** 2 + (yy - S(jy)) ** 2)) / SS, 0, 1)
bc = 0.07 + 0.05 * np.cos(dj * 55) * (dj > 0.25) + 0.06 * np.clip(-(np.cos(thj) * L[0] + np.sin(thj) * L[1]), 0, 1) * dj
over(top, np.stack([bc, bc, bc * 1.05], -1), boot); ta = np.maximum(ta, boot)
sx, sy = jx + 6, jy - 10
shaft = np.clip((S(9) - np.abs(xx - S(jx + 3) - (yy - S(jy)) * -0.3)) / SS, 0, 1) * ((yy > S(sy)) & (yy < S(jy)))
over(top, (0.6, 0.62, 0.65), shaft)
knob(sx, sy, 34, "18d6d0", 77)

# the parts on the acrylic throw their shadow through it onto the board, 4 mm down
fa = m2a(frost_im)
cast = np.maximum(ta, fa * 0.35)
sh = blur(nd_shift(cast, (S(22), S(17)), order=0), 9)
pcb[:] = pcb * (1 - 0.62 * sh[..., None])
sh2 = blur(nd_shift(ta, (S(5), S(4)), order=0), 2.5)
pcb[:] = pcb * (1 - 0.35 * sh2[..., None])

# the acrylic: a whisper of tint, the board a little darker beneath
img = pcb * np.array([0.93, 0.96, 0.97]) + np.array([0.01, 0.015, 0.02])
# the frost: what is beneath blurred and lifted
fb = blur(img, 10)
frost = np.clip(fb * 0.35 + 0.58, 0, 1) * np.array([0.98, 0.99, 1.0])
over(img, frost, fa * 0.92)
# the frost's own edge catches light
gy, gx = np.gradient(blur(fa, 1.0))
ed = np.clip(-(gx * L[0] + gy * L[1]) * 10 * SS, -1, 1)
img += (ed * 0.10)[..., None]
over(img, col("17181a"), m2a(ink_im) * fa)
# the hole for the joystick: its cut edge bright and milky
he = np.clip(1 - np.abs(dj - 1.0) * 14, 0, 1) * (0.5 + 0.5 * np.clip(-(np.cos(thj) * L[0] + np.sin(thj) * L[1]), 0, 1))
img += (he * 0.35)[..., None] * np.array([0.8, 0.95, 0.9])
over(img, top, ta)

# ---------------------------------------------------------------- the room on the acrylic
# the studio lamp: a broad soft window of light, only on the acrylic, strongest upper left
lamp = np.exp(-(((xx - S(380)) / S(520)) ** 2 + ((yy - S(120)) / S(260)) ** 2))
lamp2 = np.exp(-(((xx - S(1250)) / S(240)) ** 2 + ((yy - S(60)) / S(90)) ** 2)) * 0.5
streak = np.exp(-(((xx - S(300)) + (yy - S(200)) * 0.7) / S(70)) ** 2) * np.exp(-((yy - S(250)) / S(320)) ** 2) * 0.35
sbx = 1 / (1 + np.exp(-(xx - S(120)) / S(40))) * 1 / (1 + np.exp((xx - S(620)) / S(60)))
sby = 1 / (1 + np.exp(-(yy - S(40)) / S(30))) * 1 / (1 + np.exp((yy - S(330)) / S(90)))
softbox = sbx * sby * (1 - (yy - S(40)) / S(600)).clip(0, 1)
refl = (softbox * 0.17 + lamp * 0.07 + lamp2 * 0.08 + streak * 0.05) * (1 - ta * 0.8)
img = 1 - (1 - img) * (1 - refl[..., None] * np.array([1.0, 0.98, 0.94]))
# hairline swirls and a few scratches: seen where the light is
sc_im, sc = mask_draw()
for _ in range(260):
    cx, cy, r = random.uniform(0, W), random.uniform(0, H), random.uniform(40, 260)
    a0 = random.uniform(0, 360)
    sc.arc([S(cx - r), S(cy - r), S(cx + r), S(cy + r)], a0, a0 + random.uniform(6, 30), fill=random.randint(60, 160), width=1)
for _ in range(14):
    x, y = random.uniform(0, W), random.uniform(0, H); a = random.uniform(0, math.pi)
    ln = random.uniform(20, 120)
    sc.line([(S(x), S(y)), (S(x + math.cos(a) * ln), S(y + math.sin(a) * ln))], fill=200, width=S(1))
scr = m2a(sc_im) * (0.25 + 2.2 * (lamp * 0.6 + lamp2 + streak)) * (1 - ta)
img += (scr * 0.10)[..., None]
# two fingerprints near the knobs one reaches for most
for fx, fy, fa_ in ((340, 700, 0.3), (840, 380, -0.5)):
    X, Y = xx - S(fx), yy - S(fy)
    u, v = X * math.cos(fa_) + Y * math.sin(fa_), -X * math.sin(fa_) + Y * math.cos(fa_)
    e = np.sqrt((u / S(26)) ** 2 + (v / S(34)) ** 2)
    ridges = (0.5 + 0.5 * np.cos(e * 60 + 0.3 * np.sin(u / S(9)))) * np.clip(1 - e, 0, 1) ** 0.6 * (e < 1)
    img += (ridges * 0.045 * (1 - ta))[..., None]
# dust: specks on the acrylic, more in the corners and along the frames, each with a little shadow
du_im, du = mask_draw(); ds_im, ds = mask_draw()
for _ in range(900):
    if random.random() < 0.5:
        x, y = random.uniform(0, W), random.uniform(0, H)
    else:
        nm, x0, y0, x1, y1, c = random.choice(SEC)
        if random.random() < 0.5: x, y = random.choice([x0, x1]) + random.gauss(0, 10), random.uniform(y0, y1)
        else: x, y = random.uniform(x0, x1), random.choice([y0, y1]) + random.gauss(0, 10)
    r = random.choice([0.6, 0.8, 1.0, 1.2, 1.6, 2.2])
    du.ellipse([S(x - r), S(y - r), S(x + r), S(y + r)], fill=random.randint(120, 230))
    ds.ellipse([S(x - r + 0.8), S(y - r + 0.8), S(x + r + 0.8), S(y + r + 0.8)], fill=120)
img = img * (1 - 0.25 * blur(m2a(ds_im), 0.5)[..., None])
over(img, (0.80, 0.78, 0.72), m2a(du_im) * 0.75)
# lint: a couple of fibres
fb_im, fbd = mask_draw()
for _ in range(5):
    x, y = random.uniform(0, W), random.uniform(0, H)
    pts = [(x, y)]
    for k in range(6):
        x += random.uniform(-9, 9); y += random.uniform(-9, 9); pts.append((x, y))
    fbd.line([(S(a), S(b)) for a, b in pts], fill=200, width=S(1))
over(img, (0.82, 0.80, 0.76), m2a(fb_im) * 0.5)

# ---------------------------------------------------------------- the panel's edge: thick acrylic, its cut glowing
E = 30
outside = (xx < S(E)) | (yy < S(E))
desk = 0.10 + 0.02 * gaussian_filter(rng.standard_normal((h, w)), 6 * SS)
img[outside] = np.stack([desk, desk * 0.95, desk * 0.9], -1)[outside]
band = ((xx >= S(E)) & (xx < S(E + 22))) | ((yy >= S(E)) & (yy < S(E + 22)))
dist = np.minimum(np.where(xx >= S(E), xx - S(E), 1e9), np.where(yy >= S(E), yy - S(E), 1e9)) / S(22)
edge = np.clip(1 - dist, 0, 1)
img += (edge ** 1.3 * 0.45)[..., None] * np.array([0.75, 0.95, 0.9]) * (~outside)[..., None]
img[(np.abs(xx - S(E)) < S(1.2)) & (yy >= S(E))] = (0.92, 0.97, 0.96)
img[(np.abs(yy - S(E)) < S(1.2)) & (xx >= S(E))] = (0.92, 0.97, 0.96)

out = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
out.save(sys.argv[1] if len(sys.argv) > 1 else "/tmp/clear/clear.png")
