# run by skin.py (MODE=parts): the moving parts, one by one, over a plate that only takes their shadow where wanted; packed into one sheet
for o in list(sc.collection.objects):
    if o.type == "MESH": bpy.data.objects.remove(o, do_unlink=True)
sc.render.film_transparent = True; sc.render.image_settings.color_mode = "RGBA"
CX, CY = 500, 330                                                       # where on the panel they stand: a middling light
cam.sensor_fit = "HORIZONTAL"; cells = []
def shoot(name, w, h, ppu, cx=CX, cy=CY, fade=0.0):
    """w x h units round (cx, cy); fade: the shadow's last breath let go before the picture's edge"""
    cam.ortho_scale = w; co.location = Vector((cx, -cy, 0)) + Vector((0, -math.sin(TILT), math.cos(TILT))) * 2500
    sc.render.resolution_x = round(w * ppu); sc.render.resolution_y = round(h * ppu * math.cos(TILT)); f = "/tmp/skin/part.png"; sc.render.filepath = f; bpy.ops.render.render(write_still=True)
    a = np.asarray(Image.open(f).convert("RGBA").resize((round(w * ppu), round(h * ppu)), Image.LANCZOS)).astype(np.float32); H_, W_ = a.shape[:2]
    if fade:
        ex = np.clip(np.minimum(np.arange(W_) + .5, W_ - .5 - np.arange(W_)) / (fade * W_), 0, 1); ey = np.clip(np.minimum(np.arange(H_) + .5, H_ - .5 - np.arange(H_)) / (fade * H_), 0, 1)
        e = ex[None, :] * ey[:, None]; e = e * e * (3 - 2 * e); al = a[..., 3] / 255; a[..., 3] = np.where(al < .97, np.clip((al - .02) / .98, 0, 1) * e, al) * 255
    cells.append((name, w, h, ppu, Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8))))
def clear():
    for o in list(sc.collection.objects):
        if o.type == "MESH": bpy.data.objects.remove(o, do_unlink=True)
def catcher():
    o = plate(CX - 300, CY - 300, 600, 600, Z, 1, .1, "util"); o.is_shadow_catcher = True
BG = False; FULL = False
TURN = 6                                                                # a fluted knob: one flute's turn in six steps (the light stands still)
for kind, R, n, ppu in (("hero", 26, 40, 5), ("std", 16, 28, 6), ("soft", 13, 18, 6)):
    for k in range(TURN):
        clear(); knob(CX, CY, R, 0.5 + (360 / n) * k / TURN / 270, kind, "fixed"); shoot(f"{kind}{k}", 2.3 * R, 2.3 * R, ppu)
BARS = 54; FULLWAS = FULL
for k in range(BARS): clear(); bar(CX, CY, 12.5, k / (BARS - 1), "b"); shoot(f"bar{k}", 32, 32, 5)
for on in (0, 1): clear(); catcher(); toggle(CX, CY, on, "t"); shoot(f"lever{on}", 40, 52, 6, fade=.12)
clear(); led(CX, CY, 3.6, True); shoot("led", 12, 12, 12)
clear(); button(CX, CY, 8.4, True); shoot("ring", 24, 24, 8)
clear(); catcher(); plate(CX - 9.5, CY - 4.0, 19, 11, 7.5, 1.6, 1.5, "rubber", Z + .6); plate(CX - 9.0, CY + .7, 18, 1.6, .25, .4, .08, "marka", Z + 8.0); shoot("cap", 30, 26, 7, fade=.14)
clear(); catcher(); obj(lathe("boot", [(33, 0, 0), (32, 1.6, 0), (27, 2.2, 0), (24, 4.4, 0), (20, 4.6, 0), (17.5, 7.2, 0), (14, 7.4, 0), (11.5, 10.5, 0), (5, 11, 0), (.001, 11, 0)], ["rubber"], 96), CX, CY, Z); shoot("boot", 84, 84, 4, fade=.1)
clear(); obj(lathe("stick", [(6, 17, 1), (13, 19, 1), (15.2, 22, 1), (15.2, 24.5, 1), (14.2, 26.6, 2), (11, 26.2, 3), (6, 24.9, 3), (.001, 24.4, 3)], ["steel", "skirt", "edgem", "metal"], 96), CX, CY + 26 * math.tan(TILT), Z); shoot("ball", 36, 36, 6)
WS = 2048; x = y = rowh = 0; put = []                                   # packed in rows, a clear pixel between
for name, w, h, ppu, im in cells:
    if x + im.width + 2 > WS: x = 0; y += rowh + 2; rowh = 0
    put.append((name, w, h, x, y, im)); x += im.width + 2; rowh = max(rowh, im.height)
sheet = Image.new("RGBA", (WS, y + rowh), (0, 0, 0, 0))
for name, w, h, x, y, im in put: sheet.paste(im, (x, y))
sheet.save(OUT, optimize=False, compress_level=9)
if os.environ.get("PARTS_INC"):
    with open(os.environ["PARTS_INC"], "w") as o:
        o.write("/* made by tools/skin/parts.py: where each part stands in the sheet (pixels), and its size (panel units) */\nstatic const DarkCell DARK_CELL[] = {\n" + "".join('    {"%s", %d, %d, %d, %d, %.1ff, %.1ff},\n' % (n, x, y, im.width, im.height, w, h) for n, w, h, x, y, im in put) + "};\n")
