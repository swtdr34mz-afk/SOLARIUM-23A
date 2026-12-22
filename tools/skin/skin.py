#!/usr/bin/env python3
"""SOLARIUM-23A's dark panel as a real object: plates, knobs, switches, glass and print modelled from the plugin's own layout
   (s23_panel --layout layout.json), lit by one softbox at the upper left, rendered with Blender's Cycles.
   python3 skin.py layout.json PALETTE out.png      env: PPU (pixels per unit), SAMPLES, CROP=x,y,w,h
   MODE=full   the whole thing as one picture, print, values and lamps included (a proposal)
   MODE=bg     the still panel for the plugin: no print (the plugin draws it sharp), no knobs, levers, caps (only their shadows), lamps off
   MODE=parts  the moving parts for the plugin, each with alpha, as one sheet (out.png + out.json)
   PRINT=file  also writes the print (texts and lines at their places) as a C++ table"""
import bpy, json, math, os, random, sys, zlib
from mathutils import Vector
from PIL import Image, ImageDraw, ImageFont, ImageFilter
L = json.load(open(sys.argv[1])); PAL = sys.argv[2]; OUT = sys.argv[3]
PPU = float(os.environ.get("PPU", "1")); SAMPLES = int(os.environ.get("SAMPLES", "48")); CROP = os.environ.get("CROP")
FONTS = os.environ.get("FONTS", "/tmp/skin/fonts"); TAG = os.environ.get("TAG", "/home/claude/solaris-23/res/swtdr34mz-tag.png")
W, H = 1560, 1000; TILT = math.radians(9); S = 3
MODE = os.environ.get("MODE", "full"); PRINT = []; LINES = []; BOX = []
P = {
 "petrol": dict(chassis="1a1e20", drone="17393f", vco="2b3439", chaos="4a2f26", util="1e2c30", field="121618", metal="c98a63", cap="7d8b90", soft="20262a", ink="ece2d2", accent="e0a27a", light="ffb271"),
 "oxblood": dict(chassis="191416", drone="4c181f", vco="33222f", chaos="4a362b", util="2a2023", field="141012", metal="d8c29c", cap="8c7d78", soft="241d1f", ink="f0e3d4", accent="dcc096", light="ff9a78"),
 "glacier": dict(chassis="12161e", drone="1d2f50", vco="263a48", chaos="3a3354", util="1f2736", field="0e1218", metal="a9c4cc", cap="6d7c8c", soft="1c222d", ink="e2eaee", accent="93d4d2", light="86ebe4"),
 "moss": dict(chassis="1b1c19", drone="2b3b2a", vco="38352f", chaos="4e3a26", util="252722", field="151613", metal="c9a878", cap="8d8874", soft="25261f", ink="ebe4d1", accent="d4b582", light="ffdc8c"),
}[PAL]
def lin(h, k=1.0):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(k * (x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c)
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def rnd(key): return random.Random(zlib.crc32(str(key).encode()))

# ------------------------------------------------------------------ the print (ink) and what glows behind the glass
ink = Image.new("RGBA", (W * S, H * S), (*rgb(P["ink"]), 0)); lit = Image.new("RGB", (W * S, H * S), (0, 0, 0))
DI = ImageDraw.Draw(ink); DL = ImageDraw.Draw(lit); _f = {}
def font(name, size):
    k = (name, round(size * S * 4)); _f[k] = _f.get(k) or ImageFont.truetype(f"{FONTS}/{name}.ttf", size * S); return _f[k]
SEMI, COND, BOLD = "barlow-semi-condensed-600", "barlow-condensed-600", "barlow-semi-condensed-700"
FACES = [SEMI, COND, BOLD, "barlow-semi-condensed-500"]
def width(s, f, tr): return sum(f.getlength(c) for c in s) / S + tr * (len(s) - 1)
def text(d, s, x, y, size, col, name=SEMI, tr=0.4, room=None, anchor="m", rot=False):
    """caps, spaced; x: the middle (or left), y: the middle of the capitals"""
    s = s.replace("–", "-"); f = font(name, size); w = width(s, f, tr)
    live = d is not DI
    if room and w > room:
        name = COND; f = font(name, size); w = width(s, f, tr)
        if w > room: size *= max(0.82, room / w); f = font(name, size); w = width(s, f, tr)
    if not live:
        x0 = x - (w / 2 if anchor == "m" else w if anchor == "r" else 0); c = 1 if col[:3] == rgb(P["accent"]) else 0
        PRINT.append((s, FACES.index(name), x if rot else x0, y if rot else y + size * 0.35, size, tr, c, col[3], int(rot)))
        BOX.append((s, x - size * .36, y - w / 2, x + size * .36, y + w / 2) if rot else (s, x0, y - size * .35, x0 + w, y + size * .35))
        if MODE != "full": return w
    if rot:
        im = Image.new("L", (int(w * S) + 12, int(size * S * 1.4)), 0); dd = ImageDraw.Draw(im); cx = 6
        for c in s: dd.text((cx, im.height / 2 + size * 0.35 * S), c, font=f, fill=255, anchor="ls"); cx += f.getlength(c) + tr * S
        im = im.rotate(90, expand=True); d._image.paste(Image.new("RGBA", im.size, col), (round(x * S - im.width / 2), round(y * S - im.height / 2)), im); return w
    cx = x * S - (w * S / 2 if anchor == "m" else w * S if anchor == "r" else 0)
    for c in s: d.text((cx, y * S + size * 0.35 * S), c, font=f, fill=col, anchor="ls"); cx += f.getlength(c) + tr * S
    return w
I = (*rgb(P["ink"]), 255); I2 = (*rgb(P["ink"]), 185); A = (*rgb(P["accent"]), 240); LT = rgb(P["light"])
def line(x0, y0, x1, y1, col, w=0.7):
    LINES.append((x0, y0, x1, y1, w, 1 if col[:3] == rgb(P["accent"]) else 0, col[3]))
    if MODE == "full": DI.line([x0 * S, y0 * S, x1 * S, y1 * S], fill=col, width=max(1, round(w * S)))

parts = L["parts"]; knobs = [p for p in parts if p["t"] == "knob"]
def kr(p):
    d = p["k"][2]
    if p["choice"]: return min(d * 0.36, 12.5)
    return d * (0.36 if p["ticks"] else 0.42)
for p in knobs:                                                         # the scales
    if not p["ticks"]: continue
    x, y, w, h = p["k"]; c = (x + w / 2, y + h / 2); R = kr(p); n = 11
    for i in range(n):
        a = math.radians(-135 + 270 * i / (n - 1)); q = i in (0, 5, 10); r0 = R + 4.2; r1 = r0 + (4.2 if q else 2.6)
        line(c[0] + r0 * math.sin(a), c[1] - r0 * math.cos(a), c[0] + r1 * math.sin(a), c[1] - r1 * math.cos(a), I if q else I2, 0.9 if q else 0.7)
LOW = [p["b"] for p in knobs if p["lcd"]]
for l in L["legends"]:
    b = l["box"]; ly = b[1] + b[3] / 2 + (2.0 if any(q[0] <= l["x"] <= q[0] + q[2] and abs(q[1] + q[3] - 6 - b[1] - b[3] / 2) < 7 for q in LOW) else 0)
    text(DI, l["s"].upper(), l["x"], ly, 12.0, I, room=max(b[2] * 1.12 + 6, 26))
for t in L["texts"]:
    r = t["r"]; s = t["s"].upper()
    if s == "1  2  3  4  5":
        for i in range(5): text(DI, str(i + 1), 248 + i * 13 + (r[0] - 238), r[1] + 6.5, 9.6, I2, COND)
        continue
    if "ORBIT" in s and "THE" in s: s = "DRONES' ORBIT"
    if t["v"]: text(DI, s, r[0] + 8, r[1] + r[3] / 2, 9.6, A, BOLD, 0.9, rot=True); continue
    small = t["size"] < 9.3
    if s.startswith("DOWN"): text(DI, "DOWN / FM", r[0] + r[2] / 2, r[1] + 0.3, 9.8, I2, room=r[2]); continue
    text(DI, s, r[0] + r[2] / 2, r[1] + r[3] / 2, 10.8 if small else 12.0, I2 if "|" in s or "·" in s or "/ BP" in s else I, SEMI if not small else SEMI, room=r[2] + 2)
for q in L["dots"]: line(*q, (*rgb(P["ink"]), 38), 0.8)
for s in L["sections"]:
    r = s["r"]; w = text(DI, s["title"].replace("  ", " ").replace("|", "/").upper(), r[0] + 10, r[1] + 10.5, 11.6, A, BOLD, 1.25, anchor="l")
    mx, my = r[0] + 10 + w + 11, r[1] + 9.9                              # a small magnifier: a click shows the section large
    for k in range(16): line(mx + 3.1 * math.cos(k * math.pi / 8), my + 3.1 * math.sin(k * math.pi / 8), mx + 3.1 * math.cos((k + 1) * math.pi / 8), my + 3.1 * math.sin((k + 1) * math.pi / 8), (*rgb(P["accent"]), 190), 1.0)
    line(mx + 2.3, my + 2.3, mx + 4.7, my + 4.7, (*rgb(P["accent"]), 190), 1.3)
    line(r[0] + 10 + w + 22, r[1] + 10.5, r[0] + r[2] - (92 if "MIXER" in s["title"] else 10), r[1] + 10.5, (*rgb(P["accent"]), 60), 0.7)
for p in parts:
    if "FxLabel" in p["t"]: pass
fx = [("L SIZE", "R PRE-DELAY"), ("L DECAY", "R DECAY"), ("L MOTION", "R DAMP")]
for i, (a, b) in enumerate(fx if MODE == "full" else []):
    text(DI, a, 686 + 94 * i, 256.5, 10.4, I2); text(DI, b, 686 + 94 * i, 269.5, 10.4, I2)
text(DI, "SOLARIUM", 26, 30.5, 34, I, BOLD, 3.2, anchor="l"); w = width("SOLARIUM", font(BOLD, 34), 3.2)
text(DI, "23A", 26 + w + 14, 30.5, 34, A, "barlow-semi-condensed-500", 3.2, anchor="l")
text(DI, "DRONE  ·  AMBIENT", 430, 24, 11.5, I2, tr=1.2); text(DI, "MICROTONAL", 430, 38, 11.5, I2, tr=1.2)
for d, x in ((-1, 535), (1, 885)): pass
text(DI, "SAVE", 925, 51.5, 8.6, I2, tr=0.6)
text(DI, "MICROTONAL DRONE MACHINE   ·   NO. 23", 28, 979, 11.2, I2, tr=1.3, anchor="l")
PN = ["C3", "C#3", "D3", "D#3", "E3", "F3", "F#3", "G3", "G#3", "A3", "A#3", "B3"]; PH = [.62, .74, .88, .74, .64, .56, .56, .64, .74, .88, .74, .62]
plates = []; px, py, pw, ph = 24 + 46, 844 + 2, 864 - 92, 110 - 4 - 14; cw = pw / 12
for i in range(12):
    hh = ph * PH[i]; plates.append((px + cw * i + cw * .14, py + (ph - hh) / 2, cw * .72, hh)); MODE == "full" and text(DI, PN[i], px + cw * (i + .5), 947, 11.4, I2)
MODE == "full" and text(DI, "C3", 44, 931, 10.4, I2); text(DI, "EDIT", 923, 884.5, 10.0, I2); text(DI, "HOLD", 923, 928.5, 10.0, I2); text(DI, "NOTE", 997, 923.5, 10.4, I2)
tag = Image.open(TAG).convert("RGBA"); tw = 188; tag = tag.resize((tw * S, round(tw * S * tag.height / tag.width)), Image.LANCZOS)
MODE == "full" and ink.paste(Image.new("RGBA", tag.size, (*rgb(P["ink"]), 200)), (1344 * S, round(968 * S)), tag.split()[3].point(lambda v: int(v * .8)))
if os.environ.get("PRINT"):
    q = lambda t: json.dumps(t, ensure_ascii=False)
    with open(os.environ["PRINT"], "w") as o:
        o.write("/* made by tools/skin/skin.py (PRINT=...): the dark panels' print, every word and line at its place (panel units) */\n")
        o.write("static const DarkText DARK_TEXT[] = {\n" + "".join("    {%s, %d, %.2ff, %.2ff, %.2ff, %.2ff, %d, %d, %d},\n" % (q(a), *b) for a, *b in PRINT) + "};\n")
        o.write("static const DarkLine DARK_LINE[] = {\n" + "".join("    {%.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %d, %d},\n" % l for l in LINES) + "};\n")
q = random.Random(9)
for _ in range(620):
    x, y = q.uniform(0, W), q.uniform(0, H); u = q.uniform(.12, .42); DI.ellipse([(x - u) * S, (y - u) * S, (x + u) * S, (y + u) * S], fill=(205, 200, 190, q.randint(25, 85)))
for _ in range(16):
    x, y, a0 = q.uniform(0, W), q.uniform(0, H), q.uniform(0, 6.3); pts = []
    for k in range(9): pts.append((x * S, y * S)); x += 1.1 * math.cos(a0); y += 1.1 * math.sin(a0); a0 += q.uniform(-.35, .35)
    DI.line(pts, fill=(205, 200, 190, 46), width=1)
# worn a little: the ink thinner in soft patches
import numpy as np, cv2
a = np.asarray(ink).copy(); rs = np.random.RandomState(3)
n = cv2.resize(rs.rand(H // 3, W // 3).astype(np.float32), (W * S, H * S), interpolation=cv2.INTER_CUBIC); n2 = cv2.resize(rs.rand(H * S // 2, W * S // 2).astype(np.float32), (W * S, H * S), interpolation=cv2.INTER_LINEAR)
a[..., 3] = (a[..., 3] * np.clip(.80 + .16 * n + .10 * n2, 0, 1)).astype(np.uint8); ink = Image.fromarray(a)
# the displays
lcds = []
def lcd(x, y, w, h, s, size, align="m"):
    lcds.append((x, y, w, h)); t = "ink"
    if s and MODE == "full": text(DL, s, x + (w / 2 if align == "m" else 11), y + h / 2, size, LT, SEMI, 0.9, room=w - 8, anchor=align)
for p in knobs:
    if p["lcd"]:
        b = p["b"]; cy = b[1] + b[3] - (13 if p["legend"] else 0) - 7.5; lcd(b[0] + 3, cy - 7.6, b[2] - 6, 13.4, p["lcd"], 11.0)
lcd(560, 15, 300, 32, "02   DUSK CHOIR", 18.5, "l"); lcd(1000, 15, 520, 32, "", 14)
lcd(642, 124, 106, 27, "L2  CLOUD", 13.4); lcd(782, 124, 106, 27, "R3  HALL", 13.4); lcd(904, 936, 138, 20, "EDIT: TUNE A PLATE", 11.2)
bad = 0                                                                 # the print checked: no word on another, on a line, on a part or past its plate
bodies = [(p.get("id", ""), p["k"][0] + p["k"][2] / 2 - kr(p), p["k"][1] + p["k"][3] / 2 - kr(p), p["k"][0] + p["k"][2] / 2 + kr(p), p["k"][1] + p["k"][3] / 2 + kr(p)) for p in knobs] + [("lcd", x, y, x + w, y + h) for x, y, w, h in lcds] + [(p["id"], p["k"][0] - .5, p["k"][1] - .5, p["k"][0] + p["k"][2] + .5, p["k"][1] + p["k"][3] + .5) for p in parts if p["t"] == "switch"]
hit = lambda a, b, m=0: a[1] < b[3] + m and b[1] < a[3] + m and a[2] < b[4] + m and b[2] < a[4] + m
for i, a in enumerate(BOX):
    for b in BOX[i + 1:]:
        if hit(a, b, .3): print("PRINT words touch:", a, b); bad += 1
    for b in bodies:
        if hit(a, b): print("PRINT over a part:", a, b); bad += 1
    for l in LINES:
        if l[6] >= 38 and l[4] >= .7 and abs(l[1] - l[3]) + abs(l[0] - l[2]) > 12 and hit(a, ("", min(l[0], l[2]), min(l[1], l[3]), max(l[0], l[2]), max(l[1], l[3]))): print("PRINT over a line:", a, l); bad += 1
    if a[2] > 62 and a[4] < 960 and not any(t["r"][0] + 2.5 <= a[1] and a[3] <= t["r"][0] + t["r"][2] - 2.5 and t["r"][1] + 2 <= a[2] and a[4] <= t["r"][1] + t["r"][3] - 2 for t in L["sections"]): print("PRINT past its plate:", a); bad += 1
print("PRINT", len(BOX), "words,", bad, "problems")
if MODE == "print": sys.exit(1 if bad else 0)
g = lit.filter(ImageFilter.GaussianBlur(2.2 * S)); g2 = lit.filter(ImageFilter.GaussianBlur(0.8 * S))
la = np.asarray(lit).astype(np.float32) + 0.35 * np.asarray(g2) + 0.55 * np.asarray(g); la *= (255 / np.maximum(la.max(axis=2, keepdims=True), 255)); lit = Image.fromarray(la.astype(np.uint8))
tmp = f"/tmp/skin/tex_{PAL}"; os.makedirs("/tmp/skin", exist_ok=True); ink.save(tmp + "_ink.png", compress_level=1); lit.save(tmp + "_lit.png", compress_level=1)

# ------------------------------------------------------------------ the scene
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.render.engine = "CYCLES"; sc.cycles.device = "CPU"; sc.cycles.samples = SAMPLES
sc.cycles.use_denoising = True; sc.cycles.denoiser = "OPENIMAGEDENOISE"; sc.cycles.max_bounces = 5; sc.cycles.diffuse_bounces = 2; sc.cycles.glossy_bounces = 3; sc.cycles.use_adaptive_sampling = True; sc.cycles.adaptive_threshold = 0.02
sc.cycles.caustics_reflective = sc.cycles.caustics_refractive = False; sc.view_settings.view_transform = "Standard"; sc.render.image_settings.file_format = "PNG"
wd = bpy.data.worlds.new("w"); sc.world = wd; wd.use_nodes = True; nt = wd.node_tree; bg = nt.nodes["Background"]   # a dim studio: lighter above and behind, dark at the floor
tc = nt.nodes.new("ShaderNodeTexCoord"); sx = nt.nodes.new("ShaderNodeSeparateXYZ"); rp = nt.nodes.new("ShaderNodeValToRGB"); nt.links.new(tc.outputs["Generated"], sx.inputs[0])
mr = nt.nodes.new("ShaderNodeMapRange"); mr.inputs[1].default_value = -1; mr.inputs[2].default_value = 1; nt.links.new(sx.outputs[1], mr.inputs[0]); nt.links.new(mr.outputs[0], rp.inputs[0])
rp.color_ramp.elements[0].color = (.05, .055, .065, 1); rp.color_ramp.elements[1].color = (.62, .66, .72, 1); nt.links.new(rp.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = 0.55
def area(loc, tgt, sx, sy, power, col):
    l = bpy.data.lights.new("a", "AREA"); l.shape = "RECTANGLE"; l.size = sx; l.size_y = sy; l.energy = power; l.color = col
    o = bpy.data.objects.new("a", l); sc.collection.objects.link(o); o.location = loc; o.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    if os.environ.get("SOFTGLASS"): o.visible_glossy = False                 # (no hard-edged lamp in a long display)
area((-250, 700, 1250), (640, -420, 0), 700, 460, 2.5e7, (1, .975, .94))        # the lamp, upper left
area((1900, 300, 900), (900, -600, 0), 260, 900, 3.0e6, (.86, .93, 1))           # a cool strip far right: a second, thin glint
area((560, 1050, 2100), (780, -500, 0), 1900, 150, 4.5e6, (1, .985, .96))          # a long strip nearly overhead: the band of light in metal and glass
cam = bpy.data.cameras.new("c"); cam.type = "ORTHO"; cam.clip_end = 6000; cam.sensor_fit = "HORIZONTAL"
cx, cy, cwid, chei = [float(v) for v in CROP.split(",")] if CROP else (0, 0, W, H)
cam.ortho_scale = cwid; co = bpy.data.objects.new("c", cam); sc.collection.objects.link(co); sc.camera = co; co.rotation_euler = (TILT, 0, 0)
co.location = Vector((cx + cwid / 2, -(cy + chei / 2), 0)) + Vector((0, -math.sin(TILT), math.cos(TILT))) * 2500
sc.render.resolution_x = round(cwid * PPU); sc.render.resolution_y = round(chei * PPU * math.cos(TILT))

def principled(name, col, rough, metal=0.0, spec=0.5, coat=0.0, aniso=0.0, emit=None, power=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True; p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*col, 1); p.inputs["Roughness"].default_value = rough; p.inputs["Metallic"].default_value = metal; p.inputs["Specular IOR Level"].default_value = spec
    p.inputs["Coat Weight"].default_value = coat; p.inputs["Coat Roughness"].default_value = 0.06; p.inputs["Anisotropic"].default_value = aniso
    if emit: p.inputs["Emission Color"].default_value = (*emit, 1); p.inputs["Emission Strength"].default_value = power
    return m
def node(m, t, **k):
    n = m.node_tree.nodes.new("ShaderNode" + t)
    for a, v in k.items():
        if a.startswith("i_"): n.inputs[a[2:].replace("_", " ")].default_value = v
        else: setattr(n, a, v)
    return n
def link(m, a, b): m.node_tree.links.new(a, b)
def bump(m, scale, strength, dist, detail=4, coord="pos", rvar=0.0):
    p = m.node_tree.nodes["Principled BSDF"]; src = node(m, "NewGeometry").outputs["Position"] if coord == "pos" else node(m, "TexCoord").outputs["Object"]
    n = node(m, "TexNoise", i_Scale=scale, i_Detail=detail); link(m, src, n.inputs["Vector"]); b = node(m, "Bump", i_Strength=strength, i_Distance=dist)
    link(m, n.outputs[0], b.inputs["Height"]); link(m, b.outputs[0], p.inputs["Normal"])
    if rvar:
        r0 = p.inputs["Roughness"].default_value; n2 = node(m, "TexNoise", i_Scale=0.012, i_Detail=7); link(m, src, n2.inputs["Vector"]); r = node(m, "MapRange")
        r.inputs[1].default_value = .35; r.inputs[2].default_value = .65; r.inputs[3].default_value = r0 - rvar; r.inputs[4].default_value = r0 + rvar; link(m, n2.outputs[0], r.inputs[0]); link(m, r.outputs[0], p.inputs["Roughness"])
imgs = {k: bpy.data.images.load(f"{tmp}_{k}.png") for k in ("ink", "lit")}
def pagetex(m, which):
    g = node(m, "NewGeometry"); mp = node(m, "Mapping"); mp.inputs["Scale"].default_value = (1 / W, 1 / H, 1); mp.inputs["Location"].default_value = (0, 1, 0)
    link(m, g.outputs["Position"], mp.inputs[0]); t = node(m, "TexImage"); t.image = imgs[which]; t.interpolation = "Cubic"; t.extension = "CLIP"; link(m, mp.outputs[0], t.inputs[0]); return t
def coated(name, col):
    """fine textured powder coat, the print on it (a touch glossier than the coat, as ink is)"""
    m = principled(name, col, 0.46, 0.0, 0.26); bump(m, 0.62, 0.34, 0.55, 3, rvar=0.06); p = m.node_tree.nodes["Principled BSDF"]
    g = node(m, "NewGeometry"); n = node(m, "TexNoise", i_Scale=0.006, i_Detail=5); link(m, g.outputs["Position"], n.inputs["Vector"])
    hv = node(m, "HueSaturation"); hv.inputs["Color"].default_value = (*col, 1); r = node(m, "MapRange"); r.inputs[1].default_value = .3; r.inputs[2].default_value = .7; r.inputs[3].default_value = .86; r.inputs[4].default_value = 1.14
    link(m, n.outputs[0], r.inputs[0]); link(m, r.outputs[0], hv.inputs["Value"])
    t = pagetex(m, "ink"); mx = node(m, "Mix", data_type="RGBA"); link(m, t.outputs["Alpha"], mx.inputs[0]); link(m, hv.outputs[0], mx.inputs[6]); link(m, t.outputs["Color"], mx.inputs[7]); link(m, mx.outputs[2], p.inputs["Base Color"]); return m
def spun(name, col, rough=0.27):
    """a cap faced on the lathe: the light fans out over it"""
    m = principled(name, col, rough, 1.0, aniso=0.78); p = m.node_tree.nodes["Principled BSDF"]; g = node(m, "Tangent", direction_type="RADIAL", axis="Z"); link(m, g.outputs[0], p.inputs["Tangent"])
    t = node(m, "TexCoord"); sp = node(m, "SeparateXYZ"); link(m, t.outputs["Object"], sp.inputs[0]); q = node(m, "VectorMath", operation="LENGTH"); link(m, t.outputs["Object"], q.inputs[0])
    n = node(m, "TexNoise", noise_dimensions="1D", i_Scale=3.2, i_Detail=3); link(m, q.outputs["Value"], n.inputs["W"]); b = node(m, "Bump", i_Strength=0.10, i_Distance=0.12); link(m, n.outputs[0], b.inputs["Height"]); link(m, b.outputs[0], p.inputs["Normal"]); return m
def brushed(name, col, rough=0.33):
    m = principled(name, col, rough, 1.0); p = m.node_tree.nodes["Principled BSDF"]; g = node(m, "NewGeometry"); mp = node(m, "Mapping"); mp.inputs["Scale"].default_value = (2.4, 0.02, 0.2); link(m, g.outputs["Position"], mp.inputs[0])
    n = node(m, "TexNoise", i_Scale=1.0, i_Detail=5); link(m, mp.outputs[0], n.inputs["Vector"]); b = node(m, "Bump", i_Strength=0.16, i_Distance=0.2); link(m, n.outputs[0], b.inputs["Height"]); link(m, b.outputs[0], p.inputs["Normal"])
    r = node(m, "MapRange"); r.inputs[3].default_value = rough - .08; r.inputs[4].default_value = rough + .12; link(m, n.outputs[0], r.inputs[0]); link(m, r.outputs[0], p.inputs["Roughness"]); return m

M = {k: coated(k, lin(P[k])) for k in ("drone", "vco", "chaos", "util", "field")}
M["chassis"] = coated("chassis", lin(P["chassis"]))
M["metal"] = spun("metal", lin(P["metal"])); M["cap"] = spun("cap", lin(P["cap"], .72), .30); M["bar"] = brushed("bar", lin(P["metal"], .34), .38)
M["edge"] = principled("edge", (.62, .62, .63), .18, 1.0); M["edgem"] = principled("edgem", tuple(min(1, 1.25 * c) for c in lin(P["metal"])), .16, 1.0)
M["skirt"] = principled("skirt", lin(P["soft"], .62), .38, 0, .45); bump(M["skirt"], 1.6, .12, .2, 3, "obj")
M["rubber"] = principled("rubber", lin(P["soft"], .95), .56, 0, .38); bump(M["rubber"], 2.2, .25, .2, 4, "obj")
M["gloss"] = principled("gloss", (.004, .004, .0045), .2, 0, .3, coat=.2); M["steel"] = principled("steel", (.66, .67, .69), .20, 1.0); bump(M["steel"], 2.5, .05, .1, 3, "obj")
M["lever"] = principled("lever", (.74, .74, .75), .34, .55, .5)
M["dark"] = principled("dark", (.004, .004, .004), .7); M["mark"] = principled("mark", lin(P["ink"]), .45); M["markd"] = principled("markd", (.012, .012, .013), .4); M["marka"] = principled("marka", lin(P["accent"]), .4)
M["glass"] = principled("glass", (.003, .003, .0035), .40, 0, .22); t = pagetex(M["glass"], "lit"); link(M["glass"], t.outputs["Color"], M["glass"].node_tree.nodes["Principled BSDF"].inputs["Emission Color"]); M["glass"].node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = 0.95
LC = lin(P["light"]); M["led"] = principled("led", tuple(.4 * c for c in LC), .15, 0, .5, emit=tuple(.10 + .90 * c for c in LC), power=0.95); M["ledr"] = principled("ledr", LC, .2, emit=LC, power=1.1); M["led0"] = principled("led0", tuple(.05 + .10 * c for c in LC), .12, 0, .6, coat=.5)
M["pad"] = coated("pad", lin(P["soft"], 1.25))

def obj(me, x=0, y=0, z=0, rot=0):
    o = bpy.data.objects.new(me.name, me); sc.collection.objects.link(o); o.location = (x, -y, z); o.rotation_euler[2] = -rot; return o
def smooth(me, ang=28):
    for p in me.polygons: p.use_smooth = True
    try: me.set_sharp_from_angle(angle=math.radians(ang))
    except Exception: pass
_m = {}
def lathe(key, prof, mats, seg=96, flute=None):
    """prof: [(r, z, material index up to the next ring)]; flute(ring, angle) -> radius factor"""
    if key in _m: return _m[key]
    v, f, mi = [], [], []
    for k, (r, z, _) in enumerate(prof):
        for i in range(seg):
            a = 2 * math.pi * i / seg; q = r * (flute(k, a) if flute else 1); v.append((q * math.cos(a), q * math.sin(a), z))
    for k in range(len(prof) - 1):
        for i in range(seg): j = (i + 1) % seg; f.append((k * seg + i, k * seg + j, (k + 1) * seg + j, (k + 1) * seg + i)); mi.append(prof[k][2])
    me = bpy.data.meshes.new(str(key)); me.from_pydata(v, [], f)
    for m in mats: me.materials.append(M[m])
    for i, p in enumerate(me.polygons): p.material_index = mi[i]
    smooth(me); _m[key] = me; return me
def rbox(w, h, d, r, bev, mat, seg=6):
    """a plate with round corners and a round upper edge; its top at z = d"""
    key = ("b", round(w, 2), round(h, 2), d, r, bev, mat)
    if key in _m: return _m[key]
    def ring(ins, z):
        rr = max(.05, r - ins); hw, hh = w / 2 - ins, h / 2 - ins; o = []
        for cx, cy, a0 in ((hw - rr, hh - rr, 0), (-hw + rr, hh - rr, 90), (-hw + rr, -hh + rr, 180), (hw - rr, -hh + rr, 270)):
            for i in range(seg + 1): a = math.radians(a0 + 90 * i / seg); o.append((cx + rr * math.cos(a), cy + rr * math.sin(a), z))
        return o
    rings = [ring(0, 0), ring(0, d - bev)] + [ring(bev * (1 - math.cos(t)), d - bev + bev * math.sin(t)) for t in (math.pi / 8, math.pi / 4, 3 * math.pi / 8, math.pi / 2)]
    n = len(rings[0]); v = [p for q in rings for p in q]; f = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(rings) - 1) for i in range(n)] + [tuple(range((len(rings) - 1) * n, len(rings) * n))]
    me = bpy.data.meshes.new("b"); me.from_pydata(v, [], f); me.materials.append(M[mat]); smooth(me, 40); _m[key] = me; return me
def plate(x, y, w, h, d, r, bev, mat, z=0.0): return obj(rbox(w, h, d, r, bev, mat), x + w / 2, y + h / 2, z)
Z = 2.4                                                                   # the plates' face
up = lambda z: z * math.tan(TILT) * 0.75                                    # (half the lean of a tall part, so that its cap and its foot share the error)

# the chassis with its rim, the plates on it with a dark seam between
plate(-30, -30, W + 60, H + 60, 0.4, 2, .2, "chassis", -0.4)
KIND = lambda t: "field" if t.startswith("TOUCH") else "chaos" if "CHAOS" in t else "drone" if t.startswith("DRONE") else "vco" if t.startswith(("VCO", "FILTER", "VOICE")) else "util"
for s in L["sections"]:
    x, y, w, h = s["r"]; plate(x - 2.2, y - 2.2, w + 4.4, h + 4.4, .25, 6, .1, "dark"); plate(x, y, w, h, Z, 4.5, .9, KIND(s["title"]))
for l in lcds:
    x, y, w, h = l; plate(x - 1.8, y - 1.8, w + 3.6, h + 3.6, Z + .8, 2.6, .5, "gloss"); plate(x, y, w, h, .35, 1.6, .15, "glass", Z + .6)

FULL, BG = MODE == "full", MODE == "bg"
def shadow_only(o): o.visible_camera = o.visible_glossy = False
def screw(x, y, r=5.2):
    obj(lathe(("s", r), [(r * 1.25, .1, 1), (r * 1.2, .3, 1), (r, .3, 0), (r, 1.9, 0), (r * .86, 2.5, 0), (r * .52, 2.6, 1), (r * .5, 1.0, 1), (.001, .9, 1)], ["steel", "dark"], 48), x, y)
for q in L["screws"]:
    if not (q[0] == 780 and q[1] < 50): screw(q[0] + (3 if q[0] < 50 else -3 if q[0] > 1500 else 0), q[1] + (3 if q[1] < 50 else -3))

def knob(x, y, R, v, kind, key):
    a = math.radians(-135 + 270 * v); R0 = rnd(key); j = R0.uniform(-.02, .02)
    if kind in ("hero", "std"):
        Hh = 15 if kind == "hero" else 12.5; n = 40 if kind == "hero" else 28; y += up(Hh) ; seg = n * 8; rc = R * (.80 if kind == "hero" else .77)
        fl = lambda k, t: 1 - (.030 * (0.5 + 0.5 * math.cos(n * t)) ** 2 if 1 <= k <= 3 else 0)
        me = lathe((kind, round(R, 1)), [(R * 1.02, 0, 0), (R * 1.0, .9, 0), (R * .965, Hh - 2.6, 0), (R * .945, Hh - 1.5, 0), (R * .90, Hh - .8, 0), (rc + .55, Hh - .6, 1), (rc + .45, Hh + .35, 1), (rc - .1, Hh + .75, 2), (rc * .5, Hh + .62, 2), (.001, Hh + .58, 2)], ["skirt", "edgem" if kind == "hero" else "edge", "metal" if kind == "hero" else "cap"], seg, fl)
        o = obj(me, x, y, Z, a + j); BG and shadow_only(o); top = Hh + .62; ln, wd_, r1 = R * .42, 1.9 if kind == "hero" else 1.5, rc - 2.0
        mk = "markd" if kind == "hero" else "mark"
    else:
        Hh = 10; y += up(Hh); n = 18
        fl = lambda k, t: 1 - (.045 * (0.5 + 0.5 * math.cos(n * t)) ** 2 if 1 <= k <= 3 else 0)
        me = lathe(("soft", round(R, 1)), [(R * 1.03, 0, 0), (R, .8, 0), (R * .93, Hh - 2.2, 0), (R * .90, Hh - 1.1, 0), (R * .82, Hh - .35, 0), (R * .66, Hh, 0), (R * .3, Hh - .25, 0), (.001, Hh - .3, 0)], ["rubber"], n * 8, fl)
        o = obj(me, x, y, Z, a + j); BG and shadow_only(o); top = Hh - .05; ln, wd_, r1, mk = R * .55, 1.35, R * .86, "mark"
    if FULL: b = obj(rbox(wd_, ln, .22, .3, .08, mk), x + math.sin(a) * (r1 - ln / 2), y - math.cos(a) * (r1 - ln / 2), Z + top - .02, a)
def bar(x, y, R, v, key):
    """a selector: a slim wing on a round foot"""
    a = math.radians(-135 + 270 * v); y += up(9)
    if BG: shadow_only(obj(lathe(("bs", round(R, 1)), [(R * .92, 0, 0), (R * .8, 6, 0), (.001, 7, 0)], ["rubber"], 48), x, y, Z)); return
    obj(lathe(("foot", round(R, 1)), [(R * 1.0, 0, 0), (R * .98, 3.2, 0), (R * .9, 4.0, 0), (.001, 4.0, 0)], ["rubber"], 64), x, y, Z)
    obj(rbox(R * .62, R * 2.05, 9.5, R * .26, 1.1, "rubber"), x, y, Z, a)
    r1 = R * .92; ln = R * .75; obj(rbox(1.4, ln, .2, .3, .08, "marka"), x + math.sin(a) * (r1 - ln / 2), y - math.cos(a) * (r1 - ln / 2), Z + 9.42, a)
for p in knobs:
    x, y, w, h = p["k"]; c = (x + w / 2, y + h / 2); R = kr(p)
    if p["choice"]: bar(*c, R, p["v"], p["id"])
    else: knob(*c, R, p["v"], "hero" if w >= 58 or p["style"] == 4 else "std" if w >= 37 else "std" if "tune" in p["id"] else "soft", p["id"])

def tube(p0, p1, prof, mats, key):
    a, b = Vector(p0), Vector(p1); n = (b - a); o = bpy.data.objects.new("t", lathe(key, prof, mats, 48)); sc.collection.objects.link(o); o.rotation_mode = "QUATERNION"; o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(n.normalized()); o.location = a
def toggle(x, y, on, key):
    q = rnd(key).uniform(0, 1); o = obj(lathe("washer", [(8.6, 0, 0), (8.5, .7, 0), (8.2, .9, 0), (5, .9, 0)], ["steel"], 72), x, y, Z)
    obj(lathe("nut", [(7.0, .8, 0), (7.0, 3.2, 0), (6.4, 3.9, 0), (4.6, 4.0, 0)], ["steel"], 6), x, y, Z, q)
    obj(lathe("bush", [(4.5, 3, 0), (4.5, 6.2, 0), (4.1, 6.6, 0), (3.2, 6.6, 1), (3.0, 4.6, 1), (.001, 4.4, 1)], ["steel", "dark"], 48), x, y, Z)
    d = 1 if on else -1; t = math.radians(36); ln = 19.5; f = Vector((x, -y, Z + 3.5)); e = f + Vector((0, d * math.sin(t), math.cos(t))) * ln
    tube(f, e, [(1.5, 0, 0), (1.75, 8, 0), (2.8, 16.5, 0)] + [(3.05 * math.cos(u * math.pi / 16), 17.2 + 3.05 * math.sin(u * math.pi / 16), 0) for u in range(0, 8)] + [(.001, 20.25, 0)], ["lever"], "lever")
def led(x, y, r, on):
    obj(lathe(("bz", r), [(r + 1.3, 0, 0), (r + 1.2, .7, 0), (r + .5, 1.0, 0), (r + .1, .8, 1), (r, .1, 1), (.001, .1, 1)], ["skirt", "dark"], 40), x, y, Z)
    obj(lathe(("lens", r, on), [(r, .1, 0)] + [(r * math.cos(u * math.pi / 16), .6 + r * .62 * math.sin(u * math.pi / 16), 0) for u in range(0, 8)] + [(.001, .6 + r * .62, 0)], ["led" if on else "led0"], 40), x, y, Z)
def button(x, y, r, on):
    """a round key in a dark collar; on: a lit ring round it"""
    obj(lathe(("bc", r), [(r + 2.2, 0, 0), (r + 2.0, .8, 0), (r + .9, .9, 0), (r + .5, .3, 0)], ["gloss"], 64), x, y, Z)
    if on is not None: obj(lathe(("br", r, on), [(r + .95, .55, 0), (r + .05, .6, 0)], ["ledr" if on else "dark"], 64), x, y, Z)
    obj(lathe(("bb", r), [(r, 0, 0), (r, 3.0, 0), (r * .95, 3.7, 0), (r * .82, 3.95, 0), (r * .4, 3.7, 0), (.001, 3.6, 0)], ["pad"], 64), x, y, Z)
def orbit(x, y, r):
    obj(lathe(("orb", r), [(r + 1.6, 0, 0), (r + 1.5, 1.4, 0), (r + .6, 1.9, 0), (r - .3, 1.2, 1), (r - 1.2, .9, 1), (.001, .9, 1)], ["skirt", "gloss"], 128), x, y, Z)
    for k in range(5 if FULL else 0): a = math.radians(-35 + 72 * k); led(x + r * .62 * math.sin(a), y - r * .62 * math.cos(a), max(1.5, r * .062), True)
for p in parts:
    b = p["b"]; c = (b[0] + b[2] / 2, b[1] + b[3] / 2)
    if p["t"] == "switch":
        k = p["k"]; kc = (k[0] + k[2] / 2, k[1] + k[3] / 2)
        if p["style"] == 0: FULL and toggle(*kc, p["on"], p["id"])
        elif p["style"] == 3: plate(k[0] - 1.5, k[1] - .5, k[2] + 3, k[3] + 1, Z + .6, 4, .3, "dark"); plate(k[0], k[1] + 1, k[2], k[3] - 2, 4.6, 3.5, 1.3, "pad", Z); plate(k[0] + k[2] / 2 - 9, k[1] + 5.5, 18, 2, .3, .9, .1, "led0", Z + 4.5)
        else: button(*kc, 8.4, FULL and p["on"] and "on3" not in p["id"])
    elif p["t"] == "lamp":
        if p["kind"] == 2: orbit(*c, b[2] / 2 - 3)
        else: r = 3.0 if b[2] < 14 else 3.6; led(*c, r, FULL and p["v"] > .5 and not (b[2] < 14 and 268 <= (b[0] - 0) % 308 < 270) or "" == "x")
    elif p["t"] == "fader":
        x = c[0]; y0, y1 = b[1] + 4, b[1] + b[3] - 4; plate(x - 1.7, y0, 3.4, y1 - y0, Z + .12, 1.6, .05, "dark"); yy = y1 - 7 - p["v"] * (y1 - y0 - 14)
        if BG: continue
        plate(x - 9.5, yy - 5.5 + 1.5, 19, 11, 7.5, 1.6, 1.5, "rubber", Z + .6); plate(x - 9.0, yy - .8 + 1.5, 18, 1.6, .25, .4, .08, "marka", Z + 8.0)
# joystick
x, y, w, h = [p for p in parts if "XYPad" in p["t"]][0]["b"]; c = (x + w / 2, y + h / 2); plate(x + 2, y + 2, w - 4, h - 4, Z + .3, 6, .2, "gloss"); plate(x + 5, y + 5, w - 10, h - 10, Z + .5, 5, .3, "field")
if FULL: obj(lathe("boot", [(33, 0, 0), (32, 1.6, 0), (27, 2.2, 0), (24, 4.4, 0), (20, 4.6, 0), (17.5, 7.2, 0), (14, 7.4, 0), (11.5, 10.5, 0), (5, 11, 0)], ["rubber"], 96), *c, Z)
if FULL: obj(lathe("stick", [(4, 9, 0), (4, 16, 0), (6, 17, 1), (13, 19, 1), (15.2, 22, 1), (15.2, 24.5, 1), (14.2, 26.6, 2), (11, 26.2, 3), (6, 24.9, 3), (.001, 24.4, 3)], ["steel", "skirt", "edgem", "metal"], 96), c[0], c[1] + up(26), Z)
for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
    me = bpy.data.meshes.new("tri"); s = 4.2; me.from_pydata([(dx * s, -dy * s, 0), (dy * s - dx * s * .5, dx * s + dy * s * .5, 0), (-dy * s - dx * s * .5, -dx * s + dy * s * .5, 0)], [], [(0, 1, 2)]); me.materials.append(M["marka"]); obj(me, c[0] + dx * (w / 2 - 14), c[1] + dy * (h / 2 - 13), Z + .56)
# touch plates, their buttons; the edit knob
for i, (x, y, w, h) in enumerate(plates):
    plate(x - 1.6, y - 1.6, w + 3.2, h + 3.2, Z + .5, 3.4, .2, "dark"); plate(x, y, w, h, 2.6, 2.4, .8, "bar", Z)
    if i == 2: pass
button(44, 907, 9, None); button(868, 907, 9, None); button(923, 863, 10.5, FULL); button(923, 907, 10.5, False); knob(997, 884, 21.6, .5, "hero", "note")
def tri(x, y, d, vert, z):
    me = bpy.data.meshes.new("t"); s = 3.6; me.from_pydata([(0, s * d, 0), (-s, -s * .7 * d, 0), (s, -s * .7 * d, 0)] if vert else [(s * d, 0, 0), (-s * .7 * d, s, 0), (-s * .7 * d, -s, 0)], [], [(0, 1, 2)]); me.materials.append(M["mark"]); obj(me, x, y, z)
button(535, 31, 9.5, None); button(885, 31, 9.5, None); button(925, 31, 9.5, None); tri(535, 31, -1, False, Z + 3.85); tri(885, 31, 1, False, Z + 3.85); tri(44, 907, -1, True, Z + 3.85); tri(868, 907, 1, True, Z + 3.85)
# the effect cartridges: a dark shell with a metal label
for x in (642, 782):
    plate(x, 90, 136, 30, Z + .7, 3, .4, "gloss"); plate(x + 4, 94, 128, 22, 3.2, 2, .8, "rubber", Z + .5); plate(x + 34, 98, 72, 14, .5, 1.2, .2, "bar", Z + 3.6)
    for k in range(5): plate(x + 9 + 4 * k, 98, 1.6, 14, .3, .4, .1, "dark", Z + 3.6)
if MODE == "parts": exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "parts.py")).read()); sys.exit(0)
sc.render.filepath = OUT; bpy.ops.render.render(write_still=True)
im = Image.open(OUT).convert("RGB"); im = im.resize((round(cwid * PPU), round(chei * PPU)), Image.LANCZOS); im.save(OUT, compress_level=3)
