/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
#include "Dark.h"
#include "BinaryData.h"

namespace s23
{
using namespace juce;
namespace
{
struct DarkText { const char *s; int face; float x, y, size, track; int accent, alpha, up; };
struct DarkLine { float x0, y0, x1, y1, w; int accent, alpha; };
struct DarkCell { const char *name; int x, y, pw, ph; float w, h; };
#include "DarkPrint.inc"
#include "DarkParts.inc"

struct Pal { const char *file; Colour ink, accent, light; };
const Pal PAL[] = {{"petrol", Colour(0xffece2d2), Colour(0xffe0a27a), Colour(0xffffb271)},
                   {"oxblood", Colour(0xfff0e3d4), Colour(0xffdcc096), Colour(0xffff9a78)},
                   {"glacier", Colour(0xffe2eaee), Colour(0xff93d4d2), Colour(0xff86ebe4)},
                   {"moss", Colour(0xffebe4d1), Colour(0xffd4b582), Colour(0xffffdc8c)}};
int shown() { return jlimit(0, 3, finish() - (int)F_PETROL); }

/* a picture and its halves, quarters ..: always drawn from the one nearest above the size on the screen, so nothing
 * flickers or frays when it is shown small */
struct Mips {
    std::vector<Image> m;
    void make(const Image &full)
    {
        m.clear();
        m.push_back(full);
        while (m.back().getWidth() > 24 && m.back().getHeight() > 24 && m.size() < 5)
            m.push_back(half(m.back()));
    }
    static Image half(const Image &s)
    {
        const int w = s.getWidth() / 2, h = s.getHeight() / 2;
        Image d(s.getFormat(), w, h, false, SoftwareImageType());
        const Image::BitmapData a(s, Image::BitmapData::readOnly), b(d, Image::BitmapData::writeOnly);
        const int n = a.pixelStride;      /* (premultiplied: the plain mean is right) */
        for (int y = 0; y < h; y++) {
            const uint8 *p = a.getLinePointer(2 * y), *q = a.getLinePointer(2 * y + 1);
            uint8 *o = b.getLinePointer(y);
            for (int x = 0; x < w; x++, p += 2 * n, q += 2 * n, o += b.pixelStride)
                for (int c = 0; c < n; c++)
                    o[c] = (uint8)((p[c] + p[c + n] + q[c] + q[c + n] + 2) >> 2);
        }
        return d;
    }
    void draw(Graphics &g, Rectangle<float> r) const
    {
        if (m.empty())
            return;
        const float want = r.getWidth() * (float)g.getInternalContext().getPhysicalPixelScaleFactor();
        size_t k = 0;
        while (k + 1 < m.size() && (float)m[k + 1].getWidth() >= want)
            k++;
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.setOpacity(1.0f);
        g.drawImage(m[k], r);
    }
};

struct Store {
    int pal = -1;
    Mips panel;
    std::map<String, Mips> part;
    Typeface::Ptr face[4];
};
std::mutex mx;
std::unique_ptr<Store> store;

Image software(const char *res)
{
    int n = 0;
    auto *d = BinaryData::getNamedResource(res, n);
    if (d == nullptr)
        return {};
    return SoftwareImageType().convert(ImageFileFormat::loadFrom(d, (size_t)n));
}

/* (called with the lock held) */
Store &held()
{
    if (!store)
        store = std::make_unique<Store>();
    if (store->pal != shown()) {
        store->pal = shown();
        store->panel.m.clear();
        store->part.clear();
        const auto sheet = software((String(PAL[shown()].file) + "parts_png").toRawUTF8()).convertedToFormat(Image::ARGB);
        for (auto &c : DARK_CELL) {
            Image im(Image::ARGB, c.pw, c.ph, true, SoftwareImageType());
            {
                Graphics ig(im);
                ig.drawImageAt(sheet, -c.x, -c.y);
            }
            store->part[c.name].make(im);
        }
    }
    return *store;
}

const DarkCell *cell(const String &name)
{
    for (auto &c : DARK_CELL)
        if (name == c.name)
            return &c;
    return nullptr;
}

/* a part, its middle at c, `k` times its modelled size */
void part(Graphics &g, const String &name, Point<float> c, float k = 1.0f)
{
    std::lock_guard<std::mutex> l(mx);
    auto &s = held();
    auto it = s.part.find(name);
    if (auto *ce = cell(name); ce != nullptr && it != s.part.end())
        it->second.draw(g, Rectangle<float>(ce->w * k, ce->h * k).withCentre(c));
}

void glow(Graphics &g, Point<float> c, float r, Colour col, float a)
{
    ColourGradient b(col.withAlpha(a), c.x, c.y, col.withAlpha(0.0f), c.x + r, c.y, true);
    b.addColour(0.3, col.withAlpha(a * 0.45f));
    b.addColour(0.6, col.withAlpha(a * 0.12f));
    g.setGradientFill(b);
    g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
}

/* letters set one by one, `track` apart, on the baseline at (x, y) */
void letters(Graphics &g, const String &s, const Font &f, Point<float> at, float track)
{
    GlyphArrangement ga;
    ga.addLineOfText(f, s, at.x, at.y);
    if (track != 0.0f)
        for (int i = 1; i < ga.getNumGlyphs(); i++)
            ga.moveRangeOfGlyphs(i, 1, track * (float)i, 0.0f);
    ga.draw(g);
}
const float LIFT = 0.4f;                 /* (the plates' face stands a little above the panel: seen from the front, the print with it) */
} // namespace

Colour darkLight() { return PAL[shown()].light; }
Colour darkAccent() { return PAL[shown()].accent; }
Colour darkInk() { return PAL[shown()].ink; }

Font darkFont(DF f, float size)
{
    std::lock_guard<std::mutex> l(mx);
    if (!store)
        store = std::make_unique<Store>();
    auto &t = store->face[(int)f];
    if (!t) {
        static const char *const N[] = {"barlowsemicondensed600_ttf", "barlowcondensed600_ttf", "barlowsemicondensed700_ttf", "barlowsemicondensed500_ttf"};
        int n = 0;
        if (auto *d = BinaryData::getNamedResource(N[(int)f], n))
            t = Typeface::createSystemTypefaceFor(d, (size_t)n);
    }
    return Font(FontOptions(t).withPointHeight(size));
}

bool darkHeld()
{
    std::lock_guard<std::mutex> l(mx);
    return store != nullptr;
}

void releaseDark()
{
    std::unique_ptr<Store> gone;
    std::lock_guard<std::mutex> l(mx);
    gone = std::move(store);
}

void drawDarkPanel(Graphics &g, Rectangle<float> r)
{
    std::lock_guard<std::mutex> l(mx);
    auto &s = held();
    if (s.panel.m.empty())
        s.panel.make(software((String(PAL[shown()].file) + "panel_jpg").toRawUTF8()).convertedToFormat(Image::RGB));
    s.panel.draw(g, r);
}

void drawDarkPrint(Graphics &g)
{
    const Colour in = darkInk(), ac = darkAccent();
    for (auto &l : DARK_LINE) {
        g.setColour((l.accent ? ac : in).withAlpha((float)l.alpha / 255.0f * 0.92f));
        g.drawLine(l.x0, l.y0 - LIFT, l.x1, l.y1 - LIFT, l.w);
    }
    uint32 n = 7;
    for (auto &t : DARK_TEXT) {
        n = n * 1664525u + 1013904223u;  /* (screen-printed: no two words quite equally dense) */
        g.setColour((t.accent ? ac : in).withAlpha((float)t.alpha / 255.0f * (0.90f + 0.08f * (float)(n >> 24) / 255.0f)));
        const auto f = darkFont((DF)t.face, t.size);
        const String s = String::fromUTF8(t.s);
        if (t.up) {
            GlyphArrangement ga;
            ga.addLineOfText(f, s, 0.0f, 0.0f);
            const float w = ga.getBoundingBox(0, -1, true).getWidth() + t.track * (float)(s.length() - 1);
            Graphics::ScopedSaveState ss(g);
            g.addTransform(AffineTransform::rotation(-MathConstants<float>::halfPi).translated(t.x, t.y - LIFT));
            letters(g, s, f, {-w * 0.5f, t.size * 0.35f}, t.track);
        } else
            letters(g, s, f, {t.x, t.y - LIFT}, t.track);
    }
}

DK darkKind(float w, KS style, bool choice, bool tune)
{
    return choice ? DK::bar : w >= 58.0f || style == KS::red ? DK::hero : w >= 37.0f || tune ? DK::std : DK::soft;
}

void drawDarkKnob(Graphics &g, Rectangle<float> area, float pos, DK kind, bool ticks, uint32 seed)
{
    const auto c = area.getCentre();
    const float d = area.getWidth();
    if (kind == DK::bar) {
        part(g, "bar" + String(jlimit(0, 53, (int)std::lround(pos * 53.0f))), c, jmin(d * 0.36f, 12.5f) / 12.5f);
        return;
    }
    const float R = d * (ticks ? 0.36f : 0.42f);
    struct Kd { const char *n; float R, flutes, lift, r1, len, w; };
    static const Kd KD[] = {{"hero", 26.0f, 40.0f, 1.07f, 0.0f, 0.42f, 1.9f}, {"std", 16.0f, 28.0f, 0.97f, 0.0f, 0.42f, 1.5f}, {"soft", 13.0f, 18.0f, 0.77f, 0.0f, 0.55f, 1.4f}};
    const auto &k = KD[(int)kind];
    const float deg = -135.0f + 270.0f * pos, step = 360.0f / k.flutes;
    /* the flutes turn with it (six pictures of a flute's way), the light on the cap stands still */
    const float own = (float)(seed % 97) / 97.0f;
    float ph = (deg + own * step) / step;
    ph -= std::floor(ph);
    part(g, String(k.n) + String((int)(ph * 6.0f) % 6), c, R / k.R);
    /* the pointer */
    const float r1 = kind == DK::hero ? R * 0.80f - 2.0f : kind == DK::std ? R * 0.77f - 1.8f : R * 0.86f, len = R * k.len;
    const auto at = c.translated(0.0f, -k.lift);
    const auto t = AffineTransform::rotation(degreesToRadians(deg)).translated(at.x, at.y);
    Path p;
    p.addRoundedRectangle(-k.w * 0.5f, -r1, k.w, len, 0.35f);
    if (kind == DK::hero) {              /* engraved in the metal, filled dark: its lower edge catches the lamp */
        g.setColour(Colours::white.withAlpha(0.30f));
        g.fillPath(p, t.translated(0.35f, 0.45f));
        g.setColour(Colour(0xff121214));
    } else {
        g.setColour(Colours::black.withAlpha(0.35f));
        g.fillPath(p, t.translated(0.3f, 0.5f));
        g.setColour(darkInk());
    }
    g.fillPath(p, t);
}

void drawDarkFader(Graphics &g, Rectangle<float> r, float pos)
{
    const float y0 = r.getY() + 4.0f, y1 = r.getBottom() - 4.0f;
    part(g, "cap", {r.getCentreX(), y1 - 7.0f - pos * (y1 - y0 - 14.0f)});
}

void drawDarkToggle(Graphics &g, Point<float> nut, float w, bool up)
{
    part(g, up ? "lever1" : "lever0", nut.translated(0.0f, 1.0f), w / 15.786f * 0.88f);
}

void drawDarkButton(Graphics &g, Point<float> c, float r, bool on, bool down)
{
    const auto m = c.translated(0.0f, -0.8f);
    if (on) {
        part(g, "ring", c, r / 8.4f);
        Path halo;                       /* the ring's light on the panel round it */
        const float R = r + 2.8f;
        halo.addEllipse(Rectangle<float>(R * 2, R * 2).withCentre(m));
        halo.addEllipse(Rectangle<float>(r * 2, r * 2).withCentre(m));
        halo.setUsingNonZeroWinding(false);
        ColourGradient b(darkLight().withAlpha(0.45f), m.x, m.y, darkLight().withAlpha(0.0f), m.x + R, m.y, true);
        b.addColour((double)(r / R), darkLight().withAlpha(0.42f));
        g.setGradientFill(b);
        g.fillPath(halo);
    }
    if (down) {
        g.setColour(Colours::black.withAlpha(0.32f));
        g.fillEllipse(Rectangle<float>(r * 1.94f, r * 1.94f).withCentre(m));
    }
}

void drawDarkKey(Graphics &g, Rectangle<float> r, bool on, bool down)
{
    if (down) {
        g.setColour(Colours::black.withAlpha(0.30f));
        g.fillRoundedRectangle(r.reduced(0.4f, 1.6f).translated(0.0f, -0.9f), 3.5f);
    }
    if (!on)
        return;
    const auto light = darkLight();
    auto bar = Rectangle<float>(r.getCentreX() - 9.0f, r.getY() + 4.3f, 18.0f, 2.2f);
    for (int i = 7; i > 0; i--) {        /* its light over the key */
        g.setColour(light.withAlpha(0.045f));
        g.fillRoundedRectangle(bar.expanded((float)i * 2.0f, (float)i * 1.1f).getIntersection(r.reduced(1.0f)), 3.0f + (float)i);
    }
    g.setColour(light);
    g.fillRoundedRectangle(bar, 1.1f);
    g.setColour(light.interpolatedWith(Colours::white, 0.6f));
    g.fillRoundedRectangle(bar.reduced(1.4f, 0.65f), 0.5f);
}

void drawDarkLed(Graphics &g, Point<float> c, float r, float level, float room)
{
    level = jlimit(0.0f, 1.0f, level);
    if (level < 0.02f)
        return;
    const auto m = c.translated(0.0f, -LIFT);
    if (level > 0.98f)
        part(g, "led", c, r / 3.6f);
    else {
        g.beginTransparencyLayer(level);
        part(g, "led", c, r / 3.6f);
        g.endTransparencyLayer();
    }
    glow(g, m, jmin(room, r * 3.6f), darkLight(), 0.5f * level);
}

void drawDarkOrbit(Graphics &g, Rectangle<float> r, float phase)
{
    const float R = r.getWidth() * 0.5f - 3.0f, lr = jmax(1.5f, R * 0.062f);
    const auto c = r.getCentre();
    for (int k = 0; k < 5; k++) {
        const float a = MathConstants<float>::twoPi * (phase + 0.2f * (float)k);
        const Point<float> p(c.x + R * 0.62f * std::sin(a), c.y - R * 0.62f * std::cos(a));
        const float lv = k == 0 ? 1.0f : 0.62f;
        glow(g, p, lr * 4.6f, darkLight(), 0.55f * lv);
        g.setColour(darkLight().withAlpha(0.35f + 0.65f * lv));
        g.fillEllipse(Rectangle<float>(lr * 2, lr * 2).withCentre(p));
        g.setColour(Colours::white.withAlpha(0.55f * lv));
        g.fillEllipse(Rectangle<float>(lr * 0.9f, lr * 0.9f).withCentre(p));
    }
}

void drawDarkStick(Graphics &g, Point<float> c, Point<float> p)
{
    part(g, "boot", c + (p - c) * 0.10f);
    for (int i = 9; i > 0; i--) {        /* the top's shadow, falling away from the lamp */
        g.setColour(Colours::black.withAlpha(0.055f));
        g.fillEllipse(Rectangle<float>(26.0f + 1.7f * (float)i, 26.0f + 1.7f * (float)i).withCentre(p.translated(4.5f, 6.0f)));
    }
    const auto line = Line<float>(c + (p - c) * 0.10f, p);
    if (line.getLength() > 6.0f) {       /* the shaft */
        const auto u = Point<float>(p - c) / jmax(1.0f, c.getDistanceFrom(p));
        const Point<float> q(-u.y, u.x);
        const float s = q.x * -0.55f + q.y * -0.68f;   /* (which side the lamp is on) */
        const auto a = line.getPointAlongLineProportionally(0.5f);
        ColourGradient sh(Colour(0xffd2d4d8), a.x + q.x * 3.4f * (s > 0 ? 1.0f : -1.0f), a.y + q.y * 3.4f * (s > 0 ? 1.0f : -1.0f),
                          Colour(0xff26272b), a.x - q.x * 3.4f * (s > 0 ? 1.0f : -1.0f), a.y - q.y * 3.4f * (s > 0 ? 1.0f : -1.0f), false);
        g.setGradientFill(sh);
        g.drawLine(line, 6.4f);
    }
    part(g, "ball", p);
}

void drawDarkPlate(Graphics &g, Rectangle<float> r, bool lit, bool selected)
{
    if (!lit && !selected)
        return;
    const auto light = darkLight();
    const auto f = r.translated(0.0f, -0.8f);
    for (int i = 5; i > 0; i--) {
        g.setColour(light.withAlpha(0.07f));
        g.fillRoundedRectangle(f.expanded((float)i * 1.1f), 2.4f + (float)i);
    }
    ColourGradient b(light.withAlpha(lit ? 0.72f : 0.40f), f.getCentreX(), f.getCentreY(), light.withAlpha(lit ? 0.38f : 0.18f), f.getCentreX(), f.getY(), true);
    g.setGradientFill(b);
    g.fillRoundedRectangle(f, 2.4f);
}

void drawDarkText(Graphics &g, const String &s, Rectangle<float> r, float size, Colour col, DF f)
{
    auto fo = darkFont(f, size);
    GlyphArrangement ga;
    ga.addLineOfText(fo, s, 0.0f, 0.0f);
    const float w = ga.getBoundingBox(0, -1, true).getWidth(), k = w > r.getWidth() ? r.getWidth() / w : 1.0f;
    g.setColour(col);
    Graphics::ScopedSaveState ss(g);
    g.addTransform(AffineTransform::scale(k, jmax(k, 0.9f)).translated(r.getCentreX() - w * k * 0.5f, r.getCentreY() + size * 0.35f - LIFT));
    ga.draw(g);
}

void drawDarkLcd(Graphics &g, const String &s, Rectangle<float> r, float size, Justification just, float level)
{
    if (s.isEmpty())
        return;
    auto f = darkFont(DF::semi, size);
    GlyphArrangement ga;
    ga.addLineOfText(f, s, 0.0f, 0.0f);
    const float tr = 0.045f * size;
    for (int i = 1; i < ga.getNumGlyphs(); i++)
        ga.moveRangeOfGlyphs(i, 1, tr * (float)i, 0.0f);
    const float w = ga.getBoundingBox(0, -1, true).getWidth(), k = w > r.getWidth() ? r.getWidth() / w : 1.0f;
    const float x = just.testFlags(Justification::left) ? r.getX() : just.testFlags(Justification::right) ? r.getRight() - w * k : r.getCentreX() - w * k * 0.5f;
    Path p;
    ga.createPath(p);
    p.applyTransform(AffineTransform::scale(k, jmax(k, 0.86f)).translated(x, r.getCentreY() + size * 0.35f - LIFT));
    const auto light = darkLight();
    Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.expanded(4.0f, 1.0f).getSmallestIntegerContainer());
    for (int i = 9; i > 0; i--) {        /* the glow behind the glass: many thin veils, its edge never seen */
        g.setColour(light.withAlpha((0.006f + 0.0045f * (float)(9 - i)) * level));
        g.strokePath(p, PathStrokeType((float)i * size * 0.085f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.setColour(light.interpolatedWith(Colours::white, 0.12f).withAlpha(level));
    g.fillPath(p);
}
} // namespace s23
