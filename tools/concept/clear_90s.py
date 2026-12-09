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


# ================================================================ SOLARIUM-23A clear case, 90s phone style
# what is under the case: a pale floor, lit by the lamp from the upper left
img = np.zeros((h, w, 3), np.float32)
floor = col("c6e2e8")
lo = gaussian_filter(rng.standard_normal((h // 16, w // 16)), 4)
lo = np.kron(lo, np.ones((16, 16)))[:h, :w]; lo /= np.abs(lo).max()
light = 1.04 - 0.12 * ((xx / w) * 0.6 + (yy / h) * 0.4)
img[:] = floor * light[..., None] * (1 + 0.015 * lo[..., None]) + rng.standard_normal((h, w))[..., None] * 0.006

inner = np.zeros((h, w, 3), np.float32); ia = np.zeros((h, w), np.float32)   # the parts inside, on the floor
def put(m, rgb, height):
    """a part inside the case: drawn, and its coloured shadow on the floor"""
    global ia
    sh = blur(nd_shift(m, (S(height * 0.8), S(height * 0.65)), order=0), height * 0.45)
    tint = np.clip(blur(rgb * m[..., None], height * 0.45) / (sh[..., None] + 1e-4), 0, 1) if False else None
    img[:] = img * (1 - 0.30 * sh[..., None])
    inner[:] = inner * (1 - m[..., None]) + rgb * m[..., None]
    ia = np.maximum(ia, m)

def plastic(m, c, gloss=0.35, bevel=5, height=8, trans=0.0):
    """neon plastic: lit from the upper left, bevelled, a soft gloss"""
    e = blur(m, bevel * 0.6); gy, gx = np.gradient(e)
    s = np.clip(-(gx * L[0] + gy * L[1]) * 9 * SS, -1, 1)
    rgb = np.asarray(c)[None, None, :] * (0.88 + 0.30 * s[..., None])
    rgb += gloss * np.clip(s, 0, 1)[..., None] ** 2
    put(m, np.clip(rgb, 0, 1), height)

def rbox(x0, y0, x1, y1, r):
    m, d = mask_draw(); d.rounded_rectangle([S(x0), S(y0), S(x1), S(y1)], radius=S(r), fill=255); return m2a(m)
def circ(x, y, r):
    m, d = mask_draw(); d.ellipse([S(x - r), S(y - r), S(x + r), S(y + r)], fill=255); return m2a(m)

def screw(x, y, r=7):
    dx, dy = (xx - S(x)) / S(r), (yy - S(y)) / S(r); dd = np.sqrt(dx * dx + dy * dy)
    m = np.clip((1 - dd) * S(r) * 0.8, 0, 1)
    sh = np.clip(0.75 - 0.5 * (dx * L[0] + dy * L[1]), 0.25, 1.3)
    rgb = np.stack([sh * 0.80, sh * 0.82, sh * 0.85], -1)
    cross = ((np.abs(dx - dy) < 0.12) | (np.abs(dx + dy) < 0.12)) & (dd < 0.6)
    rgb[cross] *= 0.4
    rgb += (np.exp(-((dx + 0.35) ** 2 + (dy + 0.4) ** 2) / 0.05) * 0.4)[..., None]
    put(m, np.clip(rgb, 0, 1), 3)

def coil(pts, c, wd=9, turns=0.42):
    """a coiled cord: a curve drawn as tight loops"""
    P = np.array(pts, float); path = []
    for i in range(len(P) - 1):
        p0, p1 = P[max(i - 1, 0)], P[i]; p2, p3 = P[i + 1], P[min(i + 2, len(P) - 1)]
        for t in np.linspace(0, 1, 120):
            t2, t3 = t * t, t * t * t
            path.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    path = np.array(path)
    m, d = mask_draw()
    hl, hd = mask_draw()
    for k in range(1, len(path)):
        a, b = path[k - 1], path[k]
        t = b - a; n = np.array([-t[1], t[0]]) / (np.linalg.norm(t) + 1e-6)
        ph = k * turns
        tn = t / (np.linalg.norm(t) + 1e-6)
        o1 = a + n * math.sin(ph) * 9 + tn * math.cos(ph) * 6; o2 = b + n * math.sin(ph + turns) * 9 + tn * math.cos(ph + turns) * 6
        d.line([(S(o1[0]), S(o1[1])), (S(o2[0]), S(o2[1]))], fill=255, width=S(wd * 0.5))
        if math.cos(ph) > 0.4: hd.line([(S(o1[0] - 1.5), S(o1[1] - 1.5)), (S(o2[0] - 1.5), S(o2[1] - 1.5))], fill=255, width=S(2))
    mm = m2a(m)
    rgb = np.asarray(c)[None, None] * (0.75 + 0.25 * blur(mm, 1.5)[..., None]) + 0.35 * m2a(hl)[..., None]
    put(mm, np.clip(rgb, 0, 1), 7)

def wire(pts, c, wd=4):
    P = np.array(pts, float); out = []
    for i in range(len(P) - 1):
        p0, p1 = P[max(i - 1, 0)], P[i]; p2, p3 = P[i + 1], P[min(i + 2, len(P) - 1)]
        for t in np.linspace(0, 1, 30):
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    m, d = mask_draw(); d.line([(S(a), S(b)) for a, b in out], fill=255, width=S(wd), joint="curve")
    mm = m2a(m); e = blur(mm, wd * 0.25); gy, gx = np.gradient(e)
    s = np.clip(-(gx * L[0] + gy * L[1]) * 10 * SS, -1, 1)
    put(mm, np.clip(np.asarray(c)[None, None] * (0.8 + 0.35 * s[..., None]), 0, 1), 4)

def bell(x, y, r, c):
    """the phone's bell: a domed neon cup with a chrome nut in the middle"""
    dx, dy = (xx - S(x)) / S(r), (yy - S(y)) / S(r); dd = np.sqrt(dx * dx + dy * dy)
    m = np.clip((1 - dd) * S(r) * 0.6, 0, 1)
    nz = np.sqrt(np.clip(1 - dd ** 2 * 0.75, 0, 1)); nx, ny = dx * 0.85, dy * 0.85
    lam = np.clip(nx * L[0] + ny * L[1] + nz * L[2], 0, 1)
    rim = (dd > 0.86)
    rgb = np.asarray(c)[None, None] * (0.35 + 0.8 * lam)[..., None]
    rgb[rim] *= 0.8
    rgb += (np.clip(nx * -0.5 + ny * -0.6 + nz * 0.62, 0, 1) ** 40 * 0.5)[..., None]
    put(m, np.clip(rgb, 0, 1), 14)
    screw(x, y, r * 0.16)

GLOWS = []
def led(x, y, on):
    dx, dy = (xx - S(x)) / S(9), (yy - S(y)) / S(9); dd = np.sqrt(dx * dx + dy * dy)
    m = np.clip((1 - dd) * S(9) * 0.8, 0, 1)
    c = col("ff2a2a") if on else col("8a2020")
    rgb = c[None, None] * (0.7 + 0.5 * np.clip(1 - dd, 0, 1))[..., None] + (np.exp(-((dx + 0.3) ** 2 + (dy + 0.35) ** 2) / 0.04) * 0.6)[..., None]
    put(m, np.clip(rgb, 0, 1), 5)
    if on:
        g = np.exp(-(((xx - S(x)) ** 2 + (yy - S(y)) ** 2) / (S(30) ** 2)))
        GLOWS.append((x, y))

# ---------------- the layout
PINK, TEAL, YEL, PURP, BLUE = "ff3f8e", "1cc8d4", "ffd31f", "7a4bd6", "2a7fe0"
SEC = [("DRONE 1", 60, 70, 860, 940, PURP), ("JOYSTICK", 900, 70, 1560, 590, BLUE), ("LFO A", 900, 630, 1560, 940, "17b3ab")]
TINT = {"DRONE 1": "a68cff", "JOYSTICK": "2f86ff", "LFO A": "23cfc6"}
COLS = [200 + i * 90 for i in range(5)]
ROWS = [("ON", 235), ("TUNE", 320), ("PAN", 405)]
knobs = []
for i, cx in enumerate(COLS):
    for n, ry in ROWS:
        knobs.append((cx, ry, 25, PINK, None))
knobs += [(735, 300, 72, PINK, "VOLT"),
          (170, 610, 46, PINK, "ATT"), (300, 610, 46, PINK, "RLS"),
          (460, 610, 36, PINK, "TONE"), (590, 610, 36, PINK, "DRIFT"), (720, 610, 36, PINK, "SWIRL"),
          (170, 810, 26, PINK, "LEVEL"),
          (1400, 250, 44, "ff8a1c", "X AMT"), (1400, 440, 44, "ff8a1c", "Y AMT"),
          (1010, 790, 46, YEL, "RATE"), (1160, 790, 46, YEL, "DEPTH"), (1310, 790, 36, YEL, "SHAPE")]
toggles = [(310, 810, "HOLD"), (1450, 790, "SYNC")]

# ---------------- the few parts inside: neon brackets holding the pots, the bell, a cord, one small board
# drone 1: a yellow rail under each row of small knobs, a teal block under each big one
for n, ry in ROWS:
    plastic(rbox(165, ry - 17, 595, ry + 17, 8), col(YEL), height=7)
    for cx in COLS: screw(cx + 30, ry + 9, 4.5)
plastic(rbox(670, 235, 800, 365, 18), col(TEAL), height=9)
for x, y in ((684, 249), (786, 249), (684, 351), (786, 351)): screw(x, y, 6)
for x in (170, 300):
    plastic(rbox(x - 36, 574, x + 36, 646, 10), col(TEAL), height=8)
plastic(rbox(420, 588, 760, 632, 10), col(PURP), height=7)
# the LEDs on a little pink strip
plastic(rbox(165, 156, 595, 184, 8), col(PINK), height=6)
for i, cx in enumerate(COLS): led(cx, 170, i < 3)
# a small purple board with a yellow chip
plastic(rbox(470, 690, 700, 830, 6), col(PURP), height=5)
plastic(rbox(540, 720, 620, 790, 3), col(YEL), height=4)
for x, y in ((486, 706), (684, 706), (486, 814), (684, 814)): screw(x, y, 5)
wire([(580, 790), (600, 870), (700, 900), (820, 860)], col("f4f4f0"), 3)
wire([(560, 790), (530, 880), (420, 900), (340, 870)], col("e23b3b"), 3)
# the joystick's bell, pink, half under the stick
bell(1170, 430, 92, col(PINK))
plastic(rbox(1010, 200, 1170, 360, 14), col(BLUE), height=10)
for x, y in ((1026, 216), (1154, 216), (1026, 344), (1154, 344)): screw(x, y, 6)
plastic(rbox(1362, 212, 1438, 288, 12), col(PURP), height=8); plastic(rbox(1362, 402, 1438, 478, 12), col(PURP), height=8)
# the LFO: a teal rail, the sync switch on a yellow block, one LED
plastic(rbox(960, 755, 1360, 825, 12), col(TEAL), height=8)
plastic(rbox(1415, 755, 1485, 825, 10), col(PINK), height=8)
led(1310, 705, True)
# the cord, coiled, running from the drones over to the LFO
coil([(880, 40), (878, 300), (882, 600), (879, 990)], col(TEAL), 8, 0.55)

for name, x0, y0, x1, y1, c in SEC:
    for bx, by in ((x0 + 34, y0 + 34), (x1 - 34, y0 + 34), (x0 + 34, y1 - 34), (x1 - 34, y1 - 34)):
        dx, dy = (xx - S(bx)) / S(15), (yy - S(by)) / S(15); dd = np.sqrt(dx * dx + dy * dy)
        ringm = np.clip((1 - dd) * S(15) * 0.6, 0, 1)
        lit = np.clip(-(dx * L[0] + dy * L[1]), -1, 1)
        rgb = np.stack([0.86 + 0.1 * lit] * 3, -1) * np.array([0.95, 1.0, 1.0])
        rgb = rgb * (0.85 + 0.15 * np.cos(dd * 9))[..., None]
        put(ringm * 0.75, np.clip(rgb, 0, 1), 6)
        screw(bx, by, 6)
img[:] = img * (1 - ia[..., None]) + inner * ia[..., None]

# ---------------- the acrylic: its ribs (the section walls), clear with bright edges
rib = np.zeros((h, w), np.float32)
for name, x0, y0, x1, y1, c in SEC:
    m, d = mask_draw(); d.rounded_rectangle([S(x0), S(y0), S(x1), S(y1)], radius=S(16), outline=255, width=S(8)); rib = np.maximum(rib, m2a(m))
gy, gx = np.gradient(blur(rib, 1.5))
re = np.clip(-(gx * L[0] + gy * L[1]) * 14 * SS, -1, 1)
img[:] = img * (1 - 0.10 * rib[..., None]) + (np.clip(re, 0, 1) * 0.55)[..., None] - (np.clip(-re, 0, 1) * 0.18)[..., None]
# the walls throw a faint shadow and a bright caustic line onto the floor
rs = blur(nd_shift(rib, (S(16), S(13)), order=0), 4)
img[:] = img * (1 - 0.10 * rs[..., None])
rc = blur(nd_shift(rib, (S(20), S(17)), order=0), 1.5) - rs * 0.8
img += (np.clip(rc, 0, 1) * 0.10)[..., None]

# ---------------- on the acrylic: the print, the stickers, the knobs
top = np.zeros((h, w, 3), np.float32); ta = np.zeros((h, w), np.float32)
ink_im, ink = mask_draw()
F = font(FONTX, 17); FT = font(FONTX, 21); FS = font(FONT, 14)
def text(cx, cy, s, f=F):
    b = ink.textbbox((0, 0), s, font=f)
    ink.text((S(cx) - (b[0] + b[2]) // 2, S(cy) - (b[1] + b[3]) // 2), s, font=f, fill=255)
stick = []  # stickers: (mask, colour)
for name, x0, y0, x1, y1, c in SEC:
    b = ink.textbbox((0, 0), name, font=FT); tw = (b[2] - b[0]) / SS
    stick.append((rbox(x0 + 18, y0 - 18, x0 + 52 + tw, y0 + 18, 6), col(c), name, x0 + 35 + tw / 2, y0))
for i, cx in enumerate(COLS): text(cx, 132, str(i + 1), FS)
for n, ry in ROWS: text(115, ry, n, FS)
for x, y, r, c, lab in knobs:
    if lab: text(x, y + r + 24, lab)
text(735, 418, "down | fm", FS)
for x, y, lab in toggles: text(x, y + 66, lab)
text(1090, 540, "X  CUT L+R   /   Y  FX X", FS)

for i, (x, y, r, c, lab) in enumerate(knobs): knob(x, y, r, c.lower(), 100 + i)
for i, (x, y, lab) in enumerate(toggles): toggle(x, y, 7 + i)
# the joystick: a clear dome in a hole, the stick, a yellow ball
jx, jy = 1090, 280
dx_, dy_ = (xx - S(jx)) / S(64), (yy - S(jy)) / S(64); dd_ = np.sqrt(dx_ ** 2 + dy_ ** 2)
bm = np.clip((1 - dd_) * S(64) * 0.6, 0, 1)
nz_ = np.sqrt(np.clip(1 - dd_ ** 2 * 0.8, 0, 1)); lam_ = np.clip(dx_ * 0.9 * L[0] + dy_ * 0.9 * L[1] + nz_ * L[2], 0, 1)
rings = 0.82 + 0.18 * np.cos(dd_ * 34)
brgb = col(PURP)[None, None] * ((0.35 + 0.8 * lam_) * rings)[..., None] + (np.clip(-dx_ * 0.5 - dy_ * 0.6 + nz_ * 0.6, 0, 1) ** 30 * 0.45)[..., None]
over(top, np.clip(brgb, 0, 1), bm); ta = np.maximum(ta, bm)
shaft = np.clip((S(8) - np.abs(xx - S(jx + 4))) / SS, 0, 1) * ((yy > S(jy - 30)) & (yy < S(jy)))
over(top, (0.75, 0.77, 0.8), shaft); ta = np.maximum(ta, shaft)
knob(jx + 6, jy - 34, 30, YEL.lower(), 78)

# everything on the acrylic throws its shadow 2 cm down onto the floor, coloured by what it is
sh = blur(nd_shift(ta, (S(30), S(24)), order=0), 12)
tint = blur(nd_shift(top * ta[..., None], (S(30), S(24), 0), order=0), 12) / (sh[..., None] + 1e-3)
shade = 1 - 0.38 * sh[..., None] * (1 - 0.55 * np.clip(tint, 0, 1))
img[:] = img * shade
sh2 = blur(nd_shift(ta, (S(4), S(3)), order=0), 2)
over(img, (0, 0, 0), sh2 * 0.0)
# each section a piece of coloured see-through plastic, like the 90s consoles
for name, x0, y0, x1, y1, c in SEC:
    sm = rbox(x0, y0, x1, y1, 16)
    tc = col(TINT[name])
    # what is beneath: bent a little at the rim (refraction), hazed, then coloured
    dist_in = np.minimum.reduce([xx - S(x0), S(x1) - xx, yy - S(y0), S(y1) - yy]) / SS
    rim = np.clip(1 - dist_in / 30, 0, 1) * sm
    bent = np.stack([nd_shift(img[..., k], (S(3), S(3)), order=1) for k in range(3)], -1)
    under = img * (1 - rim[..., None]) + bent * rim[..., None]
    under = under * 0.75 + blur(under, 2.5) * 0.25
    trans = 0.58 + 0.42 * tc
    col_ = under * trans + tc * 0.05
    # thicker at the rim: deeper colour, and the edge glows with the light it carries
    col_ = col_ * (1 - 0.35 * rim[..., None] * (1 - tc)) + tc * (0.25 * rim ** 2)[..., None]
    gy, gx = np.gradient(blur(sm, 1.2))
    lit = np.clip(-(gx * L[0] + gy * L[1]) * 12 * SS, -1, 1)
    col_ += (np.clip(lit, 0, 1) * 0.45)[..., None] * (0.6 + 0.4 * tc)
    col_ -= (np.clip(-lit, 0, 1) * 0.15)[..., None]
    img[:] = img * (1 - sm[..., None]) + np.clip(col_, 0, 1) * sm[..., None]
for gx_, gy_ in GLOWS:
    g = np.exp(-(((xx - S(gx_)) ** 2 + (yy - S(gy_)) ** 2) / (S(16) ** 2)))
    img[:] = 1 - (1 - img) * (1 - g[..., None] * col("ff3a2a") * 0.9)
    g2 = np.exp(-(((xx - S(gx_)) ** 2 + (yy - S(gy_)) ** 2) / (S(40) ** 2)))
    img[:] += g2[..., None] * col("ff4a30") * 0.18
# stickers, like the phone's keypad card
for m, c, name, cx, cy in stick:
    gy, gx = np.gradient(blur(m, 1.0)); e = np.clip(-(gx * L[0] + gy * L[1]) * 10 * SS, -1, 1)
    s = blur(nd_shift(m, (S(3), S(2.5)), order=0), 1.5)
    img[:] = img * (1 - 0.25 * s[..., None])
    over(img, np.clip(c[None, None] * (0.95 + 0.15 * e[..., None]), 0, 1), m)
    d = ImageDraw.Draw(ink_im)
    b = d.textbbox((0, 0), name, font=FT)
    tm, td = mask_draw(); td.text((S(cx) - (b[0] + b[2]) // 2, S(cy) - (b[1] + b[3]) // 2), name, font=FT, fill=255)
    over(img, (1, 1, 1), m2a(tm))
# the print: deep navy, a hair of shadow below it on the floor
im_ = m2a(ink_im)
img[:] = img * (1 - 0.035 * blur(nd_shift(im_, (S(30), S(24)), order=0), 3)[..., None])
over(img, col("1d2244"), im_)
over(img, top, ta)
# the maker's tag on a little navy card with a yellow band, like the phone's label
tg = rbox(1370, 880, 1540, 922, 5)
over(img, col("1d2244"), tg)
band = rbox(1370, 914, 1540, 922, 2) * tg
over(img, col(YEL), band)
tm, td = mask_draw(); b = td.textbbox((0, 0), "///SWTDR34MZ", font=FT)
td.text((S(1455) - (b[0] + b[2]) // 2, S(898) - (b[1] + b[3]) // 2), "///SWTDR34MZ", font=FT, fill=255)
over(img, (1, 1, 1), m2a(tm))

# ---------------- the room in the acrylic
sbx = 1 / (1 + np.exp(-(xx - S(120)) / S(40))) * 1 / (1 + np.exp((xx - S(620)) / S(60)))
sby = 1 / (1 + np.exp(-(yy - S(40)) / S(30))) * 1 / (1 + np.exp((yy - S(330)) / S(90)))
softbox = sbx * sby * (1 - (yy - S(40)) / S(600)).clip(0, 1)
lamp2 = np.exp(-(((xx - S(1250)) / S(240)) ** 2 + ((yy - S(60)) / S(90)) ** 2)) * 0.5
refl = (softbox * 0.20 + lamp2 * 0.10) * (1 - ta * 0.8)
img = 1 - (1 - img) * (1 - refl[..., None])
sc_im, sc = mask_draw()
for _ in range(260):
    cx, cy, r = random.uniform(0, W), random.uniform(0, H), random.uniform(40, 260); a0 = random.uniform(0, 360)
    sc.arc([S(cx - r), S(cy - r), S(cx + r), S(cy + r)], a0, a0 + random.uniform(6, 30), fill=random.randint(60, 160), width=1)
for _ in range(12):
    x, y = random.uniform(0, W), random.uniform(0, H); a = random.uniform(0, math.pi); ln = random.uniform(20, 120)
    sc.line([(S(x), S(y)), (S(x + math.cos(a) * ln), S(y + math.sin(a) * ln))], fill=200, width=S(1))
scr = m2a(sc_im) * (0.2 + 2.5 * (softbox + lamp2)) * (1 - ta)
img = img * (1 - (scr * 0.05)[..., None]) + (scr * 0.06)[..., None]
for fx, fy, fa_ in ((340, 700, 0.3), (840, 380, -0.5)):
    X, Y = xx - S(fx), yy - S(fy)
    u, v = X * math.cos(fa_) + Y * math.sin(fa_), -X * math.sin(fa_) + Y * math.cos(fa_)
    e = np.sqrt((u / S(26)) ** 2 + (v / S(34)) ** 2)
    ridges = (0.5 + 0.5 * np.cos(e * 60 + 0.3 * np.sin(u / S(9)))) * np.clip(1 - e, 0, 1) ** 0.6 * (e < 1)
    img = img * (1 - (ridges * 0.035 * (1 - ta))[..., None])
du_im, du = mask_draw(); ds_im, ds = mask_draw()
for _ in range(380):
    if random.random() < 0.5: x, y = random.uniform(0, W), random.uniform(0, H)
    else:
        nm, x0, y0, x1, y1, c = random.choice(SEC)
        if random.random() < 0.5: x, y = random.choice([x0, x1]) + random.gauss(0, 10), random.uniform(y0, y1)
        else: x, y = random.uniform(x0, x1), random.choice([y0, y1]) + random.gauss(0, 10)
    r = random.choice([0.5, 0.6, 0.8, 1.0, 1.3])
    du.ellipse([S(x - r), S(y - r), S(x + r), S(y + r)], fill=random.randint(120, 230))
    ds.ellipse([S(x - r + 1), S(y - r + 1), S(x + r + 1), S(y + r + 1)], fill=150)
img = img * (1 - 0.12 * blur(m2a(ds_im), 0.5)[..., None])
over(img, (0.70, 0.68, 0.64), m2a(du_im) * 0.45)

# ---------------- the case's edge: thick clear plastic, rounded, its cut catching light
E = 30
outside = (xx < S(E)) | (yy < S(E))
desk = 0.16 + 0.015 * gaussian_filter(rng.standard_normal((h, w)), 6 * SS)
img[outside] = np.stack([desk, desk * 0.97, desk * 0.94], -1)[outside]
dist = np.minimum(np.where(xx >= S(E), xx - S(E), 1e9), np.where(yy >= S(E), yy - S(E), 1e9)) / S(26)
edge = np.clip(1 - dist, 0, 1)
img = img * (1 - (edge ** 2 * 0.25)[..., None]) + (np.clip(np.sin(edge * math.pi) ** 6, 0, 1) * 0.30)[..., None] * (~outside)[..., None]
img[(np.abs(xx - S(E)) < S(1.2)) & (yy >= S(E))] = (0.97, 0.99, 1.0)
img[(np.abs(yy - S(E)) < S(1.2)) & (xx >= S(E))] = (0.97, 0.99, 1.0)

out = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
out.save(sys.argv[1] if len(sys.argv) > 1 else "/tmp/clear/clear2.png")
