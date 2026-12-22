/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* The relic, built as hardware: a black steel panel under a rough powder coat (its relief computed at the screen's
 * own pixel density and lit from the upper left), decades of wear on it; knobs with knurled skirts (each rib a lit
 * facet), chamfered edges, bakelite, bone and oxide caps or spun aluminium; engraved, paint-filled pointers; push
 * buttons in machined bezels with translucent lenses lit from inside; toggles with threaded bushings and faceted nuts;
 * old glass light sensors; LEDs behind lenses; amber LCDs under glass. Everything but the coat's relief is vector, so
 * it stays sharp at any size; the coat is made for the pixel density it is shown at. One light, from the upper left,
 * for everything. Every wear mark comes from a fixed seed: the same panel every time. */
#include "Look.h"
#include "Dark.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <thread>
#include <vector>
#include "BinaryData.h"
#include <atomic>
#include <map>
#include <mutex>

namespace s23
{
using namespace juce;

/* ------------------------------------------------------------------------------------- colours --- */
namespace
{
std::atomic<int> currentFinish{0};
const Colour BONE{0xffe2d7bc}, RUST{0xffc8561e};
/* the light: from the upper left, a little in front */
const float LX = -0.55f, LY = -0.68f, LZ = 0.48f;
const float LANG = std::atan2(LY, LX);   /* its direction on the panel */
} // namespace

const char *finishName(int f)
{
    static const char *const N[] = {"CLEAR", "RELIC", "PETROL", "OXBLOOD", "GLACIER", "MOSS"};
    return N[jlimit(0, NFINISH - 1, f)];
}
bool darkSkin() { return currentFinish.load() >= F_PETROL; }
void setFinish(int f) { currentFinish = jlimit(0, NFINISH - 1, f); }
int finish() { return currentFinish.load(); }
bool clearCase() { return currentFinish.load() == F_CLEAR; }
Colour panelColour() { return clearCase() ? Colour(0xff3c3a52) : Colour(0xff0f0f0f); }
Colour ink() { return darkSkin() ? darkInk() : clearCase() ? caseInk(inkSlot) : BONE; }
Colour fieldInk() { return darkSkin() ? darkInk() : clearCase() ? caseInk(1) : BONE; }
Colour inkOn() { return clearCase() ? Colour(0xff17122a) : Colour(0xff151515); }
Colour titleInk() { return Colour(0xffeee24a); }
Colour lcdText() { return darkSkin() ? darkLight() : Colour(0xffffb23e); }

/* The fonts and the pictures made once (the coat's relief, the maker's tag): held while an editor is open and let
 * go when the last one closes (releaseResources). Nothing of them is left for the moment the host unloads the
 * plugin: on Windows that runs under the loader's lock, and freeing embedded fonts there can deadlock the host
 * (FL Studio hung on closing). */
namespace
{
struct Res {
    Typeface::Ptr face[4];
    Image tag;
    std::map<int, Image> coat;
    std::map<juce::String, Image> toggles;   /* (each switch picture traced once: size, position, nut, panel) */
};
std::mutex resMutex;
std::unique_ptr<Res> res;
int users = 0;
Res &resources()
{
    if (!res)
        res = std::make_unique<Res>();
    return *res;
}
} // namespace

void acquireResources()
{
    std::lock_guard<std::mutex> l(resMutex);
    users++;
}

void dropCase();                         /* (below: the CLEAR case's lamps and their light pictures) */

void releaseResources()
{
    std::unique_ptr<Res> gone;
    {
        std::lock_guard<std::mutex> l(resMutex);
        if (--users > 0)
            return;
        users = 0;
        gone = std::move(res);
    }
    gone.reset();                        /* (the fonts, the coat, the tag) */
    releaseDark();                       /* (the dark panels' pictures and fonts) */
    dropCase();                          /* (the inner lamps' light pictures: never left for the host's unload) */
    Typeface::clearTypefaceCache();
    ImageCache::releaseUnusedImages();
}

static Typeface::Ptr face(Face f)
{
    std::lock_guard<std::mutex> l(resMutex);
    auto &t = resources().face;
    if (!t[0]) {
        t[0] = Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        t[1] = Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        t[2] = Typeface::createSystemTypefaceFor(BinaryData::FiraSansExtraBold_ttf, BinaryData::FiraSansExtraBold_ttfSize);
        t[3] = Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return t[(int)f];
}

Font font(Face f, float height) { return Font(FontOptions(face(f)).withHeight(height)); }

Look::Look()
{
    setColour(ResizableWindow::backgroundColourId, Colour(0xff101010));
    setColour(PopupMenu::backgroundColourId, Colour(0xff1b1a18));
    setColour(PopupMenu::textColourId, BONE);
    setColour(PopupMenu::highlightedBackgroundColourId, RUST);
    setColour(PopupMenu::highlightedTextColourId, Colours::black);
    setColour(PopupMenu::headerTextColourId, Colour(0xff8f8a7e));
    setColour(TextEditor::backgroundColourId, Colour(0xff1a1206));
    setColour(TextEditor::textColourId, lcdText());
    setColour(TextEditor::outlineColourId, Colour(0xff4a4030));
    setColour(AlertWindow::backgroundColourId, Colour(0xff1b1a18));
    setColour(AlertWindow::textColourId, BONE);
    setColour(TextButton::buttonColourId, Colour(0xff2c2a26));
    setColour(TextButton::textColourOffId, BONE);
}

void Look::tint()
{
    const bool d = darkSkin();
    setColour(PopupMenu::backgroundColourId, d ? Colour(0xff17191c) : Colour(0xff1b1a18));
    setColour(PopupMenu::textColourId, d ? darkInk() : BONE);
    setColour(PopupMenu::highlightedBackgroundColourId, d ? darkAccent() : RUST);
    setColour(PopupMenu::headerTextColourId, d ? darkAccent().withMultipliedBrightness(0.8f) : Colour(0xff8f8a7e));
    setColour(TextEditor::textColourId, lcdText());
    setColour(TextEditor::backgroundColourId, d ? Colour(0xff0b0c0d) : Colour(0xff1a1206));
    setColour(AlertWindow::backgroundColourId, d ? Colour(0xff17191c) : Colour(0xff1b1a18));
    setColour(TextButton::buttonColourId, d ? Colour(0xff26292d) : Colour(0xff2c2a26));
}

Typeface::Ptr Look::getTypefaceForFont(const Font &) { return face(Face::label); }

void Look::drawPopupMenuBackground(Graphics &g, int w, int h)
{
    g.fillAll(findColour(PopupMenu::backgroundColourId));
    g.setColour(Colour(0xff4a463e));
    g.drawRect(0, 0, w, h, 1);
}

/* ---------------------------------------------------------------------------------- the coat --- */
/* The panel's finish: a black textured (stippled) powder coat on steel, as on the better synthesizers of today: a
 * dense, even field of tiny round bumps, each about a panel unit across, every one lit from the upper left (a
 * bright crown, a dark foot), and the pigment's own fine grain between them. No hills, no valleys: at arm's length a
 * soft matte black, close up a fine, regular pebbling. Made at the pixel density it is shown at (so on an 8K screen
 * every bump is still drawn with real pixels), kept per density, tiling seamlessly. */
static Image makeCoat(float sc)
{
    const int T = 512;
    std::vector<float> h((size_t)(T * T), 0.0f);
    Random rnd(7719);
    /* the bumps: jittered on a grid (even, never clumped), a little varied in size and height */
    const float spacing = jmax(1.6f, 1.05f * sc);
    const int n = (int)((float)T / spacing);
    const float cell = (float)T / (float)n;
    for (int gy = 0; gy < n; gy++)
        for (int gx = 0; gx < n; gx++) {
            float cx = ((float)gx + 0.2f + 0.6f * rnd.nextFloat()) * cell, cy = ((float)gy + 0.2f + 0.6f * rnd.nextFloat()) * cell;
            float rad = cell * (0.42f + 0.18f * rnd.nextFloat()), amp = 0.7f + 0.5f * rnd.nextFloat();
            int x0 = (int)std::floor(cx - rad * 1.8f), x1 = (int)std::ceil(cx + rad * 1.8f);
            int y0 = (int)std::floor(cy - rad * 1.8f), y1 = (int)std::ceil(cy + rad * 1.8f);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float dx = ((float)x - cx) / rad, dy = ((float)y - cy) / rad;
                    float e = dx * dx + dy * dy;
                    if (e < 3.2f)
                        h[(size_t)(((y % T + T) % T) * T + ((x % T + T) % T))] += amp * std::exp(-e);
                }
        }
    Image im(Image::ARGB, T, T, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float k = 0.9f;                /* (a bump's slope: its size is in pixels already) */
    const float ln = std::sqrt(LX * LX + LY * LY + LZ * LZ), lx = LX / ln, ly = LY / ln, lz = LZ / ln;
    for (int y = 0; y < T; y++)
        for (int x = 0; x < T; x++) {
            float dx = h[(size_t)(y * T + (x + 1) % T)] - h[(size_t)(y * T + (x + T - 1) % T)];
            float dy = h[(size_t)(((y + 1) % T) * T + x)] - h[(size_t)(((y + T - 1) % T) * T + x)];
            float nx = -dx * k, ny = -dy * k, nl = std::sqrt(nx * nx + ny * ny + 1.0f);
            float shade = (nx * lx + ny * ly + lz) / nl - lz;
            float v = shade + (rnd.nextFloat() - 0.5f) * 0.05f;
            Colour c = v > 0.0f ? Colour(0xffe4e0d6).withAlpha(jmin(0.10f, v * 0.28f)) : Colours::black.withAlpha(jmin(0.55f, -v * 0.9f));
            bd.setPixelColour(x, y, c);
        }
    return im;
}

const Image &coatTile(float sc)
{
    std::lock_guard<std::mutex> l(resMutex);
    auto &cache = resources().coat;
    int key = jlimit(4, 24, (int)std::lround(sc * 4.0f));   /* (in quarters of a pixel per unit) */
    auto it = cache.find(key);
    if (it == cache.end())
        it = cache.emplace(key, makeCoat((float)key / 4.0f)).first;
    return it->second;
}

void drawPanel(Graphics &g, Rectangle<float> r)
{
    g.setColour(panelColour());
    g.fillRect(r);
    /* the coat thinner or thicker, a little brown, a little green: large, soft */
    Random rnd(1923);
    for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 26000.0f); i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        float s = 30.0f + rnd.nextFloat() * 160.0f;
        Colour c = rnd.nextFloat() < 0.45f ? Colour(0xff2e2a22) : rnd.nextFloat() < 0.5f ? Colour(0xff0b0b0a) : Colour(0xff222520);
        ColourGradient cg(c.withAlpha(0.07f), x, y, c.withAlpha(0.0f), x + s, y, true);
        cg.addColour(0.5, c.withAlpha(0.03f));
        g.setGradientFill(cg);
        g.fillEllipse(x - s, y - s, s * 2.0f, s * 2.0f);
    }
    /* the light falling across the sheet */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.02f), r.getX(), r.getY(), Colours::black.withAlpha(0.14f), r.getRight(),
                                     r.getBottom(), false));
    g.fillRect(r);
}

void drawPanelEdge(Graphics &g, Rectangle<float> r)
{
    /* the sheet's folded edge: lit along the top and left, in shadow along the bottom and right */
    for (int i = 0; i < 4; i++) {
        float a = 0.20f - 0.045f * (float)i;
        auto e = r.reduced((float)i + 0.5f);
        g.setColour(Colour(0xffd8d2c4).withAlpha(a));
        g.drawLine(e.getX(), e.getY(), e.getRight(), e.getY(), 1.0f);
        g.drawLine(e.getX(), e.getY(), e.getX(), e.getBottom(), 1.0f);
        g.setColour(Colours::black.withAlpha(a * 2.4f));
        g.drawLine(e.getX(), e.getBottom(), e.getRight(), e.getBottom(), 1.0f);
        g.drawLine(e.getRight(), e.getY(), e.getRight(), e.getBottom(), 1.0f);
    }
}

/* the wear, over everything printed; px: one screen pixel in panel units (so the finest marks are a pixel wide at
 * any size) */
void drawWear(Graphics &g, Rectangle<float> r, float px)
{
    Random rnd(4242);
    auto P = [&](float mx, float my) { return Point<float>(r.getX() + mx * r.getWidth(), r.getY() + my * r.getHeight()); };
    /* scuffs: the black rubbed thin, the grey primer coming through, in streaks along the rubbing */
    for (int i = 0; i < 18; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float w = 20.0f + rnd.nextFloat() * 110.0f, h = w * (0.2f + rnd.nextFloat() * 0.4f);
        float ang = rnd.nextFloat() * 3.14f;
        Graphics::ScopedSaveState s(g);
        g.addTransform(AffineTransform::rotation(ang, c.x, c.y));
        float a = 0.04f + 0.07f * rnd.nextFloat();
        ColourGradient cg(Colour(0xff6d6a62).withAlpha(a), c.x, c.y, Colour(0xff6d6a62).withAlpha(0.0f), c.x + w * 0.5f, c.y, true);
        g.setGradientFill(cg);
        g.fillEllipse(c.x - w * 0.5f, c.y - h * 0.5f, w, h);
        for (int k = 0; k < 14; k++) {   /* the streaks */
            float yy = c.y + (rnd.nextFloat() - 0.5f) * h * 0.8f, xx = c.x + (rnd.nextFloat() - 0.5f) * w * 0.6f;
            g.setColour(Colour(0xff8a867c).withAlpha(a * 0.9f));
            g.drawLine(xx - w * 0.2f, yy, xx + w * 0.2f, yy, px);
        }
    }
    /* grime: brown, collected low and in the corners */
    for (int i = 0; i < 10; i++) {
        auto c = P(rnd.nextFloat(), 0.35f + 0.65f * rnd.nextFloat());
        float s = 30.0f + rnd.nextFloat() * 120.0f;
        ColourGradient cg(Colour(0xff3a2a16).withAlpha(0.16f + 0.14f * rnd.nextFloat()), c.x, c.y, Colour(0xff3a2a16).withAlpha(0.0f), c.x + s, c.y, true);
        cg.addColour(0.6, Colour(0xff3a2a16).withAlpha(0.05f));
        g.setGradientFill(cg);
        g.fillEllipse(c.x - s, c.y - s, s * 2.0f, s * 2.0f);
    }
    /* scratches: a groove (its shadow side) with a lit lip; the deep, short ones down to the steel */
    for (int i = 0; i < 560; i++) {
        auto a = P(rnd.nextFloat(), rnd.nextFloat());
        float len = rnd.nextFloat() < 0.85f ? 4.0f + rnd.nextFloat() * 40.0f : 40.0f + rnd.nextFloat() * 180.0f;
        float ang = (rnd.nextFloat() < 0.6f ? -0.35f + rnd.nextFloat() * 0.7f : rnd.nextFloat() * 3.14f);
        auto b = a + Point<float>(std::cos(ang), std::sin(ang)) * len;
        Path p;
        p.startNewSubPath(a);
        p.quadraticTo((a + b) * 0.5f + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * len * 0.15f, b);
        bool deep = len < 26.0f && rnd.nextFloat() < 0.22f;
        float w = deep ? jmax(px * 1.5f, 0.8f) : px * (1.0f + rnd.nextFloat());
        PathStrokeType st(w, PathStrokeType::curved, PathStrokeType::rounded);
        g.setColour(Colours::black.withAlpha(deep ? 0.6f : 0.3f));
        g.strokePath(p, st, AffineTransform::translation(w * 0.7f, w * 0.7f));
        if (deep) {
            g.setGradientFill(ColourGradient(Colour(0xffd0d1cc), a.x, a.y, Colour(0xff6d6e6a), b.x, b.y, false));
            g.strokePath(p, st);
        } else {
            g.setColour(Colour(0xffbdb6a6).withAlpha(len > 60.0f ? 0.05f + 0.06f * rnd.nextFloat() : 0.07f + 0.15f * rnd.nextFloat()));
            g.strokePath(p, st);
        }
    }
    /* chips along the edges: paint gone, bare steel with a dark lip, more towards the corners */
    for (int i = 0; i < 90; i++) {
        float t = rnd.nextFloat();
        t = t < 0.5f ? t * t * 2.0f : 1.0f - (1.0f - t) * (1.0f - t) * 2.0f;
        int side = rnd.nextInt(4);
        Point<float> c = side == 0 ? P(t, 0.0f) : side == 1 ? P(t, 1.0f) : side == 2 ? P(0.0f, t) : P(1.0f, t);
        c += Point<float>(side == 2 ? 1.0f : side == 3 ? -1.0f : 0.0f, side == 0 ? 1.0f : side == 1 ? -1.0f : 0.0f) * rnd.nextFloat() * rnd.nextFloat() * 8.0f;
        Path chip;
        int n = 7 + rnd.nextInt(5);
        float s = 1.0f + rnd.nextFloat() * rnd.nextFloat() * (rnd.nextFloat() < 0.2f ? 14.0f : 4.0f);
        for (int k = 0; k < n; k++) {
            float a = (float)k / (float)n * 6.283f;
            auto q = c + Point<float>(std::cos(a), std::sin(a)) * s * (0.45f + rnd.nextFloat() * 0.7f);
            if (k)
                chip.lineTo(q);
            else
                chip.startNewSubPath(q);
        }
        chip.closeSubPath();
        g.setColour(Colours::black.withAlpha(0.55f));
        g.strokePath(chip, PathStrokeType(px * 1.5f));
        g.setGradientFill(ColourGradient(Colour(0xffc8c9c4), c.x - s, c.y - s, Colour(0xff626360), c.x + s, c.y + s, false));
        g.fillPath(chip);
    }
    /* the print worn: pin-holes of the coat over it, a pixel or two each, and a few bigger flakes */
    const int n = (int)(r.getWidth() * r.getHeight() * 0.006f / jmax(0.25f, px));
    for (int i = 0; i < n; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        float s = px * (0.8f + rnd.nextFloat() * 1.6f) + (rnd.nextFloat() < 0.03f ? rnd.nextFloat() * 1.6f : 0.0f);
        g.setColour(panelColour().withAlpha(0.55f + 0.45f * rnd.nextFloat()));
        g.fillEllipse(c.x, c.y, s, s * (0.6f + rnd.nextFloat() * 0.8f));
    }
}

void drawScrew(Graphics &g, Point<float> c, float rr)
{
    Random rnd((int64)(c.x * 13.0f + c.y * 7.0f));
    /* rust blooming out from under it, specks */
    ColourGradient rg(Colour(0xff7a3a12).withAlpha(0.55f), c.x, c.y, Colour(0xff7a3a12).withAlpha(0.0f), c.x + rr * 3.6f, c.y, true);
    rg.addColour(0.45, Colour(0xff6a3010).withAlpha(0.25f));
    g.setGradientFill(rg);
    g.fillEllipse(Rectangle<float>(rr * 7.2f, rr * 7.2f).withCentre(c));
    for (int i = 0; i < 40; i++) {
        float a = rnd.nextFloat() * 6.283f, d = rr * (1.0f + rnd.nextFloat() * 2.6f);
        g.setColour((rnd.nextBool() ? Colour(0xff9a4a18) : Colour(0xff5a2a0c)).withAlpha(0.3f + 0.4f * rnd.nextFloat()));
        float s = 0.6f + rnd.nextFloat() * 1.6f;
        g.fillEllipse(Rectangle<float>(s, s * (0.6f + rnd.nextFloat())).withCentre(c + Point<float>(std::cos(a), std::sin(a)) * d));
    }
    /* the head: a dome of dull steel, its slot chewed by screwdrivers */
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillEllipse(Rectangle<float>(rr * 2.25f, rr * 2.25f).withCentre(c.translated(0.3f, 0.6f)));
    ColourGradient hg(Colour(0xffcac5b8), c.x - rr * 0.5f, c.y - rr * 0.6f, Colour(0xff3f3c36), c.x + rr, c.y + rr, true);
    hg.addColour(0.35, Colour(0xff8e897e));
    g.setGradientFill(hg);
    g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c));
    float a = 0.4f + rnd.nextFloat();
    Path p;
    p.addRoundedRectangle(-rr * 0.75f, -rr * 0.14f, rr * 1.5f, rr * 0.28f, rr * 0.05f);
    g.setColour(Colour(0xff151412));
    g.fillPath(p, AffineTransform::rotation(a).translated(c));
    g.setColour(Colours::white.withAlpha(0.25f));
    g.strokePath(p, PathStrokeType(rr * 0.05f), AffineTransform::rotation(a).translated(c.translated(rr * 0.04f, rr * 0.06f)));
}

void drawSection(Graphics &g, Rectangle<float> r, const String &title, Sec s)
{
    if (s == Sec::field && !clearCase()) {               /* the touch field: a black-oxide plate set into the panel, its walls in shadow */
        g.setGradientFill(ColourGradient(Colour(0xff0e0e0d), r.getX(), r.getY(), Colour(0xff1b1a18), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 5.0f);
        for (int i = 0; i < 6; i++) {    /* the recess's inner shadow (top, left) and lit lip (bottom, right) */
            auto e = r.reduced((float)i);
            g.setColour(Colours::black.withAlpha(0.32f - 0.05f * (float)i));
            g.drawLine(e.getX() + 4.0f, e.getY(), e.getRight() - 4.0f, e.getY(), 1.0f);
            g.drawLine(e.getX(), e.getY() + 4.0f, e.getX(), e.getBottom() - 4.0f, 1.0f);
        }
        g.setColour(Colour(0xffd8d2c4).withAlpha(0.12f));
        g.drawLine(r.getX() + 5.0f, r.getBottom() - 0.5f, r.getRight() - 5.0f, r.getBottom() - 0.5f, 1.0f);
        g.drawLine(r.getRight() - 0.5f, r.getY() + 5.0f, r.getRight() - 0.5f, r.getBottom() - 5.0f, 1.0f);
    } else if (!clearCase()) {
        g.setColour(ink().withAlpha(0.85f));
        g.drawRoundedRectangle(r.reduced(0.8f), 4.0f, 1.3f);
    }
    if (title.isEmpty())
        return;
    auto f = font(Face::title, 12.0f * (1.0f + (printScale - 1.0f) * 0.5f)).withExtraKerningFactor(0.10f);
    auto tab = sectionTab(r, title);
    Path p;
    p.addRoundedRectangle(tab.getX(), tab.getY(), tab.getWidth(), tab.getHeight(), 4.0f, 4.0f, true, false, false, true);
    if (clearCase()) {                   /* CLEAR: a printed sticker in the group's colour, a hair of shadow under it */
        DropShadow(Colours::black.withAlpha(0.28f), 3, {1, 1}).drawForPath(g, p);
        const Colour sc = Colour(0xff17181c).withAlpha(0.88f);   /* a dark tab, its name in yellow */
        g.setGradientFill(ColourGradient(sc.brighter(0.12f), tab.getX(), tab.getY(), sc.darker(0.08f), tab.getX(), tab.getBottom(), false));
        g.fillPath(p);
        g.setColour(Colours::white.withAlpha(0.35f));
        g.drawLine(tab.getX() + 2.0f, tab.getY() + 0.6f, tab.getRight() - 4.0f, tab.getY() + 0.6f, 0.8f);
    } else {
        g.setColour(ink());
        g.fillPath(p);
    }
    g.setColour(clearCase() ? titleInk() : inkOn());
    g.setFont(f);
    g.drawText(title, tab.withTrimmedLeft(10.0f).withTrimmedRight(16.0f), Justification::centredLeft, false);
    /* a small magnifier printed at the tab's end: a click on the tab shows the section large */
    const Point<float> c(tab.getRight() - 11.0f, tab.getCentreY() - 0.8f);
    g.drawEllipse(Rectangle<float>(7.0f, 7.0f).withCentre(c), 1.4f);
    g.drawLine(c.x + 2.6f, c.y + 2.6f, c.x + 5.2f, c.y + 5.2f, 1.8f);
}

Rectangle<float> sectionTab(Rectangle<float> r, const String &title)
{
    auto f = font(Face::title, 12.0f * (1.0f + (printScale - 1.0f) * 0.5f)).withExtraKerningFactor(0.10f);
    GlyphArrangement ga;
    ga.addLineOfText(f, title, 0, 0);
    float w = ga.getBoundingBox(0, -1, true).getWidth() + 20.0f + 16.0f;
    return {r.getX(), r.getY(), jmin(w, r.getWidth()), 18.0f};
}

/* ------------------------------------------------------------------------------------ helpers --- */
namespace
{
/* how much light a surface facing direction a (on the panel) and tilted by t (0 flat .. 1 vertical) catches */
float lit(float a, float t)
{
    float nx = std::cos(a) * t, ny = std::sin(a) * t, nz = std::sqrt(jmax(0.0f, 1.0f - t * t));
    float l = std::sqrt(LX * LX + LY * LY + LZ * LZ);
    return jmax(0.0f, (nx * LX + ny * LY + nz * LZ) / l);
}

/* a soft shadow: rings of falling darkness (an occlusion under anything standing on the panel) */
void softShadow(Graphics &g, Point<float> c, float r0, float r1, float alpha, Point<float> offset)
{
    ColourGradient cg(Colours::black.withAlpha(alpha), c.x + offset.x, c.y + offset.y, Colours::transparentBlack, c.x + offset.x + r1, c.y + offset.y, true);
    cg.addColour(jlimit(0.0, 0.99, (double)(r0 / r1)), Colours::black.withAlpha(alpha * 0.85f));
    cg.addColour(jlimit(0.0, 0.99, (double)((r0 + (r1 - r0) * 0.45f) / r1)), Colours::black.withAlpha(alpha * 0.3f));
    g.setGradientFill(cg);
    g.fillEllipse(Rectangle<float>(r1 * 2.0f, r1 * 2.0f).withCentre(c + offset));
}

/* a ring (between r0 and r1) shaded as a chamfer facing outwards and up: each of n wedges lit by its direction */
void chamfer(Graphics &g, Point<float> c, float r0, float r1, Colour base, float tilt, float gloss, int n = 96)
{
    for (int i = 0; i < n; i++) {
        float a0 = MathConstants<float>::twoPi * (float)i / (float)n, a1 = MathConstants<float>::twoPi * (float)(i + 1) / (float)n + 0.004f;
        float am = (a0 + a1) * 0.5f;
        float l = lit(am, tilt);
        float spec = std::pow(jmax(0.0f, std::cos(am - LANG)), 18.0f) * gloss;
        Colour col = base.withMultipliedBrightness(0.35f + 1.25f * l).interpolatedWith(Colours::white, jmin(1.0f, spec));
        Path w;
        w.addPieSegment(c.x - r1, c.y - r1, r1 * 2.0f, r1 * 2.0f, a0 + MathConstants<float>::halfPi, a1 + MathConstants<float>::halfPi, r0 / r1);
        g.setColour(col);
        g.fillPath(w);
    }
}
} // namespace

/* --------------------------------------------------------------------------------------- knobs --- */
/* SOLARIUM-23A's own knobs (since 1.9): machined, knurled aluminium with an anodised face and an engraved pointer;
   soft rubber grips with a dot for the small ones; bakelite chicken-heads for the choices. No two quite alike. */
namespace
{
struct Alu {
    Colour face, line;                   /* the anodised face, the paint in its engraving */
    float big;
};
Alu aluOf(KS s)
{
    if (clearCase())                     /* CLEAR: bright spun silver, a dark line */
        return {s == KS::light || s == KS::red ? Colour(0xff9a6a48) : s == KS::blue ? Colour(0xffbcc0c6) : Colour(0xffa4a8b0), Colour(0xff121318), 1.0f};
    switch (s) {
    case KS::black: return {Colour(0xff1d1e20), Colour(0xfff0a640), 0.0f};    /* graphite, amber line */
    case KS::slate: return {Colour(0xff26292c), Colour(0xfff0a640), 0.0f};    /* anthracite */
    case KS::blue: return {Colour(0xff1b1c1e), Colour(0xfff3ead6), 1.0f};     /* the big ones: graphite, bone line */
    case KS::red: return {Colour(0xff7b3d22), Colour(0xfff6eadb), 0.5f};      /* copper anodised */
    default: return {Colour(0xff1d1e20), Colour(0xfff0a640), 0.0f};
    }
}

/* a scale printed on the panel around a knob, worn where the fingers go */
void knobScale(Graphics &g, Point<float> c, float d, float a0, float a1, bool bipolar, Random &rnd)
{
    for (int i = 0; i <= 10; i++) {
        float a = a0 + (a1 - a0) * (float)i / 10.0f;
        float len = (i == 0 || i == 5 || i == 10) ? 0.2f : 0.12f;
        g.setColour(ink().withAlpha(0.55f + 0.45f * rnd.nextFloat()));
        Path t;
        t.startNewSubPath(c.getPointOnCircumference(d * 0.5f * (1.0f - len), a));
        t.lineTo(c.getPointOnCircumference(d * 0.5f, a));
        g.strokePath(t, PathStrokeType(jmax(0.9f, d * 0.022f), PathStrokeType::curved, PathStrokeType::butt));
    }
    if (bipolar) {
        g.setColour(ink());
        g.fillEllipse(Rectangle<float>(d * 0.055f, d * 0.055f).withCentre(c.getPointOnCircumference(d * 0.5f + d * 0.05f, 0.0f)));
    }
}

/* machined aluminium: a knurled skirt, a bright turned edge, the anodised face, an engraved, painted pointer */
void aluKnob(Graphics &g, Point<float> c, float R, float ang, KS style, Random &rnd)
{
    const Alu a = aluOf(style);
    const float tint = rnd.nextFloat() * 0.06f - 0.03f, gloss = 0.75f + 0.5f * rnd.nextFloat(), turn = rnd.nextFloat() * 0.2f;
    const Colour metal = Colour(0xffb9b8b2).withMultipliedBrightness(1.0f + tint);
    softShadow(g, c, R * 0.92f, R * 1.42f, 0.6f, {R * 0.11f, R * 0.18f});
    softShadow(g, c, R * 0.98f, R * 1.07f, 0.9f, {R * 0.02f, R * 0.04f});
    /* the knurl: a ring of fine diamonds, each a tiny pyramid catching the light by its facing */
    g.setColour(metal.darker(0.9f));
    g.fillEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
    const int n = jlimit(36, 140, (int)(R * 3.2f));
    for (int i = 0; i < n; i++) {
        float aa = MathConstants<float>::twoPi * ((float)i + turn) / (float)n, ab = aa + MathConstants<float>::twoPi / (float)n + 0.003f;
        for (int row = 0; row < 2; row++) {
            float r0 = row ? 0.84f : 0.92f, r1 = row ? 0.92f : 1.0f;
            float off = row ? 0.5f : 0.0f;
            float a0r = aa + off * (ab - aa) * 0.0f;
            for (int f = 0; f < 2; f++) {
                float fa = f ? a0r : (a0r + ab) * 0.5f, fb = f ? (a0r + ab) * 0.5f : ab;
                float facing = (fa + fb) * 0.5f + ((f ^ row) ? -0.6f : 0.6f);
                float l = lit(facing, 0.9f - 0.1f * (float)row);
                float spec = std::pow(jmax(0.0f, std::cos(facing - LANG)), 24.0f) * gloss;
                Colour col = metal.withMultipliedBrightness(0.32f + 1.25f * l).interpolatedWith(Colours::white, jmin(0.85f, spec));
                Path w;
                w.addPieSegment(c.x - R * r1, c.y - R * r1, R * r1 * 2.0f, R * r1 * 2.0f, fa + MathConstants<float>::halfPi,
                                fb + MathConstants<float>::halfPi, r0 / r1);
                g.setColour(col);
                g.fillPath(w);
            }
        }
    }
    /* the turned edge: a bright, narrow chamfer from the knurl down to the face */
    chamfer(g, c, R * 0.74f, R * 0.84f, metal.brighter(0.15f), 0.55f, 1.1f * gloss, 96);
    /* the face: anodised, satin, the lathe's rings just visible, the light a soft sheen up and left */
    const float rt = R * 0.74f;
    auto top = Rectangle<float>(rt * 2.0f, rt * 2.0f).withCentre(c);
    {
        ColourGradient cg(a.face.brighter(0.55f), c.x + LX * rt * 0.6f, c.y + LY * rt * 0.6f, a.face.darker(0.35f), c.x - LX * rt, c.y - LY * rt, true);
        cg.addColour(0.5, a.face);
        g.setGradientFill(cg);
        g.fillEllipse(top);
        for (float k = 0.1f; k < 0.98f; k += 0.03f + 0.02f * rnd.nextFloat()) {
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.025f + 0.04f * rnd.nextFloat()));
            g.drawEllipse(Rectangle<float>(rt * 2.0f * k, rt * 2.0f * k).withCentre(c), jmax(0.3f, rt * 0.01f));
        }
        Path sheen;                      /* where the lamp is mirrored: only a part of the face */
        sheen.addCentredArc(c.x, c.y, rt * 0.7f, rt * 0.7f, 0.0f, LANG + MathConstants<float>::halfPi - 0.55f, LANG + MathConstants<float>::halfPi + 0.55f, true);
        g.setColour(Colours::white.withAlpha(0.10f * gloss));
        g.strokePath(sheen, PathStrokeType(rt * 0.3f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    /* wear: a few fine scratches through the anodising, the metal shining in them */
    for (int i = 0; i < 2 + (int)(rt * 0.12f); i++) {
        float aa = rnd.nextFloat() * 6.283f, rr = rnd.nextFloat() * rt * 0.75f, len = rt * (0.06f + 0.22f * rnd.nextFloat());
        auto p0 = c + Point<float>(std::cos(aa), std::sin(aa)) * rr;
        float b = rnd.nextFloat() * 6.283f;
        auto p1 = p0 + Point<float>(std::cos(b), std::sin(b)) * len;
        if (p1.getDistanceFrom(c) < rt * 0.9f) {
            g.setColour(metal.withAlpha(0.18f + 0.2f * rnd.nextFloat()));
            g.drawLine(Line<float>(p0, p1), jmax(0.3f, rt * 0.01f));
        }
    }
    /* the pointer: an engraved line from the edge inwards, paint in it, a shadowed wall, a lit edge */
    {
        auto p0 = c.getPointOnCircumference(rt * (0.30f + 0.04f * a.big), ang), p1 = c.getPointOnCircumference(rt * 0.93f, ang);
        float w = jmax(1.1f, rt * 0.1f);
        Path line;
        line.startNewSubPath(p0);
        line.lineTo(p1);
        g.setColour(Colours::black.withAlpha(0.8f));
        g.strokePath(line, PathStrokeType(w * 1.4f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(a.line.withAlpha(0.88f + 0.1f * rnd.nextFloat()));
        g.strokePath(line, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(w * 0.08f, w * 0.12f));
        g.setColour(Colours::white.withAlpha(0.18f));
        g.strokePath(line, PathStrokeType(jmax(0.4f, w * 0.16f)), AffineTransform::translation(-w * 0.3f, -w * 0.3f));
    }
}

/* a soft rubber grip: fine ribs round its side, a matt top, a bone dot to show where it points */
void rubberKnob(Graphics &g, Point<float> c, float R, float ang, Random &rnd)
{
    const Colour rub = Colour(0xff1a1a1a).withMultipliedBrightness(0.9f + 0.2f * rnd.nextFloat());
    softShadow(g, c, R * 0.9f, R * 1.4f, 0.55f, {R * 0.1f, R * 0.17f});
    softShadow(g, c, R * 0.97f, R * 1.06f, 0.85f, {R * 0.02f, R * 0.04f});
    const int ribs = jlimit(18, 48, (int)(R * 1.6f));
    g.setColour(rub.darker(0.5f));
    g.fillEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
    for (int i = 0; i < ribs; i++) {
        float aa = MathConstants<float>::twoPi * (float)i / (float)ribs, ab = aa + MathConstants<float>::twoPi / (float)ribs * 0.62f;
        float am = (aa + ab) * 0.5f;
        float l = lit(am, 0.95f);
        Path w;
        w.addPieSegment(c.x - R, c.y - R, R * 2.0f, R * 2.0f, aa + MathConstants<float>::halfPi, ab + MathConstants<float>::halfPi, 0.8f);
        g.setColour(rub.withMultipliedBrightness(0.6f + 2.4f * l));
        g.fillPath(w);
    }
    const float rt = R * 0.8f;
    auto top = Rectangle<float>(rt * 2.0f, rt * 2.0f).withCentre(c);
    ColourGradient cg(rub.brighter(0.45f), c.x + LX * rt * 0.5f, c.y + LY * rt * 0.5f, rub.darker(0.3f), c.x - LX * rt, c.y - LY * rt, true);
    g.setGradientFill(cg);
    g.fillEllipse(top);
    g.setColour(Colour(0xff2a2826).withAlpha(0.5f));   /* a little dust settled on the matt rubber */
    for (int i = 0; i < 3; i++) {
        auto p = c + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * rt;
        g.fillEllipse(Rectangle<float>(rt * 0.05f, rt * 0.05f).withCentre(p));
    }
    auto dot = c.getPointOnCircumference(rt * 0.62f, ang);
    const float ds = jmax(2.6f, rt * 0.32f);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.fillEllipse(Rectangle<float>(ds * 1.2f, ds * 1.2f).withCentre(dot.translated(rt * 0.02f, rt * 0.03f)));
    g.setColour(BONE.withMultipliedBrightness(1.0f + 0.08f * rnd.nextFloat()));
    g.fillEllipse(Rectangle<float>(ds, ds).withCentre(dot));
}

/* a bakelite chicken-head: a round boss, the pointer-shaped body over it, a white line inlaid along its spine */
void chickenHead(Graphics &g, Point<float> c, float R, float ang, Random &rnd)
{
    const Colour bak = Colour(0xff3a2418).withMultipliedBrightness(0.9f + 0.2f * rnd.nextFloat());
    auto rot = AffineTransform::rotation(ang, c.x, c.y);
    Path body;                           /* the head: wide over the boss, narrowing to a point */
    body.startNewSubPath(c.x, c.y - R * 1.02f);
    body.cubicTo(c.x + R * 0.22f, c.y - R * 0.9f, c.x + R * 0.62f, c.y - R * 0.1f, c.x + R * 0.62f, c.y + R * 0.3f);
    body.cubicTo(c.x + R * 0.62f, c.y + R * 0.78f, c.x - R * 0.62f, c.y + R * 0.78f, c.x - R * 0.62f, c.y + R * 0.3f);
    body.cubicTo(c.x - R * 0.62f, c.y - R * 0.1f, c.x - R * 0.22f, c.y - R * 0.9f, c.x, c.y - R * 1.02f);
    body.closeSubPath();
    body.applyTransform(rot);
    softShadow(g, c, R * 0.6f, R * 1.25f, 0.55f, {R * 0.1f, R * 0.16f});
    g.setColour(Colours::black.withAlpha(0.55f));
    g.fillPath(body, AffineTransform::translation(R * 0.08f, R * 0.12f));
    chamfer(g, c, R * 0.55f, R * 0.7f, bak, 0.85f, 0.9f, 48);   /* the boss below */
    ColourGradient cg(bak.brighter(0.9f), c.x + LX * R * 0.5f, c.y + LY * R * 0.5f, bak.darker(0.6f), c.x - LX * R * 0.8f, c.y - LY * R * 0.8f, true);
    cg.addColour(0.45, bak);
    g.setGradientFill(cg);
    g.fillPath(body);
    Path ridge;                          /* its glossy spine: the lamp in it only near the top */
    ridge.startNewSubPath(c.x, c.y - R * 0.86f);
    ridge.lineTo(c.x, c.y + R * 0.2f);
    ridge.applyTransform(rot);
    g.setColour(Colours::white.withAlpha(0.14f));
    g.strokePath(ridge, PathStrokeType(R * 0.26f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(LX * R * 0.12f, LY * R * 0.12f));
    Path inlay;
    inlay.startNewSubPath(c.x, c.y - R * 0.86f);
    inlay.lineTo(c.x, c.y - R * 0.18f);
    inlay.applyTransform(rot);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.strokePath(inlay, PathStrokeType(jmax(1.0f, R * 0.12f), PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(BONE.withMultipliedBrightness(0.95f + 0.05f * rnd.nextFloat()));
    g.strokePath(inlay, PathStrokeType(jmax(0.8f, R * 0.08f), PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(Colours::black.withAlpha(0.5f));   /* the screw that holds it */
    g.fillEllipse(Rectangle<float>(R * 0.16f, R * 0.16f).withCentre(c.getPointOnCircumference(R * 0.32f, ang + MathConstants<float>::pi)));
}
} // namespace

/* ---------------------------------------------------------------------------------- the shader --- */
/* Photorealistic caps (1.9.1): every knob is a height field (the knurl, the turned edge, the face, the engraving),
   its normals lit pixel by pixel - the lamp up and left, a soft studio around it mirrored in the metal - and drawn
   at the screen's own pixel density (twice over for the small ones, then shrunk: no shimmering knurl). */
namespace
{
struct V3 {
    float x, y, z;
};
inline V3 nrm3(V3 v)
{
    float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return l > 1e-9f ? V3{v.x / l, v.y / l, v.z / l} : V3{0.0f, 0.0f, 1.0f};
}
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float sstep(float a, float b, float x)
{
    float t = jlimit(0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}

struct Mat {
    float r, g, b;                       /* the colour (0..1, linear-ish) */
    float metal, rough, spec;            /* metal: its reflection takes the colour; rough: how blurred */
    float aniso = 0.0f, phi = 0.0f;      /* spun metal: the light in a streak through the centre (phi: the pixel's angle) */
};

/* what a reflected ray sees: the lamp (small, hot), a big soft window around it, the dim room, the dark floor */
inline float studio(V3 R, float rough)
{
    static const V3 L = nrm3({LX, LY, LZ});
    const float c = jmax(0.0f, dot3(R, L));
    const float lamp = std::pow(c, 40.0f + 400.0f * (1.0f - rough)) * (5.0f - 3.5f * rough) + std::pow(c, 12.0f) * 0.7f;
    const float up = -R.y, fwd = R.z;
    /* the room: a bright ceiling, a darker band at eye height, the dark floor - the contrast metal is read by */
    const float ceiling = 0.10f + 0.62f * sstep(-0.15f, 0.75f, up * 0.85f + fwd * 0.35f);
    const float floor = 0.05f * sstep(0.2f, 0.8f, -up);
    /* a tall soft-box to the left, its edge sharp on polished metal, soft on satin */
    const float bw = 0.03f + 0.12f * rough;
    const float box = std::exp(-((R.x + 0.42f) * (R.x + 0.42f)) / bw) * sstep(-0.1f, 0.5f, fwd) * 0.55f;
    const float room = ceiling + floor + box;
    return lamp + room * (1.0f - 0.35f * rough) + 0.18f * rough;
}

/* one pixel's colour: the surface's normal and material under the lamp and the studio */
inline void shade(V3 N, const Mat &m, float ao, float &orr, float &og, float &ob)
{
    static const V3 L = nrm3({LX, LY, LZ});
    static const V3 H = nrm3({LX, LY, LZ + 1.0f});
    const float ndl = jmax(0.0f, dot3(N, L));
    const float shin = 2.0f / jmax(0.004f, m.rough * m.rough);
    const float sp = std::pow(jmax(0.0f, dot3(N, H)), jmin(shin, 2000.0f)) * m.spec * (shin + 8.0f) / 60.0f;
    const V3 R{2.0f * N.z * N.x, 2.0f * N.z * N.y, 2.0f * N.z * N.z - 1.0f};
    const float env = studio(R, m.rough);
    const float fres = 0.04f + 0.96f * std::pow(1.0f - jmax(0.0f, N.z), 5.0f);
    const float dif = 0.10f + 0.9f * ndl;
    float cr, cg, cb;
    if (m.metal > 0.5f) {                /* metal: the room in the colour of the metal */
        float e = env * 0.95f + sp * 0.8f;
        if (m.aniso > 0.0f) {            /* spun: the lamp drawn out into a bow-tie through the centre */
            float sd = std::sin(m.phi - LANG);
            e += m.aniso * (std::exp(-sd * sd / 0.012f) * 1.1f + std::exp(-sd * sd / 0.12f) * 0.35f);
        }
        cr = m.r * e;
        cg = m.g * e;
        cb = m.b * e;
    } else {                             /* paint, rubber, bakelite: its colour lit, the room mirrored white in its gloss */
        float w = (fres * env + sp) * (1.0f - m.rough * 0.6f);
        cr = m.r * dif + w;
        cg = m.g * dif + w;
        cb = m.b * dif + w;
    }
    orr = cr * ao;
    og = cg * ao;
    ob = cb * ao;
}

inline uint8 to8(float v)
{
    v = jlimit(0.0f, 1.0f, v);
    return (uint8)(std::pow(v, 1.0f / 1.6f) * 255.0f + 0.5f);   /* (a soft tone curve: the metal's range kept) */
}

float physicalScale(Graphics &g) { return jlimit(1.0f, 8.0f, (float)g.getInternalContext().getPhysicalPixelScaleFactor()); }

/* a square image of the knob, half-size `half` (in knob radii), at `px` pixels per radius; f(u, v) -> height and
   material; the alpha from `cover` (u, v) */
template <class HeightFn, class MatFn, class CoverFn>
Image renderCap(float half, int px, HeightFn height, MatFn material, CoverFn cover)
{
    const int n = jmax(4, (int)std::ceil(half * 2.0f * (float)px));
    Image im(Image::ARGB, n, n, true);
    Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float e = 0.6f / (float)px;    /* (the step for the normals: about half a pixel) */
    auto rows = [&](int yFrom, int yTo) {
    for (int y = yFrom; y < yTo; y++)
        for (int x = 0; x < n; x++) {
            const float u = ((float)x + 0.5f) / (float)px - half, v = ((float)y + 0.5f) / (float)px - half;
            const float a = cover(u, v);
            if (a <= 0.0f)
                continue;
            float ao = 1.0f;
            const float hx = height(u + e, v, ao) - height(u - e, v, ao), hy = height(u, v + e, ao) - height(u, v - e, ao);
            ao = 1.0f;
            height(u, v, ao);
            const V3 N = nrm3({-hx / (2.0f * e), -hy / (2.0f * e), 1.0f});
            float r, g, b;
            shade(N, material(u, v), ao, r, g, b);
            PixelARGB p;
            p.setARGB((uint8)(jlimit(0.0f, 1.0f, a) * 255.0f + 0.5f), to8(r), to8(g), to8(b));
            p.premultiply();
            *reinterpret_cast<PixelARGB *>(bd.getPixelPointer(x, y)) = p;
        }
    };
    /* the rows shared out over the cores (a large knob alone is a few hundred thousand pixels at 8K) */
    const int cores = jlimit(1, 16, (int)std::thread::hardware_concurrency());
    if (n * n < 1500 || cores == 1)
        rows(0, n);
    else {
        std::vector<std::thread> th;
        for (int k = 0; k < cores; k++)
            th.emplace_back(rows, n * k / cores, n * (k + 1) / cores);
        for (auto &t : th)
            t.join();
    }
    return im;
}

inline float segDist(float u, float v, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay, t = jlimit(0.0f, 1.0f, ((u - ax) * dx + (v - ay) * dy) / (dx * dx + dy * dy + 1e-9f));
    float px = ax + t * dx - u, py = ay + t * dy - v;
    return std::sqrt(px * px + py * py);
}

/* machined aluminium: knurl, turned edge, anodised face, engraved pointer */
void aluCap(Graphics &g, Point<float> c, float R, float ang, KS style, Random &rnd)
{
    const Alu al = aluOf(style);
    const float sc = physicalScale(g), rpx = R * sc;
    const int ss = rpx < 40.0f ? 2 : 1;
    const int px = jmax(8, (int)std::lround(rpx * (float)ss));
    const float rF = 0.70f, rB = 0.82f;
    const int knurls = jlimit(28, 96, (int)(rpx * 1.5f)) & ~1;
    const float tint = rnd.nextFloat() * 0.06f - 0.03f, rough = 0.22f + 0.12f * rnd.nextFloat(), turn = rnd.nextFloat() * 6.283f;
    const float wear = rnd.nextFloat();
    const float ux = std::sin(ang), uy = -std::cos(ang);   /* the pointer's direction (0 = up) */
    struct Sc {
        float ax, ay, bx, by;
    } scr[3];
    for (auto &s : scr) {                /* a few scratches through the anodising */
        float a = rnd.nextFloat() * 6.283f, rr = rnd.nextFloat() * rF * 0.8f, b = rnd.nextFloat() * 6.283f, len = 0.08f + 0.25f * rnd.nextFloat();
        s = {std::cos(a) * rr, std::sin(a) * rr, std::cos(a) * rr + std::cos(b) * len, std::sin(a) * rr + std::sin(b) * len};
    }
    auto height = [&](float u, float v, float &ao) {
        const float r = std::sqrt(u * u + v * v), th = std::atan2(v, u) - ang + turn;
        if (r < rF) {
            float h = 1.0f + 0.05f * (1.0f - r * r / (rF * rF));   /* (a whisper of a dome: the lamp sits in it) */
            float d = segDist(u, v, ux * rF * 0.30f, uy * rF * 0.30f, ux * rF * 0.93f, uy * rF * 0.93f);
            float w = rF * 0.055f;
            if (d < w * 1.6f) {          /* the engraving: a V-groove */
                float k = 1.0f - sstep(w * 0.6f, w * 1.6f, d);
                h -= 0.035f * k;
                ao *= 1.0f - 0.25f * k;
            }
            return h;
        }
        if (r < rB)                      /* the turned edge, a polished chamfer */
            return 1.0f - 0.16f * (r - rF) / (rB - rF);
        float t = (r - rB) / (1.0f - rB);
        float base = 0.84f - 0.18f * t - 0.7f * std::pow(sstep(0.8f, 1.0f, t), 2.0f);   /* (rounding off at the rim) */
        float a1 = std::sin((float)knurls * 0.5f * th + 26.0f * r), a2 = std::sin((float)knurls * 0.5f * th - 26.0f * r);
        float k = std::fabs(a1) * std::fabs(a2);   /* the diamonds */
        ao *= 0.45f + 0.55f * std::sqrt(k);
        return base + 0.06f * std::sqrt(k);
    };
    const Colour fc = al.face;
    /* CLEAR: chrome that mirrors the neon round it - a black glossy skirt, a polished chrome bezel, a spun face */
    const bool cc = clearCase();
    const Colour envC = cc && inkSlot >= 0 ? Colours::white.interpolatedWith(caseTint(inkSlot), 0.35f) : Colours::white;
    const float er = envC.getFloatRed(), eg = envC.getFloatGreen(), eb = envC.getFloatBlue();
    auto material = [&](float u, float v) -> Mat {
        const float r = std::sqrt(u * u + v * v);
        const float m = 0.72f + tint;
        if (cc && r >= rB)               /* the skirt: black, glossy */
            return {0.10f * er + 0.04f, 0.10f * eg + 0.04f, 0.10f * eb + 0.04f, 1.0f, 0.12f, 1.0f};
        if (cc && r >= rF)               /* the bezel: polished chrome, the room in colour */
            return {0.95f * er, 0.95f * eg, 0.95f * eb, 1.0f, 0.04f, 1.0f};
        if (r >= rF)
            return {m, m * 0.995f, m * 0.98f, 1.0f, r < rB ? 0.06f : rough, 1.0f};
        float d = segDist(u, v, ux * rF * 0.30f, uy * rF * 0.30f, ux * rF * 0.93f, uy * rF * 0.93f);
        if (d < rF * 0.05f)              /* the paint in the groove (a little worn off at the tip) */
            return {al.line.getFloatRed(), al.line.getFloatGreen() * (r > rF * 0.85f ? 0.9f : 1.0f), al.line.getFloatBlue(), 0.0f, 0.45f, 0.25f};
        for (int i = 0; i < (wear > 0.5f ? 2 : 1); i++)   /* a scratch or two: bare metal shows, faintly */
            if (segDist(u, v, scr[i].ax, scr[i].ay, scr[i].bx, scr[i].by) < 0.004f)
                return {0.42f, 0.42f, 0.41f, 1.0f, 0.3f, 0.6f};
        /* anodised and spun: the dye over turned metal - a coloured satin with the lathe's bow-tie of light */
        Mat f{fc.getFloatRed() * 1.25f * er + 0.015f, fc.getFloatGreen() * 1.25f * eg + 0.015f, fc.getFloatBlue() * 1.25f * eb + 0.015f, 1.0f,
              (cc ? 0.26f : 0.42f) + 0.08f * wear, 0.7f};
        f.aniso = 0.55f;
        f.phi = std::atan2(v, u);
        return f;
    };
    auto cover = [&](float u, float v) { return jlimit(0.0f, 1.0f, (1.0f - std::sqrt(u * u + v * v)) * (float)px + 0.5f); };
    softShadow(g, c, R * 0.92f, R * 1.42f, 0.6f, {R * 0.11f, R * 0.18f});
    softShadow(g, c, R * 0.98f, R * 1.07f, 0.9f, {R * 0.02f, R * 0.04f});
    Image im = renderCap(1.0f, px, height, material, cover);
    Graphics::ScopedSaveState st(g);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(im, Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
}

/* soft rubber: a matt dome, ribs round its side, a bone dot */
void rubberCap(Graphics &g, Point<float> c, float R, float ang, Random &rnd)
{
    const float sc = physicalScale(g), rpx = R * sc;
    const int ss = rpx < 40.0f ? 2 : 1;
    const int px = jmax(8, (int)std::lround(rpx * (float)ss));
    const int ribs = jlimit(16, 40, (int)(rpx * 1.2f));
    const float shade0 = 0.085f + 0.02f * rnd.nextFloat();
    const float dx = std::sin(ang) * 0.6f, dy = -std::cos(ang) * 0.6f, ds = 0.17f;
    auto height = [&](float u, float v, float &ao) {
        const float r = std::sqrt(u * u + v * v), th = std::atan2(v, u) - ang;
        if (r < 0.78f) {
            float h = 1.0f - 0.18f * r * r;
            float dd = std::sqrt((u - dx) * (u - dx) + (v - dy) * (v - dy));
            if (dd < ds)                 /* the dot: a little proud of the rubber */
                h += 0.012f * (1.0f - sstep(ds * 0.7f, ds, dd));
            return h;
        }
        float t = (r - 0.78f) / 0.22f;
        float rib = std::cos((float)ribs * th);
        ao *= 0.7f + 0.3f * (0.5f + 0.5f * rib);
        return 0.89f - 0.25f * t - 0.6f * std::pow(sstep(0.7f, 1.0f, t), 2.0f) + 0.03f * rib;
    };
    auto material = [&](float u, float v) -> Mat {
        float dd = std::sqrt((u - dx) * (u - dx) + (v - dy) * (v - dy));
        if (dd < ds)
            return {0.84f, 0.80f, 0.70f, 0.0f, 0.5f, 0.2f};
        return {shade0, shade0, shade0 * 0.98f, 0.0f, 0.7f, 0.12f};
    };
    auto cover = [&](float u, float v) { return jlimit(0.0f, 1.0f, (1.0f - std::sqrt(u * u + v * v)) * (float)px + 0.5f); };
    softShadow(g, c, R * 0.9f, R * 1.4f, 0.55f, {R * 0.1f, R * 0.17f});
    softShadow(g, c, R * 0.97f, R * 1.06f, 0.85f, {R * 0.02f, R * 0.04f});
    Image im = renderCap(1.0f, px, height, material, cover);
    Graphics::ScopedSaveState st(g);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(im, Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
}

/* bakelite chicken-head: its shape drawn, blurred into a rounded height, lit as glossy plastic; a bone inlay */
void chickenCap(Graphics &g, Point<float> c, float R, float ang, Random &rnd)
{
    const float sc = physicalScale(g), rpx = R * sc;
    const int ss = rpx < 40.0f ? 2 : 1;
    const int px = jmax(8, (int)std::lround(rpx * (float)ss));
    const float half = 1.12f;
    const int n = (int)std::ceil(half * 2.0f * (float)px);
    /* the head's outline, as a mask (pointing up, then turned) */
    Image mask(Image::SingleChannel, n, n, true);
    {
        Graphics mg(mask);
        const float cx = (float)n * 0.5f, cy = (float)n * 0.5f, k = (float)px;
        Path body;
        body.startNewSubPath(cx, cy - k * 1.02f);
        body.cubicTo(cx + k * 0.22f, cy - k * 0.9f, cx + k * 0.6f, cy - k * 0.1f, cx + k * 0.6f, cy + k * 0.3f);
        body.cubicTo(cx + k * 0.6f, cy + k * 0.76f, cx - k * 0.6f, cy + k * 0.76f, cx - k * 0.6f, cy + k * 0.3f);
        body.cubicTo(cx - k * 0.6f, cy - k * 0.1f, cx - k * 0.22f, cy - k * 0.9f, cx, cy - k * 1.02f);
        body.closeSubPath();
        body.applyTransform(AffineTransform::rotation(ang, cx, cy));
        mg.setColour(Colours::white);
        mg.fillPath(body);
    }
    /* its height: the mask blurred (a rounded body), three box passes */
    std::vector<float> hm((size_t)(n * n)), tmp((size_t)(n * n));
    {
        Image::BitmapData md(mask, Image::BitmapData::readOnly);
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
                hm[(size_t)(y * n + x)] = (float)*md.getPixelPointer(x, y) / 255.0f;
    }
    const int rad = jmax(1, (int)((float)px * 0.12f));
    for (int pass = 0; pass < 3; pass++) {
        for (int y = 0; y < n; y++) {
            float acc = 0.0f;
            for (int x = -rad; x <= rad; x++)
                acc += hm[(size_t)(y * n + jlimit(0, n - 1, x))];
            for (int x = 0; x < n; x++) {
                tmp[(size_t)(y * n + x)] = acc / (float)(2 * rad + 1);
                acc += hm[(size_t)(y * n + jmin(n - 1, x + rad + 1))] - hm[(size_t)(y * n + jmax(0, x - rad))];
            }
        }
        for (int x = 0; x < n; x++) {
            float acc = 0.0f;
            for (int y = -rad; y <= rad; y++)
                acc += tmp[(size_t)(jlimit(0, n - 1, y) * n + x)];
            for (int y = 0; y < n; y++) {
                hm[(size_t)(y * n + x)] = acc / (float)(2 * rad + 1);
                acc += tmp[(size_t)(jmin(n - 1, y + rad + 1) * n + x)] - tmp[(size_t)(jmax(0, y - rad) * n + x)];
            }
        }
    }
    Image::BitmapData mdr(mask, Image::BitmapData::readOnly);
    auto sample = [&](float u, float v) {    /* (bilinear in the blurred height) */
        float fx = (u + half) * (float)px - 0.5f, fy = (v + half) * (float)px - 0.5f;
        int x0 = jlimit(0, n - 2, (int)std::floor(fx)), y0 = jlimit(0, n - 2, (int)std::floor(fy));
        float tx = jlimit(0.0f, 1.0f, fx - (float)x0), ty = jlimit(0.0f, 1.0f, fy - (float)y0);
        auto at = [&](int x, int y) { return hm[(size_t)(y * n + x)]; };
        return (at(x0, y0) * (1 - tx) + at(x0 + 1, y0) * tx) * (1 - ty) + (at(x0, y0 + 1) * (1 - tx) + at(x0 + 1, y0 + 1) * tx) * ty;
    };
    const float ix = std::sin(ang), iy = -std::cos(ang);
    const float tone = 0.9f + 0.2f * rnd.nextFloat();
    auto height = [&](float u, float v, float &ao) {
        const float r = std::sqrt(u * u + v * v);
        float boss = r < 0.66f ? 0.32f - 0.12f * sstep(0.56f, 0.66f, r) : 0.0f;
        float head = std::sqrt(jmax(0.0f, sample(u, v))) * 0.8f;
        float d = segDist(u, v, ix * 0.18f, iy * 0.18f, ix * 0.86f, iy * 0.86f);
        if (d < 0.07f)                   /* the inlay sits a hair below the surface */
            head -= 0.012f * (1.0f - sstep(0.03f, 0.07f, d));
        return jmax(boss, head) + 0.0f * ao;
    };
    auto material = [&](float u, float v) -> Mat {
        float d = segDist(u, v, ix * 0.18f, iy * 0.18f, ix * 0.86f, iy * 0.86f);
        if (d < 0.045f && sample(u, v) > 0.5f)
            return {0.86f, 0.82f, 0.72f, 0.0f, 0.35f, 0.3f};
        return {0.17f * tone, 0.085f * tone, 0.05f * tone, 0.0f, 0.09f, 1.0f};
    };
    auto cover = [&](float u, float v) {
        const float r = std::sqrt(u * u + v * v);
        float boss = jlimit(0.0f, 1.0f, (0.66f - r) * (float)px + 0.5f);
        float fx = (u + half) * (float)px, fy = (v + half) * (float)px;
        int x = jlimit(0, n - 1, (int)fx), y = jlimit(0, n - 1, (int)fy);
        float m = (float)*mdr.getPixelPointer(x, y) / 255.0f;
        return jmax(boss, m);
    };
    softShadow(g, c, R * 0.6f, R * 1.25f, 0.55f, {R * 0.1f, R * 0.16f});
    Image im = renderCap(half, px, height, material, cover);
    Graphics::ScopedSaveState st(g);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(im, Rectangle<float>(R * 2.0f * half, R * 2.0f * half).withCentre(c));
}

/* neon plastic (CLEAR): a moulded cap - a fine-ribbed skirt, a seam, a gently domed top, a white printed line; glossy,
   each one handled differently (a thumb's polish, grime in the ribs, its colour a shade off its neighbours') */
void plasticCap(Graphics &g, Point<float> c, float R, float ang, Colour col, Random &rnd)
{
    const float sc = physicalScale(g), rpx = R * sc;
    const int ss = rpx < 40.0f ? 2 : 1;
    const int px = jmax(8, (int)std::lround(rpx * (float)ss));
    const int ribs = jlimit(36, 120, (int)(rpx * 2.2f)) & ~1;   /* (the fine fluting of a cheap moulded knob) */
    const float rT = 0.64f, rS = 0.69f;
    const float shadeK = 0.94f + 0.08f * rnd.nextFloat();
    const float cr = col.getFloatRed() * shadeK, cg = col.getFloatGreen() * shadeK, cb = col.getFloatBlue() * shadeK;
    const float tx = (rnd.nextFloat() - 0.5f) * 0.6f, ty = (rnd.nextFloat() - 0.5f) * 0.6f, grime = 0.2f + 0.6f * rnd.nextFloat();
    const float ux = std::sin(ang), uy = -std::cos(ang);
    auto height = [&](float u, float v, float &ao) {
        const float r = std::sqrt(u * u + v * v), th = std::atan2(v, u);
        if (r < rT)
            return 1.0f + 0.13f * (1.0f - r * r / (rT * rT));            /* a low dome: the lamp sits in it */
        if (r < rS) {                                                     /* the seam: a small groove */
            ao *= 0.75f;
            return 0.97f - 0.04f * std::sin((r - rT) / (rS - rT) * 3.1416f);
        }
        const float t = (r - rS) / (1.0f - rS);
        const float rib = 0.5f + 0.5f * std::cos((float)ribs * th);
        ao *= 0.62f + 0.38f * rib;
        return 0.96f - 0.42f * t - 0.5f * std::pow(sstep(0.8f, 1.0f, t), 2.0f) + 0.03f * rib;   /* a cone */
    };
    auto material = [&](float u, float v) -> Mat {
        const float r = std::sqrt(u * u + v * v);
        if (r < rT) {
            const float d = segDist(u, v, ux * rT * 0.18f, uy * rT * 0.18f, ux * rT * 0.92f, uy * rT * 0.92f);
            if (d < rT * 0.055f)         /* the printed line */
                return {0.93f, 0.93f, 0.90f, 0.0f, 0.35f, 0.5f};
            const float dn = std::fmod(std::fabs(std::sin(u * 127.1f + v * 311.7f) * 43758.5f), 1.0f);
            if (dn < 0.006f + grime * 0.006f)   /* dust on the top */
                return {0.55f, 0.55f, 0.52f, 0.0f, 0.9f, 0.05f};
            const float th = std::exp(-((u - tx) * (u - tx) + (v - ty) * (v - ty)) / 0.10f);   /* a thumb's polish */
            return {0.44f + cr * 0.5f, 0.45f + cg * 0.5f, 0.47f + cb * 0.5f, 1.0f, 0.18f - 0.06f * th, 1.0f};   /* glossy, nearly gunmetal: the room in it */
        }
        if (r > rS) {                    /* grime settled between the ribs */
            const float th = std::atan2(v, u);
            const float rib = 0.5f + 0.5f * std::cos((float)ribs * th);
            const float n = std::fmod(std::fabs(std::sin(th * 91.7f + r * 37.0f) * 4375.5f), 1.0f);
            if (rib < 0.25f && n < grime * 0.6f)
                return {cr * 0.45f, cg * 0.45f, cb * 0.45f, 0.0f, 0.6f, 0.2f};
        }
        return {0.66f + cr * 0.4f, 0.67f + cg * 0.4f, 0.69f + cb * 0.4f, 1.0f, 0.22f, 1.0f};   /* the fluting: a silvery shimmer */
    };
    auto cover = [&](float u, float v) { return jlimit(0.0f, 1.0f, (1.0f - std::sqrt(u * u + v * v)) * (float)px + 0.5f); };
    softShadow(g, c, R * 0.95f, R * 1.22f, 0.40f, {R * 0.06f, R * 0.09f});   /* (it stands on the plastic: a short shadow) */
    Image im = renderCap(1.0f, px, height, material, cover);
    {                                    /* neon plastic glows a little where its rim is thin */
        Image::BitmapData bd(im, Image::BitmapData::readWrite);
        const int n = im.getWidth();
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                const float u = ((float)x + 0.5f) / (float)px - 1.0f, v = ((float)y + 0.5f) / (float)px - 1.0f;
                const float r = std::sqrt(u * u + v * v);
                if (r < 0.88f || r > 1.0f)
                    continue;
                auto *p = reinterpret_cast<PixelARGB *>(bd.getPixelPointer(x, y));
                const float k = 0.35f * sstep(0.88f, 0.98f, r) * (float)p->getAlpha() / 255.0f;
                p->setARGB(p->getAlpha(), (uint8)jmin(255, (int)p->getRed() + (int)(k * cr * 255.0f)),
                           (uint8)jmin(255, (int)p->getGreen() + (int)(k * cg * 255.0f)), (uint8)jmin(255, (int)p->getBlue() + (int)(k * cb * 255.0f)));
            }
    }
    Graphics::ScopedSaveState st(g);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(im, Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
}
} // namespace

void drawKnob(Graphics &g, Rectangle<float> r, float pos, KS style, bool bipolar, bool ticks, bool choice, uint32 seed)
{
    const float d = jmin(r.getWidth(), r.getHeight());
    const Point<float> c = r.getCentre();
    const float a0 = -2.42f, a1 = 2.42f, ang = a0 + jlimit(0.0f, 1.0f, pos) * (a1 - a0);
    Random rnd((int64)seed * 7919 + (int64)(c.x * 97.0f + c.y * 31.0f));
    if (ticks)
        knobScale(g, c, d, a0, a1, bipolar, rnd);
    if (clearCase() && !choice) {
        /* the cheap black moulded knobs of an old bass machine: fluted cone, flat top, a white line, a satin sheen */
        aluCap(g, c, d * 0.5f * (ticks ? 0.72f : 0.84f) * (style == KS::light ? 0.9f : 1.0f), ang, style, rnd);
        return;
    }
    if (false) {
        const Colour grey = style == KS::blue ? Colour(0xffe4e8ec) : style == KS::slate ? Colour(0xff9a9ea6) : style == KS::red ? Colour(0xff7a7e86)
                         : Colour(0xff45484f);
        plasticCap(g, c, d * 0.5f * (ticks ? 0.72f : 0.84f) * (style == KS::light ? 0.92f : 1.0f), ang, grey, rnd);
        return;
    }
    {                                    /* the panel under it: rubbed to a dull shine by the fingers */
        const float R = d * 0.5f * (ticks ? 0.72f : 0.84f);
        ColourGradient rg(Colour(0xff5a5852).withAlpha(0.0f), c.x, c.y, Colour(0xff5a5852).withAlpha(0.0f), c.x + R * 1.45f, c.y, true);
        rg.addColour(0.72, Colour(0xff5a5852).withAlpha(0.12f));
        g.setGradientFill(rg);
        g.fillEllipse(Rectangle<float>(R * 2.9f, R * 2.9f).withCentre(c));
    }
    const float R = d * 0.5f * (ticks ? 0.72f : 0.84f);
    if (choice)
        chickenCap(g, c, R * 0.95f, ang, rnd);
    else if (style == KS::light)
        rubberCap(g, c, R * 0.92f, ang, rnd);
    else
        aluCap(g, c, R, ang, style, rnd);
}

/* a fader: a slot in the panel with its scale, a cap of black ribbed plastic with a bone line across */
void drawFader(Graphics &g, Rectangle<float> r, float pos, uint32 seed)
{
    Random rnd((int64)seed * 104729 + 17);
    const float cx = r.getCentreX(), capH = jmin(16.0f, r.getHeight() * 0.22f), capW = jmin(r.getWidth() * 0.62f, 22.0f);
    const float y0 = r.getY() + capH * 0.5f, y1 = r.getBottom() - capH * 0.5f;
    for (int i = 0; i <= 10; i++) {      /* the scale beside the slot */
        float y = y1 - (y1 - y0) * (float)i / 10.0f;
        float len = (i % 5 == 0) ? 0.30f : 0.18f;
        g.setColour(ink().withAlpha(0.5f + 0.4f * rnd.nextFloat()));
        g.drawLine(cx - capW * (0.5f + len), y, cx - capW * 0.5f - 1.0f, y, 1.0f);
        g.drawLine(cx + capW * 0.5f + 1.0f, y, cx + capW * (0.5f + len), y, 1.0f);
    }
    auto slot = Rectangle<float>(3.2f, y1 - y0 + 6.0f).withCentre({cx, (y0 + y1) * 0.5f});
    g.setColour(Colour(0xff050505));
    g.fillRoundedRectangle(slot, 1.6f);
    g.setColour(Colours::white.withAlpha(0.10f));   /* its lower lip catches the light */
    g.drawLine(slot.getX(), slot.getBottom(), slot.getRight(), slot.getBottom(), 0.8f);
    const float y = y1 - (y1 - y0) * jlimit(0.0f, 1.0f, pos);
    auto cap = Rectangle<float>(capW, capH).withCentre({cx, y});
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(cap.translated(capW * 0.1f, capH * 0.28f).expanded(1.0f), 2.5f);
    const Colour pl = Colour(0xff1c1c1c).withMultipliedBrightness(0.9f + 0.2f * rnd.nextFloat());
    g.setGradientFill(ColourGradient(pl.brighter(0.6f), cap.getX(), cap.getY(), pl.darker(0.4f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle(cap, 2.5f);
    for (int k = 1; k < 6; k++) {        /* the ribs across it */
        float yy = cap.getY() + cap.getHeight() * (float)k / 6.0f;
        g.setColour(Colours::black.withAlpha(0.55f));
        g.drawLine(cap.getX() + 2.0f, yy, cap.getRight() - 2.0f, yy, 0.9f);
        g.setColour(Colours::white.withAlpha(0.09f));
        g.drawLine(cap.getX() + 2.0f, yy + 0.8f, cap.getRight() - 2.0f, yy + 0.8f, 0.6f);
    }
    g.setColour(BONE.withAlpha(0.92f));  /* the line across its middle */
    g.fillRect(Rectangle<float>(capW - 4.0f, 1.6f).withCentre(cap.getCentre()));
    g.setColour(Colours::white.withAlpha(0.18f));   /* the lamp on its top edge */
    g.drawLine(cap.getX() + 2.5f, cap.getY() + 0.6f, cap.getRight() - 2.5f, cap.getY() + 0.6f, 0.9f);
}

/* ------------------------------------------------------------------------------------ switches --- */
/* ------------------------------------------------------------------------------- the toggles --- */
/* The toggle switches of HEXENKESSEL (1.9.2): traced, not drawn - a washer, a hex nut with its corners turned off, a
   threaded bushing and a polished chrome bat, each a distance field; the switch marched pixel by pixel (four rays a
   pixel), lit by a soft box and mirroring a room with windows, its soft shadow on the panel. */
namespace tg
{
struct V3 {
    float x, y, z;
};
inline V3 norm3(V3 v)
{
    float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return l > 0.0f ? V3{v.x / l, v.y / l, v.z / l} : V3{0, 0, 1};
}
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float clamp01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
inline float smooth(float a, float b, float x)
{
    float t = clamp01((x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
const V3 L = norm3({-0.55f, -0.75f, 0.95f});          /* the key light, from the upper left */
const V3 H = norm3({L.x, L.y, L.z + 1.0f});           /* (halfway to the eye, straight above) */
const V3 LAMP = norm3({0.62f, -0.5f, 0.75f});         /* the lamp, upper right */
inline void put(juce::Image::BitmapData &bd, int x, int y, float r, float g, float b, float a)
{
    bd.setPixelColour(x, y, juce::Colour::fromFloatRGBA(clamp01(r), clamp01(g), clamp01(b), clamp01(a)));
}
/* the rows shared out over the cores */
void tgRows(int rows, const std::function<void(int)> &row)
{
    const int cores = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    if (rows < 16 || cores == 1) {
        for (int y = 0; y < rows; ++y)
            row(y);
        return;
    }
    std::vector<std::thread> th;
    for (int k = 0; k < cores; ++k)
        th.emplace_back([&, k] {
            for (int y = rows * k / cores; y < rows * (k + 1) / cores; ++y)
                row(y);
        });
    for (auto &t : th)
        t.join();
}
struct TgScene {
    V3 a, b;          /* the lever's base and tip */
    float nutRot = 0.0f;
    V3 panel{0.45f, 0.33f, 0.06f};
};
inline V3 v3(float x, float y, float z) { return {x, y, z}; }
inline V3 sub3(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 add3(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 mul3(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float len3(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float len2(float x, float y) { return std::sqrt(x * x + y * y); }
/* a hexagon (2D, apothem r) */
inline float sdHex(float px, float py, float r)
{
    const float kx = -0.866025404f, ky = 0.5f, kz = 0.577350269f;
    px = std::fabs(px), py = std::fabs(py);
    float d = 2.0f * std::min(kx * px + ky * py, 0.0f);
    px -= d * kx, py -= d * ky;
    px -= juce::jlimit(-kz * r, kz * r, px);
    py -= r;
    return len2(px, py) * (py > 0.0f ? 1.0f : -1.0f);
}
/* a cone with rounded ends between a (radius r1) and b (radius r2) */
inline float sdRoundCone(V3 p, V3 a, V3 b, float r1, float r2)
{
    V3 ba = sub3(b, a);
    float l2 = dot3(ba, ba), rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1.0f / l2;
    V3 pa = sub3(p, a);
    float y = dot3(pa, ba), z = y - l2;
    V3 xv = sub3(mul3(pa, l2), mul3(ba, y));
    float x2 = dot3(xv, xv), y2 = y * y * l2, z2 = z * z * l2;
    float k = (rr > 0 ? 1.0f : -1.0f) * rr * rr * x2;
    if ((z > 0 ? 1.0f : -1.0f) * a2 * z2 > k)
        return std::sqrt(x2 + z2) * il2 - r2;
    if ((y > 0 ? 1.0f : -1.0f) * a2 * y2 < k)
        return std::sqrt(x2 + y2) * il2 - r1;
    return (std::sqrt(x2 * a2 * il2) + y * rr) * il2 - r1;
}
/* an upright cylinder from z0 to z1, its edges rounded by e */
inline float sdCyl(V3 p, float r, float z0, float z1, float e)
{
    float dx = len2(p.x, p.y) - (r - e), dz = std::fabs(p.z - (z0 + z1) * 0.5f) - ((z1 - z0) * 0.5f - e);
    return std::min(std::max(dx, dz), 0.0f) + len2(std::max(dx, 0.0f), std::max(dz, 0.0f)) - e;
}
constexpr float NUT_Z0 = 0.5f, NUT_Z1 = 3.1f, BUSH_Z1 = 6.0f;
/* the scene: its distance, and which part (1 washer, 2 nut, 3 bushing, 4 lever) */
inline float tgMap(const TgScene &s, V3 p, int &id)
{
    float best = 1e9f;
    /* the washer */
    float dw = sdCyl(p, 7.7f, 0.0f, NUT_Z0, 0.15f);
    if (dw < best)
        best = dw, id = 1;
    /* the nut: a hexagon, its top corners turned off round */
    float cr = std::cos(s.nutRot), sr = std::sin(s.nutRot);
    float hx = p.x * cr - p.y * sr, hy = p.x * sr + p.y * cr;
    float dh = sdHex(hx, hy, 6.4f);
    float dz = std::fabs(p.z - (NUT_Z0 + NUT_Z1) * 0.5f) - (NUT_Z1 - NUT_Z0) * 0.5f;
    float dn = std::max(dh, dz);
    float turned = len2(p.x, p.y) + (p.z - NUT_Z1 + 0.6f) * 1.1f - 7.35f;     /* (the chamfer: a cone, the corners only) */
    dn = std::max(dn, turned);
    if (dn < best)
        best = dn, id = 2;
    /* the bushing: threads round it, a turned rim on top */
    if (p.z > NUT_Z1 - 0.5f) {
        float thread = 0.22f * std::fabs(std::sin((p.z + std::atan2(p.y, p.x) * 0.09f) * 9.0f));
        float db = sdCyl(p, 4.3f - thread, NUT_Z1 - 0.5f, BUSH_Z1, 0.35f);
        if (db < best)
            best = db, id = 3;
    }
    /* the lever: a collar in the bushing, then the bat - thin at its foot, full at its rounded head */
    float dl = std::min(sdRoundCone(p, s.a, add3(s.a, mul3(sub3(s.b, s.a), 0.10f)), 2.35f, 2.2f),
                        sdRoundCone(p, add3(s.a, mul3(sub3(s.b, s.a), 0.08f)), s.b, 1.25f, 1.95f));
    if (dl < best)
        best = dl, id = 4;
    return best;
}
inline float tgDist(const TgScene &s, V3 p)
{
    int id;
    return tgMap(s, p, id);
}
inline V3 tgNormal(const TgScene &s, V3 p)
{
    const float e = 0.02f;
    return norm3({tgDist(s, add3(p, v3(e, 0, 0))) - tgDist(s, sub3(p, v3(e, 0, 0))),
                  tgDist(s, add3(p, v3(0, e, 0))) - tgDist(s, sub3(p, v3(0, e, 0))),
                  tgDist(s, add3(p, v3(0, 0, e))) - tgDist(s, sub3(p, v3(0, 0, e)))});
}
/* a soft shadow towards a light */
inline float tgShadow(const TgScene &s, V3 p, V3 l)
{
    float res = 1.0f, t = 0.05f;
    for (int i = 0; i < 40 && t < 30.0f; ++i) {
        float h = tgDist(s, add3(p, mul3(l, t)));
        res = std::min(res, 7.0f * h / t);
        if (res < 0.01f)
            return 0.0f;
        t += juce::jlimit(0.08f, 1.2f, h);
    }
    return clamp01(res);
}
/* the room the chrome reflects: the key light's soft box upper left, the lamp upper right, a window strip, the
 * ceiling's dim grey; below the horizon the panel's colour */
inline V3 tgEnv(const TgScene &s, V3 r)
{
    /* the room, as chrome shows it: mostly dark, with bright things in it. Below the horizon the panel (its colour,
     * darkened in the metal); round the horizon the walls - dark, with a big window upper left and a smaller one to
     * the right; above, a large soft box over the desk and the lamp. Hard, bright edges against the dark: chrome. */
    float az = std::atan2(r.y, r.x);
    auto win = [&](float centre, float width, float zlo, float zhi) {
        float d = std::fabs(std::remainder(az - centre, 6.2831853f));
        return smooth(width, width * 0.8f, d) * smooth(zlo - 0.05f, zlo + 0.02f, r.z) * (1.0f - smooth(zhi - 0.02f, zhi + 0.05f, r.z));
    };
    if (r.z < 0.0f) {
        /* the panel in the metal: dark close by (the switch's own shadow, the grime round it), lighter and more its
         * colour further off, towards the horizon */
        float far = smooth(-0.9f, -0.05f, r.z);
        V3 pc = add3(mul3(s.panel, 0.12f + 0.45f * far), v3(0.05f + 0.1f * far, 0.05f + 0.1f * far, 0.055f + 0.1f * far));
        float edge = 0.6f * std::exp(-std::fabs(r.z) * 12.0f) * (0.5f + win(-2.25f, 0.9f, -1.0f, 1.0f));
        return add3(pc, v3(edge, edge * 0.97f, edge * 0.9f));
    }
    float v = 0.30f + 0.12f * clamp01(-std::cos(az + 0.8f)) - 0.12f * r.z;   /* (a lit room: grey walls, lighter towards the key light) */
    v += 1.7f * win(-2.25f, 0.55f, 0.02f, 0.55f);                          /* the big window, upper left */
    v += 0.9f * win(-0.55f, 0.22f, 0.05f, 0.35f);                          /* a small one, upper right */
    v += 0.35f * win(1.6f, 0.9f, 0.0f, 0.18f);                             /* a pale wall behind you */
    float box = smooth(0.80f, 0.90f, dot3(r, norm3({-0.25f, -0.3f, 1.0f})));
    v += 1.5f * box;                                                       /* the soft box over the desk */
    v += 3.0f * smooth(0.975f, 0.992f, dot3(r, LAMP));                     /* the lamp */
    return {v * 1.0f, v * 0.99f, v * 1.02f};
}
juce::Image renderToggle(float sc, int position, int positions, int variant, juce::Colour panelUnder)
{
    const float WU = 40.0f, HU = 54.0f;                  /* the picture, in units; the switch at its centre */
    const int SW = juce::jmax(4, (int)std::ceil(WU * sc)), SH = juce::jmax(4, (int)std::ceil(HU * sc));
    juce::Image img(juce::Image::ARGB, SW, SH, true);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    TgScene s;
    s.nutRot = 0.13f + 0.37f * (float)variant;
    s.panel = {panelUnder.getFloatRed(), panelUnder.getFloatGreen(), panelUnder.getFloatBlue()};
    /* the lever: up (-y on the panel), down, or (three positions) straight */
    float lean = positions == 3 ? (position == 0 ? -1.0f : (position == 1 ? 0.0f : 1.0f)) : (position == 0 ? -1.0f : 1.0f);
    const float th = 0.68f * lean + 0.015f * (float)(variant - 1), len = 17.5f;   /* (SOLARIUM: leaning a little more, both ways readable) */
    s.a = v3(0.0f, 0.0f, 5.2f);
    s.b = add3(s.a, v3(0.012f * (float)(variant - 1) * len, std::sin(th) * len, std::cos(th) * len));
    /* the view: from above, a little from the front (a point at height h shows h * 0.5 further up) */
    const V3 rd = norm3({0.0f, -0.1f, -1.0f});   /* (SOLARIUM: seen more from above, so a lever down shows too) */
    const float ZT = 24.0f;
    const V3 Ldir = norm3({-0.4f, -0.5f, 1.25f});      /* (the shadows: from the key light, its broad box higher up) */
    tgRows(SH, [&](int y) {
        for (int x = 0; x < SW; ++x) {
            float accR = 0, accG = 0, accB = 0, cov = 0, shA = 0;
            for (int sy = 0; sy < 2; ++sy)
                for (int sx = 0; sx < 2; ++sx) {
                    float px = ((float)x + 0.25f + 0.5f * (float)sx) / sc - WU * 0.5f;
                    float py = ((float)y + 0.25f + 0.5f * (float)sy) / sc - HU * 0.5f + 5.0f;
                    /* the ray: through the panel point (px, py) at z = 0, from above it along rd */
                    V3 ro = v3(px, py + rd.y / rd.z * ZT, ZT);
                    float t = 0.0f;
                    int id = 0;
                    bool hit = false;
                    /* (quickly past what is far from the switch) */
                    if (len2(px, py) > 26.0f) {
                        continue;
                    }
                    for (int i = 0; i < 90; ++i) {
                        V3 p = add3(ro, mul3(rd, t));
                        if (p.z < -0.01f)
                            break;
                        float d = tgMap(s, p, id);
                        if (d < 0.004f) {
                            hit = true;
                            break;
                        }
                        t += d * 0.9f;
                        if (t > 60.0f)
                            break;
                    }
                    if (!hit) {
                        /* the panel: the switch's shadow on it, soft, darker close to the washer */
                        V3 pp = v3(px, py, 0.0f);
                        float sh = 1.0f - tgShadow(s, add3(pp, v3(0, 0, 0.02f)), Ldir);
                        float ao = std::exp(-std::max(0.0f, len2(px, py) - 7.7f) * 1.1f) * 0.25f;
                        shA += clamp01(sh * 0.55f + ao);
                        continue;
                    }
                    V3 p = add3(ro, mul3(rd, t));
                    V3 n = tgNormal(s, p);
                    V3 v = mul3(rd, -1.0f);
                    V3 r = sub3(rd, mul3(n, 2.0f * dot3(rd, n)));
                    float cosv = clamp01(dot3(n, v));
                    /* the materials: polished chrome (lever), bright nickel (nut), satin (bushing, washer) */
                    float rough = id == 4 ? 0.04f : (id == 2 ? 0.18f : (id == 3 ? 0.35f : 0.5f));
                    V3 base = id == 4 ? v3(0.92f, 0.91f, 0.90f) : (id == 2 ? v3(0.86f, 0.85f, 0.83f) : v3(0.78f, 0.77f, 0.75f));
                    /* (the lever, round and polished, catches the room all round it: what would mirror the panel
                     * right below it mirrors the walls and windows instead - as a chrome bat always looks lit) */
                    V3 rl = r;
                    if (id == 4 && rl.z < 0.0f)
                        rl = norm3({rl.x, rl.y, -rl.z * 0.3f});
                    V3 env = tgEnv(s, rl);
                    /* (rougher metal: the room blurred - a few reflections around the mirror direction) */
                    if (rough > 0.1f) {
                        V3 e2 = tgEnv(s, norm3(add3(rl, v3(rough, 0, 0)))), e3 = tgEnv(s, norm3(add3(rl, v3(-rough, 0, 0)))),
                           e4 = tgEnv(s, norm3(add3(rl, v3(0, rough, 0)))), e5 = tgEnv(s, norm3(add3(rl, v3(0, -rough, rough))));
                        env = mul3(add3(add3(env, e2), add3(add3(e3, e4), e5)), 0.2f);
                    }
                    float fres = 0.6f + 0.4f * std::pow(1.0f - cosv, 5.0f);
                    float shadow = 0.35f + 0.65f * tgShadow(s, add3(p, mul3(n, 0.05f)), Ldir);
                    float diff = clamp01(dot3(n, Ldir)) * shadow;
                    /* occlusion: deep in the nut's corners, in the threads, at the lever's foot */
                    float occ = clamp01(tgDist(s, add3(p, mul3(n, 0.6f))) / 0.6f);
                    occ = 0.45f + 0.55f * occ;
                    /* the threads' grime, the nut's wear; turning marks on the flat faces (fine rings) */
                    float grime = id == 3 ? 0.25f * (1.0f - occ) : 0.0f;
                    if ((id == 1 || id == 2) && n.z > 0.9f) {
                        float rr2 = len2(p.x, p.y);
                        float rings = 0.5f + 0.5f * std::sin(rr2 * 26.0f + 3.0f * std::sin(rr2 * 2.3f + (float)variant));
                        env = mul3(env, 0.82f + 0.3f * rings);
                    }
                    V3 c = v3(base.x * (env.x * fres * (0.75f + 0.25f * shadow) + 0.12f * diff),
                              base.y * (env.y * fres * (0.75f + 0.25f * shadow) + 0.12f * diff),
                              base.z * (env.z * fres * (0.75f + 0.25f * shadow) + 0.12f * diff));
                    c = mul3(c, occ * (1.0f - grime));
                    /* tone: soft roll-off of the hottest highlights (the metal never clips flat white) */
                    auto tone = [](float u) { return u / (1.0f + 0.35f * u); };
                    accR += tone(c.x) * 1.18f;
                    accG += tone(c.y) * 1.18f;
                    accB += tone(c.z) * 1.18f;
                    cov += 1.0f;
                }
            float covA = cov / 4.0f, sa = shA / 4.0f;
            if (cov > 0.0f) {
                float a = covA + sa * (1.0f - covA), k = a > 0.0f ? covA / a : 0.0f;
                put(bd, x, y, accR / cov * k, accG / cov * k, accB / cov * k, a);
            } else if (sa > 0.003f)
                put(bd, x, y, 0.06f, 0.045f, 0.02f, sa);
        }
    });
    return img;
}
} // namespace tg

void drawToggle(Graphics &g, Rectangle<float> r, bool up)
{
    /* the switch's units (HEXENKESSEL's 40 x 54 picture, the switch 5 units above its middle) to this place */
    const float u = jmin(r.getWidth() / 17.0f, r.getHeight() / 28.0f);
    const Point<float> c = r.getCentre().translated(0.0f, -r.getHeight() * 0.07f);   /* (the lever down clears its name) */
    const float sc = u * jlimit(1.0f, 8.0f, (float)g.getInternalContext().getPhysicalPixelScaleFactor());
    const int variant = (int)(((uint32)(c.x * 13.0f) ^ (uint32)(c.y * 7.0f)) % 3u);   /* (the nut turned its own way) */
    /* traced once per size, position and nut, then shared by every switch (tracing each one made opening slow) */
    const int q = jmax(1, (int)std::lround(sc * 256.0f));
    const String key = String(q) + "/" + String(up ? 0 : 1) + "/" + String(variant) + "/" + String::toHexString((int)panelColour().getARGB());
    auto &cache = resources().toggles;
    auto it = cache.find(key);
    if (it == cache.end())
        it = cache.emplace(key, tg::renderToggle((float)q / 256.0f, up ? 0 : 1, 2, variant, panelColour())).first;
    const Image im = it->second;
    Graphics::ScopedSaveState st(g);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(im, Rectangle<float>(c.x - 20.0f * u, c.y - 22.0f * u, 40.0f * u, 54.0f * u));
}

void drawButton(Graphics &g, Rectangle<float> r, bool on, bool down, bool lens)
{
    if (clearCase()) {
        const float d = jmin(r.getWidth(), r.getHeight()) * 0.86f;
        drawClearKey(g, Rectangle<float>(d, d).withCentre(r.getCentre()), d * 0.5f, on, down, (uint32)(r.getX() * 31.0f + r.getY()),
                     inkSlot >= 0 ? caseTint(inkSlot).brighter(0.5f) : Colour(0xffffb02e));
        return;
    }
    const float d = jmin(r.getWidth(), r.getHeight());
    const Point<float> c = r.getCentre();
    const float R = d * 0.5f;
    softShadow(g, c, R * 0.85f, R * 1.25f, 0.55f, {R * 0.08f, R * 0.12f});
    /* the bezel: a machined steel ring, its outer chamfer lit, its inner wall in shadow */
    chamfer(g, c, R * 0.80f, R, Colour(0xff8e897e), 0.55f, 0.8f, 72);
    g.setColour(Colour(0xff0a0a09));
    g.fillEllipse(Rectangle<float>(R * 1.62f, R * 1.62f).withCentre(c));
    const float push = down ? R * 0.05f : 0.0f;
    auto cap = Rectangle<float>(R * 1.42f, R * 1.42f).withCentre(c.translated(push * 0.5f, push));
    const float rc = cap.getWidth() * 0.5f;
    if (lens) {                          /* a translucent lens, lit from inside (amber) or dark */
        Colour body = on ? Colour(0xffffa23a) : Colour(0xff5a4a2c);
        ColourGradient lg(on ? Colour(0xfffff1c8) : Colour(0xff8c7b58), c.x, c.y + push, body.darker(on ? 0.5f : 0.9f), c.x + rc, c.y + push, true);
        lg.addColour(0.55, body);
        g.setGradientFill(lg);
        g.fillEllipse(cap);
        if (on) {                        /* its light spilling over the bezel */
            ColourGradient bloom(Colour(0xffffa23a).withAlpha(0.45f), c.x, c.y, Colour(0xffffa23a).withAlpha(0.0f), c.x + R * 2.0f, c.y, true);
            bloom.addColour(0.4, Colour(0xffffa23a).withAlpha(0.14f));
            g.setGradientFill(bloom);
            g.fillEllipse(Rectangle<float>(R * 4.0f, R * 4.0f).withCentre(c));
        }
        for (float k = 0.3f; k < 0.95f; k += 0.16f) {   /* the lens's moulded rings */
            g.setColour(Colours::white.withAlpha(on ? 0.12f : 0.06f));
            g.drawEllipse(Rectangle<float>(rc * 2.0f * k, rc * 2.0f * k).withCentre(cap.getCentre()), jmax(0.4f, rc * 0.03f));
        }
    } else {                             /* a dished black cap: darker at its upper rim, lit at its lower */
        ColourGradient bg(Colour(0xff0d0d0c), cap.getCentreX() + LX * rc, cap.getCentreY() + LY * rc, Colour(0xff3d3b37),
                          cap.getCentreX() - LX * rc, cap.getCentreY() - LY * rc, false);
        g.setGradientFill(bg);
        g.fillEllipse(cap);
        g.setColour(Colour(0xff1b1a18));
        g.fillEllipse(cap.reduced(rc * 0.14f));
        if (on) {
            g.setColour(Colour(0xffffa23a).withAlpha(0.55f));
            g.drawEllipse(cap.reduced(rc * 0.06f), jmax(1.0f, rc * 0.1f));
        }
    }
    /* the glass of it: a crescent of the light, a hot spot */
    {
        Path cres;
        cres.addCentredArc(cap.getCentreX(), cap.getCentreY(), rc * 0.78f, rc * 0.78f, 0.0f, LANG + MathConstants<float>::halfPi - 0.9f,
                           LANG + MathConstants<float>::halfPi + 0.9f, true);
        g.setColour(Colours::white.withAlpha(lens ? 0.35f : 0.16f));
        g.strokePath(cres, PathStrokeType(jmax(0.6f, rc * 0.1f), PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(Colours::white.withAlpha(lens ? 0.55f : 0.25f));
        g.fillEllipse(Rectangle<float>(rc * 0.22f, rc * 0.16f).withCentre(cap.getCentre() + Point<float>(LX, LY) * rc * 0.55f));
    }
}

void drawDroneKey(Graphics &g, Rectangle<float> r, bool on, bool down)
{
    if (clearCase()) {
        drawPyramidKey(g, r.reduced(3.0f, 4.0f), false, on, down, (uint32)(r.getX() * 31.0f + r.getY()));
        if (on) {                        /* its lamp: a small amber glow at the stud */
            auto c = r.reduced(3.0f, 4.0f).getCentre();
            ColourGradient lg(Colour(0xffffb02e).withAlpha(0.9f), c.x, c.y, Colour(0xffff8a10).withAlpha(0.0f), c.x + 14.0f, c.y, true);
            g.setGradientFill(lg);
            g.fillEllipse(Rectangle<float>(28.0f, 28.0f).withCentre(c));
        }
        return;
    }
    auto b = r.reduced(3.0f);
    const float push = down ? 1.2f : 0.0f;
    /* the well in the panel, the key's shadow in it */
    g.setColour(Colour(0xff050505));
    g.fillRoundedRectangle(b.expanded(1.5f), 5.0f);
    g.setColour(Colours::black.withAlpha(0.7f));
    g.fillRoundedRectangle(b.translated(1.2f, 2.4f - push), 4.0f);
    auto k = b.translated(0.0f, push);
    /* the key: its walls, a chamfer all round (each side lit by its direction), a slightly dished top */
    g.setColour(Colour(0xff121110));
    g.fillRoundedRectangle(k, 4.0f);
    const float ch = jmin(k.getWidth(), k.getHeight()) * 0.09f;
    auto top = k.reduced(ch);
    Path sides[4];
    sides[0].addQuadrilateral(k.getX(), k.getY(), k.getRight(), k.getY(), top.getRight(), top.getY(), top.getX(), top.getY());          /* up */
    sides[1].addQuadrilateral(k.getX(), k.getBottom(), k.getRight(), k.getBottom(), top.getRight(), top.getBottom(), top.getX(), top.getBottom());
    sides[2].addQuadrilateral(k.getX(), k.getY(), k.getX(), k.getBottom(), top.getX(), top.getBottom(), top.getX(), top.getY());     /* left */
    sides[3].addQuadrilateral(k.getRight(), k.getY(), k.getRight(), k.getBottom(), top.getRight(), top.getBottom(), top.getRight(), top.getY());
    const float facing[4] = {-MathConstants<float>::halfPi, MathConstants<float>::halfPi, MathConstants<float>::pi, 0.0f};
    for (int i = 0; i < 4; i++) {
        g.setColour(Colour(0xff2c2b28).withMultipliedBrightness(0.4f + 1.6f * lit(facing[i], 0.7f)));
        g.fillPath(sides[i]);
    }
    ColourGradient tg(Colour(0xff1f1e1c), top.getX(), top.getY(), Colour(0xff34322e), top.getX(), top.getBottom(), false);
    g.setGradientFill(tg);
    g.fillRect(top);
    ColourGradient worn(Colours::white.withAlpha(0.08f), top.getCentreX(), top.getCentreY() + top.getHeight() * 0.1f, Colours::transparentWhite,
                        top.getCentreX() + top.getWidth() * 0.45f, top.getCentreY(), true);
    g.setGradientFill(worn);
    g.fillRect(top);
    /* its window: a little lens, lit while the voice is open */
    auto win = Rectangle<float>(top.getWidth() * 0.26f, top.getHeight() * 0.17f).withCentre({top.getCentreX(), top.getY() + top.getHeight() * 0.2f});
    if (on) {
        ColourGradient bloom(AMBER_LED.withAlpha(0.5f), win.getCentreX(), win.getCentreY(), AMBER_LED.withAlpha(0.0f), win.getCentreX() + win.getWidth() * 1.4f,
                             win.getCentreY(), true);
        g.setGradientFill(bloom);
        g.fillEllipse(win.expanded(win.getWidth() * 0.9f, win.getHeight() * 1.6f));
    }
    g.setColour(Colour(0xff080706));
    g.fillRoundedRectangle(win.expanded(1.0f), 2.0f);
    ColourGradient lg(on ? Colour(0xfffff0c8) : Colour(0xff4a3418), win.getCentreX(), win.getCentreY(), on ? AMBER_LED.darker(0.2f) : Colour(0xff22180a),
                      win.getRight(), win.getCentreY(), true);
    g.setGradientFill(lg);
    g.fillRoundedRectangle(win, 1.5f);
    g.setColour(Colours::white.withAlpha(0.3f));
    g.fillRect(win.withHeight(jmax(0.5f, win.getHeight() * 0.18f)).reduced(win.getWidth() * 0.1f, 0.0f).translated(0.0f, win.getHeight() * 0.12f));
}

void drawLed(Graphics &g, Point<float> c, float r, float level, Colour col)
{
    level = jlimit(0.0f, 1.0f, level);
    /* the bezel, a ring of dull steel */
    chamfer(g, c, r * 1.05f, r * 1.4f, Colour(0xff7d796f), 0.55f, 0.6f, 40);
    /* the lens: dark when off (its colour just visible), a hot core and its colour when lit, the glow around */
    ColourGradient lg(col.interpolatedWith(Colours::white, 0.85f * level).withMultipliedBrightness(0.25f + 0.75f * level), c.x - r * 0.15f, c.y - r * 0.15f,
                      col.darker(2.4f - 1.6f * level), c.x + r, c.y + r, true);
    lg.addColour(0.45, col.darker(2.0f).interpolatedWith(col, level));
    g.setGradientFill(lg);
    g.fillEllipse(Rectangle<float>(r * 2.1f, r * 2.1f).withCentre(c));
    if (level > 0.02f) {
        ColourGradient bloom(col.withAlpha(0.5f * level), c.x, c.y, col.withAlpha(0.0f), c.x + r * 3.6f, c.y, true);
        bloom.addColour(0.35, col.withAlpha(0.18f * level));
        g.setGradientFill(bloom);
        g.fillEllipse(Rectangle<float>(r * 7.2f, r * 7.2f).withCentre(c));
    }
    g.setColour(Colours::white.withAlpha(0.3f + 0.4f * level));
    g.fillEllipse(Rectangle<float>(r * 0.55f, r * 0.4f).withCentre(c + Point<float>(LX, LY) * r * 0.5f));
}

void drawOrbitWell(Graphics &g, Rectangle<float> r)
{
    if (clearCase()) {                   /* a smoked clear dome */
        const float d = jmin(r.getWidth(), r.getHeight());
        auto e = Rectangle<float>(d, d).withCentre(r.getCentre());
        softShadow(g, e.getCentre(), d * 0.45f, d * 0.62f, 0.45f, {d * 0.05f, d * 0.08f});
        g.setGradientFill(ColourGradient(Colour(0xff3a3f52).withAlpha(0.75f), e.getX(), e.getY(), Colour(0xff0c0d14).withAlpha(0.85f), e.getRight(), e.getBottom(), false));
        g.fillEllipse(e);
        g.setColour(Colours::white.withAlpha(0.55f));
        g.drawEllipse(e.reduced(0.7f), 1.2f);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.35f), e.getX(), e.getY(), Colours::white.withAlpha(0.0f), e.getCentreX(), e.getCentreY(), false));
        g.fillEllipse(e.reduced(d * 0.12f).translated(-d * 0.06f, -d * 0.08f));
        return;
    }
    const float d = jmin(r.getWidth(), r.getHeight());
    auto c = Rectangle<float>(d, d).withCentre(r.getCentre()).reduced(d * 0.08f);
    const float R = c.getWidth() * 0.5f;
    const Point<float> m = c.getCentre();
    softShadow(g, m, R * 1.0f, R * 1.14f, 0.55f, {R * 0.04f, R * 0.07f});
    chamfer(g, m, R * 0.96f, R * 1.08f, Colour(0xff8a8579), 0.6f, 0.7f, 96);
    ColourGradient well(Colour(0xff1d1c1a), m.x + LX * R * 0.3f, m.y + LY * R * 0.3f, Colour(0xff050505), m.x + R, m.y, true);
    g.setGradientFill(well);
    g.fillEllipse(c);
    g.setColour(Colour(0xff000000));
    g.drawEllipse(c, jmax(0.6f, R * 0.02f));
    const float tr = R * 0.66f;            /* the track, dotted */
    g.setColour(Colour(0xff6b6555).withAlpha(0.55f));
    for (int k = 0; k < 40; k++) {
        float a = MathConstants<float>::twoPi * (float)k / 40.0f;
        g.fillEllipse(Rectangle<float>(R * 0.035f, R * 0.035f).withCentre({m.x + tr * std::sin(a), m.y - tr * std::cos(a)}));
    }
    g.setColour(Colour(0xff3a3730));       /* the hub */
    g.fillEllipse(Rectangle<float>(R * 0.16f, R * 0.16f).withCentre(m));
    Path rim;                              /* the glass catching light */
    rim.addCentredArc(m.x, m.y, R * 0.92f, R * 0.92f, 0.0f, LANG + MathConstants<float>::halfPi - 1.2f, LANG + MathConstants<float>::halfPi + 1.2f, true);
    g.setColour(Colours::white.withAlpha(0.16f));
    g.strokePath(rim, PathStrokeType(R * 0.04f, PathStrokeType::curved, PathStrokeType::rounded));
}

Point<float> orbitLed(Rectangle<float> r, float phase, float *ledR)
{
    const float d = jmin(r.getWidth(), r.getHeight());
    auto c = Rectangle<float>(d, d).withCentre(r.getCentre()).reduced(d * 0.08f);
    const float R = c.getWidth() * 0.5f, tr = R * 0.66f, a = MathConstants<float>::twoPi * phase;
    if (ledR)
        *ledR = R * 0.085f;
    return {c.getCentreX() + tr * std::sin(a), c.getCentreY() - tr * std::cos(a)};
}

/* ORBIT: a black glass well in a steel ring, a faint track, five amber LEDs where the drone's oscillators are on
   their way round (each a fifth of a turn on) */
void drawOrbit(Graphics &g, Rectangle<float> r, float phase)
{
    drawOrbitWell(g, r);
    for (int k = 0; k < 5; k++) {
        float lr = 0.0f;
        auto p = orbitLed(r, phase + 0.2f * (float)k, &lr);
        drawLed(g, p, lr, k == 0 ? 1.0f : 0.72f, ORBIT_LED);
    }
}

/* the light sensor: an old glass dome in a steel ring, milky and yellowed, glowing with what it sees */
void drawDome(Graphics &g, Rectangle<float> r, float level)
{
    level = jlimit(0.0f, 1.0f, level);
    const float d = jmin(r.getWidth(), r.getHeight());
    auto c = Rectangle<float>(d, d).withCentre(r.getCentre()).reduced(d * 0.09f);
    const float R = c.getWidth() * 0.5f;
    const Point<float> m = c.getCentre();
    softShadow(g, m, R * 1.0f, R * 1.16f, 0.6f, {R * 0.04f, R * 0.07f});
    chamfer(g, m, R * 0.97f, R * 1.09f, Colour(0xff8a8579), 0.6f, 0.7f, 96);
    g.setColour(Colour(0xff0e0d0c));
    g.drawEllipse(c, jmax(0.6f, R * 0.015f));
    /* the glass: milk, deeper at the edge (more glass to look through), the light inside warming it */
    Colour milk = Colour(0xffb4aa90).interpolatedWith(Colour(0xffffd590), level);
    ColourGradient gg(milk.brighter(0.35f + 0.3f * level), m.x + LX * R * 0.25f, m.y + LY * R * 0.25f, milk.darker(0.9f - 0.4f * level), m.x + R, m.y, true);
    gg.addColour(0.6, milk.darker(0.1f));
    g.setGradientFill(gg);
    g.fillEllipse(c);
    if (level > 0.03f) {
        ColourGradient in(Colour(0xffffb84a).withAlpha(0.45f * level), m.x, m.y + R * 0.1f, Colour(0xffffb84a).withAlpha(0.0f), m.x + R * 0.8f, m.y, true);
        g.setGradientFill(in);
        g.fillEllipse(c);
    }
    /* the rim: the glass's edge catching light (Fresnel) */
    Path rim;
    rim.addCentredArc(m.x, m.y, R * 0.93f, R * 0.93f, 0.0f, LANG + MathConstants<float>::halfPi - 1.4f, LANG + MathConstants<float>::halfPi + 1.4f, true);
    g.setColour(Colours::white.withAlpha(0.28f));
    g.strokePath(rim, PathStrokeType(R * 0.05f, PathStrokeType::curved, PathStrokeType::rounded));
    Path rim2;
    rim2.addCentredArc(m.x, m.y, R * 0.94f, R * 0.94f, 0.0f, LANG - MathConstants<float>::halfPi - 1.0f, LANG - MathConstants<float>::halfPi + 1.0f, true);
    g.setColour(Colours::white.withAlpha(0.10f));
    g.strokePath(rim2, PathStrokeType(R * 0.03f, PathStrokeType::curved, PathStrokeType::rounded));
    /* the window's reflection, soft, and its hot spot */
    {
        Graphics::ScopedSaveState s(g);
        Path clip;
        clip.addEllipse(c);
        g.reduceClipRegion(clip);
        ColourGradient refl(Colours::white.withAlpha(0.32f), m.x + LX * R * 0.45f, m.y + LY * R * 0.5f, Colours::white.withAlpha(0.0f),
                            m.x + LX * R * 0.45f + R * 0.42f, m.y + LY * R * 0.5f, true);
        g.setGradientFill(refl);
        g.fillEllipse(Rectangle<float>(R * 0.95f, R * 0.6f).withCentre({m.x + LX * R * 0.42f, m.y + LY * R * 0.52f}));
        g.setColour(Colours::white.withAlpha(0.7f));
        g.fillEllipse(Rectangle<float>(R * 0.13f, R * 0.09f).withCentre({m.x + LX * R * 0.5f, m.y + LY * R * 0.58f}));
        /* scratches in the glass, fine as hairs */
        Random rnd((int64)(c.getX() * 11.0f + c.getY()));
        for (int i = 0; i < 26; i++) {
            auto p0 = m + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * R * 1.6f;
            auto p1 = p0 + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * R * 0.6f;
            g.setColour(Colours::white.withAlpha(0.06f + 0.12f * rnd.nextFloat()));
            g.drawLine(Line<float>(p0, p1), jmax(0.3f, R * 0.006f));
        }
    }
}

/* an amber LCD: a steel frame, a glass pane, the backlight warm, a faint dot-matrix grid */
void drawLcd(Graphics &g, Rectangle<float> r)
{
    g.setGradientFill(ColourGradient(Colour(0xff7a766c), r.getX(), r.getY(), Colour(0xff23221f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 3.0f);
    auto s = r.reduced(1.6f);
    g.setColour(Colour(0xff090705));
    g.fillRoundedRectangle(s, 2.2f);
    auto glass = s.reduced(1.0f);
    ColourGradient bl(Colour(0xff3a2406), glass.getCentreX(), glass.getCentreY(), Colour(0xff160d03), glass.getRight(), glass.getY(), true);
    g.setGradientFill(bl);
    g.fillRoundedRectangle(glass, 1.6f);
    g.setColour(Colours::black.withAlpha(0.22f));   /* the matrix's dots */
    for (float x = glass.getX() + 1.0f; x < glass.getRight(); x += 1.6f)
        g.fillRect(x, glass.getY(), 0.35f, glass.getHeight());
    for (float y = glass.getY() + 1.0f; y < glass.getBottom(); y += 1.6f)
        g.fillRect(glass.getX(), y, glass.getWidth(), 0.35f);
    for (int i = 0; i < 3; i++) {        /* the frame's inner shadow on the glass */
        g.setColour(Colours::black.withAlpha(0.3f - 0.09f * (float)i));
        g.drawLine(glass.getX(), glass.getY() + (float)i * 0.6f, glass.getRight(), glass.getY() + (float)i * 0.6f, 0.6f);
    }
    ColourGradient sheen(Colours::white.withAlpha(0.07f), glass.getX(), glass.getY(), Colours::white.withAlpha(0.0f), glass.getX() + glass.getWidth() * 0.4f,
                         glass.getBottom(), false);
    g.setGradientFill(sheen);
    g.fillRoundedRectangle(glass, 1.6f);
}

void drawLegend(Graphics &g, const String &s, Rectangle<float> r, float size, Colour c)
{
    if (clearCase() && c.isTransparent() && !s.containsChar('\n')) {   /* (one line of print: the same screen print as the names) */
        float sz = size * printScale;
        auto ink = textInk(s, sz, 1.0f);
        const float fit = (r.getWidth() + 4.0f) / jmax(1.0f, ink.getWidth());
        const float sq = jlimit(0.8f, 1.0f, fit);   /* (a little narrower, then a little smaller: never past its box) */
        if (fit < sq)
            sz *= fit / sq, ink = textInk(s, sz, sq);
        drawPrint(g, s, {r.getCentreX(), r.getCentreY() - ink.getCentreY()}, sz, sq);
        return;
    }
    if (clearCase()) {                   /* neon ink: a hair of shadow under it keeps it clear of what shows through */
        g.setColour(Colour(0xff0c0a18).withAlpha(0.75f));
        g.setFont(font(Face::label, size * printScale));
        g.drawFittedText(s, r.expanded(2.0f, 3.0f).translated(0.7f, 0.9f).toNearestInt(), Justification::centred, 1, 0.65f);
    }
    g.setColour(c.isTransparent() ? ink() : c);
    g.setFont(font(Face::label, size * printScale));
    g.drawFittedText(s, r.expanded(2.0f, 3.0f).toNearestInt(), Justification::centred, 1, 0.65f);
}

void drawTag(Graphics &g, Rectangle<float> r)
{
    Image tag;
    {
        std::lock_guard<std::mutex> l(resMutex);
        auto &t = resources().tag;
        if (!t.isValid()) {              /* (not through ImageCache: nothing global stays behind) */
            Image src = ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
            if (!src.isValid())
                return;
            t = Image(Image::ARGB, src.getWidth(), src.getHeight(), true);   /* (in the print's colour, its own alpha) */
            for (int y = 0; y < src.getHeight(); y++)
                for (int x = 0; x < src.getWidth(); x++) {
                    auto p = src.getPixelAt(x, y);
                    float a = p.getFloatAlpha() * (p.getBrightness() > 0.5f ? 1.0f : p.getBrightness() * 2.0f);
                    t.setPixelAt(x, y, Colours::white.withAlpha(a));
                }
        }
        tag = t;
    }
    auto ri = r.getSmallestIntegerContainer();
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.setColour(ink());
    g.drawImageWithin(tag, ri.getX(), ri.getY(), ri.getWidth(), ri.getHeight(), RectanglePlacement::centred | RectanglePlacement::onlyReduceInSize, true);
}

/* SOLARIUM in wide bone letters, -23A in rust */
void drawLogo(Graphics &g, Rectangle<float> r)
{
    if (clearCase()) {                   /* a black name plate set into the metal, its chrome bevel lit, the name in silver */
        auto pl = r.withTrimmedLeft(22.0f).withTrimmedRight(30.0f);
        g.setColour(Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(pl.translated(1.0f, 2.0f), 4.0f);
        g.setGradientFill(ColourGradient(Colour(0xffe2e4e8), pl.getX(), pl.getY(), Colour(0xff3c3e44), pl.getX(), pl.getBottom(), false));
        g.fillRoundedRectangle(pl, 4.0f);
        auto in = pl.reduced(2.5f);
        g.setGradientFill(ColourGradient(Colour(0xff101114), in.getX(), in.getY(), Colour(0xff222429), in.getX(), in.getBottom(), false));
        g.fillRoundedRectangle(in, 3.0f);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), in.getX(), in.getY(), Colours::white.withAlpha(0.0f), in.getX(), in.getCentreY(), false));
        g.fillRoundedRectangle(in.withHeight(in.getHeight() * 0.5f), 3.0f);
        auto f = font(Face::logo, in.getHeight() * 0.66f).withExtraKerningFactor(0.14f);
        g.setFont(f);
        GlyphArrangement ga;
        ga.addLineOfText(f, "SOLARIUM-", 0, 0);
        const float wa = ga.getBoundingBox(0, -1, true).getWidth();
        auto tr = in.reduced(14.0f, 0.0f).translated(0.0f, 1.0f);
        g.setColour(Colours::black.withAlpha(0.7f));
        g.drawText("SOLARIUM-", tr.translated(0.0f, -1.0f), Justification::centredLeft, false);
        g.setGradientFill(ColourGradient(Colour(0xffe4e2dc), tr.getX(), tr.getY(), Colour(0xff9c9a94), tr.getX(), tr.getBottom(), false));
        g.drawText("SOLARIUM-", tr, Justification::centredLeft, false);
        g.setColour(Colour(0xffe8303a));
        g.drawText("23A", tr.withTrimmedLeft(wa), Justification::centredLeft, false);
        return;
    }
    auto f = font(Face::logo, r.getHeight() * 0.82f).withExtraKerningFactor(0.12f);
    g.setFont(f);
    String a = "SOLARIUM", b = "-23A";
    GlyphArrangement ga;
    ga.addLineOfText(f, a, 0, 0);
    float wa = ga.getBoundingBox(0, -1, true).getWidth();
    auto top = r.withTrimmedBottom(r.getHeight() * 0.12f);
    g.setColour(ink());
    g.drawText(a, top, Justification::centredLeft, false);
    g.setColour(clearCase() ? Colour(0xffff4f9a) : RUST);
    g.drawText(b, top.withTrimmedLeft(wa + r.getHeight() * 0.05f), Justification::centredLeft, false);
}

/* ============================================================================== the CLEAR case (2.0) --- */
/* Late-90s see-through gadgets: each section a piece of cloudy coloured plastic (a different one each, as in a
 * box of N64s and Game Boys), the insides only half seen through it - boards, moulded brackets, wires, coiled cords;
 * the print in neon ink, the knobs plain greys and frosted white, the keys clear frosted plastic like an old phone's. */
namespace
{
struct CaseSec {
    Rectangle<float> r;
    int slot;
    String title;
};
std::vector<CaseSec> caseSecs;
std::vector<InnerLed> leds;              /* (their light pictures go with the last window: dropCase) */
std::vector<CasePart> caseParts;   /* (the controls on top: no LED light falls on them) */
int slotOf(const String &t)
{
    static const std::pair<const char *, int> map[] = {
        {"DRONE 1", 0}, {"DRONE 2", 1}, {"DUAL", 2}, {"VCO A", 3}, {"VCO B", 4}, {"DRONE 4", 2}, {"DRONE 5", 0},
        {"FILTER", 3}, {"VOICE MIXER", 7}, {"DRONE 3", 1}, {"DRONE 6", 6}, {"LFO A", 3}, {"JOYSTICK", 6},
        {"5 STEP", 5}, {"ORBIT", 0}, {"LFO B", 2}, {"TOUCH", 1}, {"DRONE VOICES", 7}, {"KEYS", 6}};
    for (auto &m : map)
        if (t.startsWith(m.first))
            return m.second;
    return 7;
}
/* grape, ice blue, jungle green, watermelon, cobalt, aqua, tangerine, smoke */
/* deep jewel tones: grape, sapphire, bottle green, ruby, cobalt, petrol, amber, smoke */
const Colour TINT[8] = {Colour(0xffa23cff), Colour(0xff1f9bff), Colour(0xff2fe048), Colour(0xffff2a6a),
                        Colour(0xff3a5cff), Colour(0xff10e0d0), Colour(0xffff8a10), Colour(0xff8890a0)};
const Colour INK[8] = {Colour(0xfff6f6fa), Colour(0xfff6f6fa), Colour(0xfff6f6fa), Colour(0xfff6f6fa),
                       Colour(0xfff6f6fa), Colour(0xfff6f6fa), Colour(0xfff6f6fa), Colour(0xfff6f6fa)};
inline void getPx(const Image::BitmapData &bd, int x, int y, float *o)
{
    const uint8 *p = bd.getPixelPointer(x, y);
    if (bd.pixelFormat == Image::RGB) {
        auto *q = reinterpret_cast<const PixelRGB *>(p);
        o[0] = q->getRed() / 255.0f, o[1] = q->getGreen() / 255.0f, o[2] = q->getBlue() / 255.0f;
    } else {
        auto *q = reinterpret_cast<const PixelARGB *>(p);
        o[0] = q->getRed() / 255.0f, o[1] = q->getGreen() / 255.0f, o[2] = q->getBlue() / 255.0f;
    }
}
inline void bilin(const Image::BitmapData &bd, float x, float y, float *o)
{
    x = jlimit(0.0f, (float)bd.width - 1.001f, x), y = jlimit(0.0f, (float)bd.height - 1.001f, y);
    const int x0 = (int)x, y0 = (int)y;
    const float fx = x - (float)x0, fy = y - (float)y0;
    float a[3], b[3], c[3], d[3];
    getPx(bd, x0, y0, a), getPx(bd, x0 + 1, y0, b), getPx(bd, x0, y0 + 1, c), getPx(bd, x0 + 1, y0 + 1, d);
    for (int k = 0; k < 3; k++)
        o[k] = (a[k] * (1.0f - fx) + b[k] * fx) * (1.0f - fy) + (c[k] * (1.0f - fx) + d[k] * fx) * fy;
}
inline void setPx(Image::BitmapData &bd, int x, int y, const float *c)
{
    uint8 *p = bd.getPixelPointer(x, y);
    auto b = [](float v) { return (uint8)jlimit(0, 255, (int)(v * 255.0f + 0.5f)); };
    if (bd.pixelFormat == Image::RGB)
        reinterpret_cast<PixelRGB *>(p)->setARGB(255, b(c[0]), b(c[1]), b(c[2]));
    else
        reinterpret_cast<PixelARGB *>(p)->setARGB(255, b(c[0]), b(c[1]), b(c[2]));
}
inline float hash2(int x, int y)
{
    uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
inline float vnoise(float x, float y)   /* smooth value noise, 0..1 */
{
    const int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    fx = fx * fx * (3.0f - 2.0f * fx), fy = fy * fy * (3.0f - 2.0f * fy);
    const float a = hash2(ix, iy), b = hash2(ix + 1, iy), c = hash2(ix, iy + 1), d = hash2(ix + 1, iy + 1);
    return (a * (1.0f - fx) + b * fx) * (1.0f - fy) + (c * (1.0f - fx) + d * fx) * fy;
}
} // namespace

/* CLEAR's letters: capitals, rounded and plump like moulded plastic (or alphabet pasta) - the face's outline
 * thickened with round joins, a little smaller than the print so caps sit in the same space */
static constexpr float PLASTIC_SIZE = 0.86f;
static float plasticFat(float size) { return size * PLASTIC_SIZE * 0.055f; }
static Font plasticFont(float size) { return font(Face::label, size * PLASTIC_SIZE).withExtraKerningFactor(0.11f); }   /* (each letter on its own: room between them) */
static Path plump(const Path &p, float fat)
{
    Path out;
    PathStrokeType(fat, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath(out, p);
    out.addPath(p);
    out.setUsingNonZeroWinding(true);
    return out;
}

Rectangle<float> textInk(const String &s, float size, float squeeze)
{
    const bool plastic = clearCase();
    GlyphArrangement ga;
    ga.addLineOfText(plastic ? plasticFont(size) : font(Face::label, size), plastic ? s.toUpperCase() : s, 0.0f, 0.0f);
    Path p;
    ga.createPath(p);
    auto b = p.getBounds();
    if (plastic)
        b = b.expanded(plasticFat(size) * 0.5f + 0.4f);   /* (plus the hand-set wobble) */
    return b.transformedBy(AffineTransform::scale(squeeze, 1.0f));
}

/* CLEAR: the names as single plastic letters glued onto the case, one by one - each a hair turned and shifted,
 * now and then one whose glue let go (slipped and tilted), a neon one among the whites, one broken off at the
 * bottom, rarely one missing (only its glue mark left). Chosen from the name and its place, so it never changes. */
static void drawPlasticLetters(Graphics &g, const String &s, Point<float> baseline, float size, float squeeze)
{
    const String S = s.toUpperCase();
    GlyphArrangement ga;
    ga.addLineOfText(plasticFont(size), S, 0.0f, 0.0f);
    Path all;
    ga.createPath(all);
    const auto ib = all.getBounds();
    const auto place = AffineTransform::scale(squeeze, 1.0f).translated(baseline.x - ib.getCentreX() * squeeze, baseline.y);
    const float fat = plasticFat(size);
    const Colour under = caseTint(inkSlot);   /* (the section's colour: a letter of the same colour would vanish) */
    uint32 h0 = (uint32)s.hashCode() ^ ((uint32)(baseline.x * 7.0f) * 2654435761u) ^ ((uint32)(baseline.y * 13.0f) * 40503u);
    auto rnd = [&h0](int i, int k) {
        uint32 x = h0 ^ ((uint32)i * 374761393u) ^ ((uint32)k * 668265263u);
        x = (x ^ (x >> 13)) * 1274126177u;
        return (float)((x ^ (x >> 16)) & 0xffffff) / 16777216.0f;
    };
    const int letters = s.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789").length();
    const float d = jmax(0.8f, size * 0.075f);   /* the plastic's thickness */
    g.setOpacity(1.0f);
    for (int i = 0; i < ga.getNumGlyphs(); i++) {
        const auto &gl = ga.getGlyph(i);
        if (gl.isWhitespace())
            continue;
        Path p;
        gl.createPath(p);
        if (p.isEmpty())
            continue;
        p.applyTransform(place);
        {   /* a little bigger or smaller, as moulded letters come */
            const auto c0 = p.getBounds().getCentre();
            const float k = 1.0f + (rnd(i, 10) - 0.5f) * 0.07f;
            p.applyTransform(AffineTransform::scale(k, k, c0.x, c0.y));
        }
        p = plump(p, fat);
        const auto b = p.getBounds();
        /* every letter set by hand: a little turned and shifted */
        float ang = (rnd(i, 1) - 0.5f) * 0.07f, dx = (rnd(i, 2) - 0.5f) * 0.6f, dy = (rnd(i, 3) - 0.5f) * 0.6f;
        Point<float> pivot = b.getCentre();
        const float fate = rnd(i, 4);
        const bool longWord = letters >= 5 && i > 0;   /* (a short name keeps all its letters) */
        if (fate < 0.025f) {                 /* its glue let go: it hangs from one corner and slid down a little */
            const bool left = rnd(i, 5) < 0.5f;
            pivot = left ? b.getTopLeft() : b.getTopRight();
            ang = (left ? 1.0f : -1.0f) * (0.12f + 0.14f * rnd(i, 6));
            dy = 0.6f + 1.2f * rnd(i, 7);
        }
        p.applyTransform(AffineTransform::rotation(ang, pivot.x, pivot.y).translated(dx, dy));
        const auto lb = p.getBounds();
        if (longWord && fate > 0.996f) {      /* gone: only the glue it sat on, a dull shape on the plastic */
            g.setColour(Colour(0xffd8d0b8).withAlpha(0.10f));
            g.fillPath(p);
            g.setColour(Colours::black.withAlpha(0.10f));
            g.strokePath(p, PathStrokeType(0.5f));
            continue;
        }
        /* its colour: a 90s box of letters - about half white or cream, the rest hot pink, turquoise, lemon,
         * violet, orange and lime; never one that melts into its section's own colour */
        static const Colour box[] = { Colour(0xffff3fa8), Colour(0xff2fe0d0), Colour(0xffffe14a), Colour(0xffa77bff),
                                      Colour(0xffff8a2a), Colour(0xff9dff4a), Colour(0xffff5f6d), Colour(0xff5fb8ff) };
        static const Colour whites[] = { Colour(0xfff4f1ea), Colour(0xffece9f2), Colour(0xfffaf3dc) };
        Colour col = whites[(int)(rnd(i, 11) * 2.999f)];
        if (rnd(i, 8) < 0.5f) {
            const int k0 = (int)(rnd(i, 12) * 7.999f);
            for (int k = 0; k < 8; k++) {
                const Colour cand = box[(k0 + k) % 8];
                float dh = std::abs(cand.getHue() - under.getHue());
                dh = jmin(dh, 1.0f - dh);
                if (dh > 0.16f || under.getSaturation() < 0.25f) {
                    col = cand;
                    break;
                }
            }
        }
        Graphics::ScopedSaveState ss(g);
        if (longWord && fate > 0.988f && fate <= 0.996f) {   /* broken off: the lower part gone, a rough edge */
            const float cut = lb.getY() + lb.getHeight() * (0.5f + 0.18f * rnd(i, 9));
            Path keep;
            keep.startNewSubPath(lb.getX() - 4.0f, lb.getY() - 4.0f);
            keep.lineTo(lb.getRight() + 4.0f, lb.getY() - 4.0f);
            const int n = 6;
            for (int k = 0; k <= n; k++)
                keep.lineTo(lb.getRight() + 4.0f - (lb.getWidth() + 8.0f) * (float)k / (float)n, cut + (rnd(i, 20 + k) - 0.5f) * size * 0.16f);
            keep.closeSubPath();
            g.reduceClipRegion(keep);
        }
        /* its shadow on the case, its side (the plastic's thickness), its face with the lamp from the top left */
        g.setColour(Colours::black.withAlpha(0.3f));
        g.fillPath(p, AffineTransform::translation(d * 1.9f, d * 2.3f));
        g.setColour(Colours::black.withAlpha(0.25f));
        g.fillPath(p, AffineTransform::translation(d * 1.2f, d * 1.5f));
        const Colour side = col.darker(0.75f).withMultipliedSaturation(0.9f);
        for (float t = d; t > 0.05f; t -= 0.35f) {
            g.setColour(side.interpolatedWith(col.darker(0.35f), 1.0f - t / d));
            g.fillPath(p, AffineTransform::translation(t * 0.6f, t * 0.8f));
        }
        g.setGradientFill(ColourGradient(col.brighter(0.18f), lb.getX(), lb.getY(), col.darker(0.12f), lb.getRight(), lb.getBottom(), false));
        g.fillPath(p);
        g.setColour(Colours::white.withAlpha(0.4f));   /* the rounded face's top-left edge catching the light */
        g.strokePath(p, PathStrokeType(jmax(0.4f, d * 0.35f)), AffineTransform::translation(-0.15f, -0.2f));
        g.setGradientFill(ColourGradient(col.brighter(0.2f), lb.getX(), lb.getY(), col.darker(0.15f), lb.getRight(), lb.getBottom(), false));
        g.fillPath(p, AffineTransform::translation(0.14f, 0.18f));
    }
}

void drawPrint(Graphics &g, const String &s, Point<float> baseline, float size, float squeeze)
{
    if (clearCase()) {
        drawPlasticLetters(g, s, baseline, size, squeeze);
        return;
    }
    /* screen print: the ink laid on the surface, not a sharp overlay - a little uneven (thinner in places, the
     * odd pinhole), with only the faint dark rim of its edge. It is drawn under the panel's wear and light, so
     * scuffs, dust and the lamp's sheen pass over the letters as over the rest of the panel. */
    const float dev = jlimit(1.0f, 8.0f, (float)g.getInternalContext().getPhysicalPixelScaleFactor());
    GlyphArrangement ga;
    ga.addLineOfText(font(Face::label, size), s, 0.0f, 0.0f);
    Path path;
    ga.createPath(path);
    const auto ib = path.getBounds();
    path.applyTransform(AffineTransform::scale(squeeze, 1.0f).translated(baseline.x - (ib.getCentreX() * squeeze), baseline.y));
    const auto area = path.getBounds().expanded(2.0f);
    const int W = jmax(1, (int)std::ceil(area.getWidth() * dev)), H = jmax(1, (int)std::ceil(area.getHeight() * dev));
    Image m(Image::SingleChannel, W, H, true);
    {
        Graphics mg(m);
        mg.addTransform(AffineTransform::translation(-area.getX(), -area.getY()).scaled(dev));
        mg.setColour(Colours::white);
        mg.fillPath(path);
    }
    const Colour inkC = ink();
    Image inkI(Image::ARGB, W, H, true), rim(Image::ARGB, W, H, true);
    {
        Image::BitmapData md(m, Image::BitmapData::readOnly), id(inkI, Image::BitmapData::writeOnly), rd(rim, Image::BitmapData::writeOnly);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                const float a = md.getPixelColour(x, y).getFloatAlpha();
                if (a <= 0.0f)
                    continue;
                const float u = area.getX() + (float)x / dev, v = area.getY() + (float)y / dev;
                /* the ink's body: a touch thinner in soft patches, a fine grain, now and then a pinhole */
                float body = 0.97f + 0.03f * vnoise(u * 0.55f, v * 0.55f) + 0.03f * vnoise(u * 2.3f, v * 2.3f);
                if (hash2((int)std::floor(u * 3.0f) + 7919, (int)std::floor(v * 3.0f)) > 0.988f)
                    body *= 0.45f;
                id.setPixelColour(x, y, inkC.withAlpha(jlimit(0.0f, 1.0f, a * body)));
                rd.setPixelColour(x, y, Colour(0xff0a0912).withAlpha(a * 0.6f));
            }
    }
    /* the rim: the ink's edge, a fraction of a pixel's shadow down and right - only enough to lift it off the light */
    g.setOpacity(1.0f);                  /* (an image takes the colour's alpha: whatever was set before) */
    g.drawImage(rim, area.translated(0.5f, 0.6f));
    g.drawImage(rim, area.translated(0.15f, 0.2f), RectanglePlacement::stretchToFit);   /* (and a hair round it all) */
    g.drawImage(inkI, area);
}


void setCaseSections(const std::vector<std::pair<Rectangle<float>, String>> &s)
{
    caseSecs.clear();
    for (auto &p : s)
        caseSecs.push_back({p.first, slotOf(p.second), p.second});
}
int caseGroup(Point<float> p)
{
    for (auto &s : caseSecs)
        if (s.r.contains(p))
            return s.slot;
    return -1;
}
Colour caseTint(int s) { return s < 0 ? Colour(0xff8a93a3) : TINT[jlimit(0, 7, s)]; }
Colour caseInk(int s) { return s < 0 ? INK[0] : INK[jlimit(0, 7, s)]; }

void drawClearFloor(Graphics &g, Rectangle<float> r)
{
    /* the inside of the case: a dark moulded tray, a grid of ribs cast into it */
    g.setGradientFill(ColourGradient(Colour(0xff3a3e4c), r.getX(), r.getY(), Colour(0xff1d2029), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
    for (float x = r.getX() + 23.0f; x < r.getRight(); x += 46.0f) {
        g.setColour(Colour(0xff4c5162).withAlpha(0.7f));
        g.fillRect(x, r.getY(), 2.2f, r.getHeight());
        g.setColour(Colours::black.withAlpha(0.25f));
        g.fillRect(x + 2.2f, r.getY(), 1.2f, r.getHeight());
    }
    for (float y = r.getY() + 23.0f; y < r.getBottom(); y += 46.0f) {
        g.setColour(Colour(0xff4c5162).withAlpha(0.7f));
        g.fillRect(r.getX(), y, r.getWidth(), 2.2f);
        g.setColour(Colours::black.withAlpha(0.25f));
        g.fillRect(r.getX(), y + 2.2f, r.getWidth(), 1.2f);
    }
}

namespace
{
/* a coiled cord (a phone's): loops along a smooth path, the near half of each loop lit, the far half in shade */
void coilCord(Graphics &g, const std::vector<Point<float>> &pts, Colour c, float A = 3.6f, float pitch = 4.2f)
{
    Path spine;
    spine.startNewSubPath(pts[0]);
    for (size_t i = 1; i + 1 < pts.size(); i++)
        spine.quadraticTo(pts[i], (pts[i] + pts[i + 1]) * 0.5f);
    spine.lineTo(pts.back());
    const float len = spine.getLength();
    if (len < 4.0f)
        return;
    {                                    /* its shadow on the floor */
        Graphics::ScopedSaveState s(g);
        g.setColour(Colours::black.withAlpha(0.16f));
        g.strokePath(spine, PathStrokeType(A * 2.4f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(2.5f, 3.0f));
    }
    auto at = [&](float sx, bool front, float &shade) {
        auto c0 = spine.getPointAlongPath(sx), c1 = spine.getPointAlongPath(jmin(len, sx + 0.5f));
        auto t = c1 - c0;
        const float tl = jmax(1e-4f, t.getDistanceFromOrigin());
        t /= tl;
        const Point<float> n(-t.y, t.x);
        const float ph = sx / pitch * MathConstants<float>::twoPi;
        shade = std::cos(ph);
        (void)front;
        return c0 + n * (std::sin(ph) * A) + t * (std::cos(ph) * A * 0.55f);
    };
    for (int pass = 0; pass < 2; pass++)  /* the far halves first, then the near ones over them */
        for (float sx = 0.0f; sx < len - 0.3f; sx += 0.3f) {
            float s0, s1;
            auto p0 = at(sx, pass == 1, s0), p1 = at(sx + 0.3f, pass == 1, s1);
            const bool near = s0 > 0.0f;
            if (near != (pass == 1))
                continue;
            const float l = near ? 0.75f + 0.35f * s0 : 0.45f + 0.2f * (1.0f + s0);
            g.setColour(c.withMultipliedBrightness(l));
            g.drawLine(p0.x, p0.y, p1.x, p1.y, 1.7f);
            if (near && s0 > 0.75f) {
                g.setColour(Colours::white.withAlpha(0.35f));
                g.drawLine(p0.x - 0.3f, p0.y - 0.3f, p1.x - 0.3f, p1.y - 0.3f, 0.5f);
            }
        }
}

/* the phone's bell: a domed neon cup, a chrome nut on top */
void bellCup(Graphics &g, Point<float> c, float R, Colour col)
{
    softShadow(g, c, R * 0.9f, R * 1.3f, 0.35f, {R * 0.12f, R * 0.16f});
    ColourGradient cg(col.brighter(0.45f), c.x - R * 0.35f, c.y - R * 0.45f, col.darker(0.35f), c.x + R, c.y + R, true);
    g.setGradientFill(cg);
    g.fillEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
    g.setColour(col.darker(0.4f).withAlpha(0.6f));
    g.drawEllipse(Rectangle<float>(R * 1.86f, R * 1.86f).withCentre(c), R * 0.06f);
    g.setColour(Colours::white.withAlpha(0.45f));
    g.fillEllipse(Rectangle<float>(R * 0.5f, R * 0.3f).withCentre(c.translated(-R * 0.38f, -R * 0.48f)));
    const float n = R * 0.2f;
    g.setGradientFill(ColourGradient(Colour(0xfff0f0f0), c.x - n, c.y - n, Colour(0xff6a6a6e), c.x + n, c.y + n, false));
    g.fillEllipse(Rectangle<float>(n * 2.0f, n * 2.0f).withCentre(c));
}
} // namespace

namespace
{
/* a board of the old kind: coloured solder mask, traces, a chip or two, resistors, blue caps, a red coil */
void bigBoard(Graphics &g, Rectangle<float> b, Random &rnd)
{
    static const Colour masks[] = {Colour(0xff9a2a32), Colour(0xff23509a), Colour(0xff256e46), Colour(0xff53339a)};
    const Colour bc = masks[rnd.nextInt(4)];
    Path pb;
    pb.addRoundedRectangle(b, 3.0f);
    DropShadow(Colours::black.withAlpha(0.45f), 5, {2, 3}).drawForPath(g, pb);
    g.setGradientFill(ColourGradient(bc.brighter(0.2f), b.getX(), b.getY(), bc.darker(0.25f), b.getRight(), b.getBottom(), false));
    g.fillPath(pb);
    g.setColour(bc.brighter(0.6f).withAlpha(0.45f));
    for (int i = 0; i < (int)(b.getWidth() * b.getHeight() / 220.0f); i++) {   /* traces, at right angles */
        float x = b.getX() + 4.0f + rnd.nextFloat() * (b.getWidth() - 8.0f), y = b.getY() + 4.0f + rnd.nextFloat() * (b.getHeight() - 8.0f);
        float l = 8.0f + rnd.nextFloat() * 40.0f;
        if (rnd.nextBool())
            g.fillRect(x, y, jmin(l, b.getRight() - 4.0f - x), 0.9f);
        else
            g.fillRect(x, y, 0.9f, jmin(l, b.getBottom() - 4.0f - y));
    }
    g.setColour(Colours::white.withAlpha(0.55f));   /* the white print on the board */
    g.setFont(font(Face::mono, 5.0f));
    g.drawText("SW-23A REV.C", b.reduced(4.0f).removeFromBottom(7.0f), Justification::bottomLeft, false);
    auto place = [&](float w, float h) {
        return Rectangle<float>(w, h).withPosition(b.getX() + 4.0f + rnd.nextFloat() * jmax(1.0f, b.getWidth() - w - 8.0f),
                                                   b.getY() + 4.0f + rnd.nextFloat() * jmax(1.0f, b.getHeight() - h - 12.0f));
    };
    for (int i = 0; i < 1 + (int)(b.getWidth() / 70.0f); i++) {   /* chips */
        auto c = place(22.0f + rnd.nextFloat() * 14.0f, 9.0f + rnd.nextFloat() * 4.0f);
        g.setColour(Colour(0xffc9ccd2));
        for (float x = c.getX() + 2.0f; x < c.getRight() - 1.0f; x += 2.6f) {
            g.fillRect(x, c.getY() - 1.6f, 1.0f, 1.6f);
            g.fillRect(x, c.getBottom(), 1.0f, 1.6f);
        }
        g.setColour(Colours::black.withAlpha(0.4f));
        g.fillRoundedRectangle(c.translated(0.8f, 1.0f), 0.8f);
        g.setColour(Colour(0xff16161a));
        g.fillRoundedRectangle(c, 0.8f);
        g.setColour(Colours::white.withAlpha(0.18f));
        g.drawLine(c.getX() + 1.0f, c.getY() + 0.6f, c.getRight() - 1.0f, c.getY() + 0.6f, 0.6f);
    }
    for (int i = 0; i < 2 + (int)(b.getWidth() / 25.0f); i++) {   /* resistors */
        auto r = place(9.0f, 3.2f);
        if (rnd.nextBool())
            r = Rectangle<float>(3.2f, 9.0f).withCentre(r.getCentre());
        g.setColour(Colour(0xffd9c49a));
        g.fillRoundedRectangle(r, 1.4f);
        g.setColour(Colour(0xffb03020));
        g.fillRect(r.getWidth() > r.getHeight() ? r.withWidth(1.0f).translated(2.2f, 0.0f) : r.withHeight(1.0f).translated(0.0f, 2.2f));
        g.setColour(Colour(0xff2a2a2a));
        g.fillRect(r.getWidth() > r.getHeight() ? r.withWidth(1.0f).translated(4.2f, 0.0f) : r.withHeight(1.0f).translated(0.0f, 4.2f));
    }
    for (int i = 0; i < 1 + (int)(b.getWidth() / 60.0f); i++) {   /* blue electrolytics, seen from above */
        auto c = place(9.0f, 9.0f);
        g.setGradientFill(ColourGradient(Colour(0xff5aa0ff), c.getX(), c.getY(), Colour(0xff1a3c8a), c.getRight(), c.getBottom(), false));
        g.fillEllipse(c);
        g.setColour(Colour(0xffc9ced8));
        g.fillEllipse(c.reduced(2.2f));
        g.setColour(Colours::black.withAlpha(0.35f));
        g.drawLine(c.getCentreX() - 2.0f, c.getCentreY(), c.getCentreX() + 2.0f, c.getCentreY(), 0.6f);
    }
    if (rnd.nextFloat() < 0.6f) {        /* a red coil */
        auto c = place(30.0f, 8.0f);
        g.setColour(Colour(0xffd8262e));
        g.fillRoundedRectangle(c, 3.0f);
        g.setColour(Colour(0xff8a1016));
        for (float x = c.getX() + 2.0f; x < c.getRight() - 1.0f; x += 2.0f)
            g.drawLine(x, c.getY() + 0.5f, x, c.getBottom() - 0.5f, 0.7f);
        g.setColour(Colours::white.withAlpha(0.35f));
        g.drawLine(c.getX() + 2.0f, c.getY() + 1.5f, c.getRight() - 2.0f, c.getY() + 1.5f, 0.8f);
    }
    g.setColour(Colour(0xffe6cf8a));     /* the mounting holes */
    for (auto q : {b.getTopLeft().translated(4.0f, 4.0f), b.getTopRight().translated(-4.0f, 4.0f), b.getBottomLeft().translated(4.0f, -4.0f)})
        g.drawEllipse(Rectangle<float>(4.0f, 4.0f).withCentre(q), 1.1f);
}

/* a moulded bracket of neon plastic with a screw */
void bracket(Graphics &g, Rectangle<float> b, Colour c)
{
    Path pb;
    pb.addRoundedRectangle(b, jmin(b.getWidth(), b.getHeight()) * 0.22f);
    DropShadow(Colours::black.withAlpha(0.45f), 5, {2, 3}).drawForPath(g, pb);
    g.setGradientFill(ColourGradient(c.brighter(0.3f), b.getX(), b.getY(), c.darker(0.3f), b.getRight(), b.getBottom(), false));
    g.fillPath(pb);
    g.setColour(Colours::white.withAlpha(0.4f));
    g.drawLine(b.getX() + 4.0f, b.getY() + 1.0f, b.getRight() - 4.0f, b.getY() + 1.0f, 1.2f);
    const float sr = jmin(b.getWidth(), b.getHeight()) * 0.16f;
    auto q = b.getCentre();
    g.setGradientFill(ColourGradient(Colour(0xffeeeeee), q.x - sr, q.y - sr, Colour(0xff6d6d70), q.x + sr, q.y + sr, false));
    g.fillEllipse(Rectangle<float>(sr * 2.0f, sr * 2.0f).withCentre(q));
    g.setColour(Colours::black.withAlpha(0.5f));
    g.drawLine(q.x - sr * 0.6f, q.y - sr * 0.6f, q.x + sr * 0.6f, q.y + sr * 0.6f, sr * 0.3f);
    g.drawLine(q.x - sr * 0.6f, q.y + sr * 0.6f, q.x + sr * 0.6f, q.y - sr * 0.6f, sr * 0.3f);
}

void wire(Graphics &g, Point<float> a, Point<float> b, Colour c, float w, Random &rnd)
{
    Path p;
    p.startNewSubPath(a);
    const float sag = 10.0f + 30.0f * rnd.nextFloat();
    p.cubicTo(a.translated((b.x - a.x) * 0.3f, sag), b.translated((a.x - b.x) * 0.3f, sag), b);
    g.setColour(Colours::black.withAlpha(0.35f));
    g.strokePath(p, PathStrokeType(w + 0.6f), AffineTransform::translation(1.5f, 2.0f));
    g.setColour(c.darker(0.2f));
    g.strokePath(p, PathStrokeType(w));
    g.setColour(c.brighter(0.5f).withAlpha(0.7f));
    g.strokePath(p, PathStrokeType(w * 0.35f), AffineTransform::translation(-w * 0.2f, -w * 0.2f));
}
} // namespace

const std::vector<InnerLed> &innerLeds() { return leds; }

void dropCase()
{
    std::vector<InnerLed>().swap(leds);
    std::vector<CaseSec>().swap(caseSecs);
    std::vector<CasePart>().swap(caseParts);
}

float innerLedLevel(int pattern, double t)
{
    auto bump = [](double x, double w) { return (float)std::exp(-(x * x) / (w * w)); };
    if (innerLedsLit)
        return 1.0f;
    switch (pattern) {
    case 0: {                            /* red: a heartbeat */
        const double ph = std::fmod(t, 1.25);
        return 0.2f + 0.8f * (bump(ph - 0.06, 0.04) + 0.7f * bump(ph - 0.26, 0.04));
    }
    case 1: {                            /* yellow: a clock's tick */
        const double ph = std::fmod(t, 0.5);
        return ph < 0.09 ? 1.0f : 0.18f + 0.6f * (float)std::exp(-(ph - 0.09) * 30.0);
    }
    case 2: {                            /* cyan: breathing */
        const float b = 0.5f + 0.5f * (float)std::sin(t * 6.2832 / 3.4);
        return 0.22f + 0.78f * b * b;
    }
    default: {                           /* green: data, flickering */
        const int k = (int)(t * 14.0);
        return hash2(k, 7) > 0.55f ? 0.9f + 0.1f * hash2(k, 3) : 0.2f;
    }
    }
}

void drawInnerGlow(Graphics &g, const InnerLed &l, float lv)
{
    if (lv <= 0.01f || !l.light.isValid())
        return;
    Graphics::ScopedSaveState st(g);
    g.setOpacity(jlimit(0.0f, 1.0f, lv));
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(l.light, l.area);
}

void drawClearInside(Graphics &g, const std::vector<CasePart> &parts, const std::vector<Rectangle<float>> &print)
{
    caseParts = parts;
    Random rnd(1999);
    const Colour neon[] = {Colour(0xffffd31f), Colour(0xffff4f9a), Colour(0xff1cc8d4), Colour(0xff9a5cff), Colour(0xff7dff5a), Colour(0xfff4f4ee)};
    /* in each section: a board or two, a bracket, a few wires - placed anywhere: the cloudy plastic keeps them a guess */
    for (size_t si = 0; si < caseSecs.size(); si++) {
        const auto s = caseSecs[si].r.reduced(6.0f);
        Random rs((int64)(si * 977 + 13));
        const int boards = s.getWidth() * s.getHeight() > 60000.0f ? 2 : 1;
        for (int i = 0; i < boards; i++) {
            const float w = jmin(s.getWidth() - 10.0f, 90.0f + rs.nextFloat() * 110.0f), h = jmin(s.getHeight() - 10.0f, 50.0f + rs.nextFloat() * 70.0f);
            bigBoard(g, Rectangle<float>(w, h).withPosition(s.getX() + rs.nextFloat() * (s.getWidth() - w), s.getY() + rs.nextFloat() * (s.getHeight() - h)), rs);
        }
        for (int i = 0; i < 1; i++) {
            const float w = 26.0f + rs.nextFloat() * 30.0f, h = 18.0f + rs.nextFloat() * 22.0f;
            bracket(g, Rectangle<float>(w, h).withPosition(s.getX() + rs.nextFloat() * (s.getWidth() - w), s.getY() + rs.nextFloat() * (s.getHeight() - h)),
                    neon[rs.nextInt(5)]);
        }
        for (int i = 0; i < 3; i++)
            wire(g, {s.getX() + rs.nextFloat() * s.getWidth(), s.getY() + rs.nextFloat() * s.getHeight()},
                 {s.getX() + rs.nextFloat() * s.getWidth(), s.getY() + rs.nextFloat() * s.getHeight()}, neon[rs.nextInt(6)], 1.6f + rs.nextFloat(), rs);
        if (si % 5 == 2)
            bellCup(g, {s.getX() + 30.0f + rs.nextFloat() * (s.getWidth() - 60.0f), s.getY() + 30.0f + rs.nextFloat() * (s.getHeight() - 60.0f)}, 20.0f,
                    rs.nextBool() ? Colour(0xffff4f9a) : Colour(0xffffd31f));
    }
    /* lamps inside: their light spreads through the cloudy plastic and glows */
    for (size_t si = 0; si < caseSecs.size(); si++) {
        const auto s = caseSecs[si].r.reduced(20.0f);
        Random rl((int64)(si * 31 + 5));
        for (int i = 0; i < (s.getWidth() * s.getHeight() > 50000.0f ? 2 : 1); i++) {
            Point<float> c(s.getX() + rl.nextFloat() * s.getWidth(), s.getY() + rl.nextFloat() * s.getHeight());
            const float R = 45.0f + rl.nextFloat() * 50.0f;
            ColourGradient lg(Colour(0xfffff4d8), c.x, c.y, Colour(0x00fff0c8), c.x + R, c.y, true);
            lg.addColour(0.15, Colour(0xfffff0c0).withAlpha(0.9f));
            lg.addColour(0.45, Colour(0xffffe0a0).withAlpha(0.35f));
            g.setGradientFill(lg);
            g.fillEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
        }
    }
    /* under the long keyboard: the contact strip, a gold pad pair under every key */
    for (auto &p : parts)
        if (!p.knob && p.all.getWidth() > 400.0f) {
            auto b = p.all.reduced(4.0f, p.all.getHeight() * 0.18f);
            Path pb;
            pb.addRoundedRectangle(b, 4.0f);
            DropShadow(Colours::black.withAlpha(0.4f), 5, {2, 3}).drawForPath(g, pb);
            g.setColour(Colour(0xff1f6e43));
            g.fillPath(pb);
            const int n = 12;
            for (int i = 0; i < n; i++) {
                auto c = Point<float>(b.getX() + b.getWidth() * ((float)i + 0.5f) / (float)n, b.getCentreY());
                g.setColour(Colour(0xffe6c66a));
                g.fillEllipse(Rectangle<float>(16.0f, 16.0f).withCentre(c));
                g.setColour(Colour(0xff1f6e43));
                for (float k = -6.0f; k <= 6.0f; k += 3.0f)
                    g.fillRect(c.x + k - 0.6f, c.y - 6.0f, 1.2f, 12.0f);
            }
        }
    /* under every knob its pot: a blue body, a bright bushing */
    for (auto &p : parts) {
        if (!p.knob || p.nut)
            continue;
        auto b = Rectangle<float>(p.R * 1.8f, p.R * 1.8f).withCentre(p.r.getCentre());
        Path pb;
        pb.addRoundedRectangle(b, p.R * 0.15f);
        DropShadow(Colours::black.withAlpha(0.4f), 4, {2, 2}).drawForPath(g, pb);
        g.setGradientFill(ColourGradient(Colour(0xff3d62b8), b.getX(), b.getY(), Colour(0xff1c2f66), b.getRight(), b.getBottom(), false));
        g.fillPath(pb);
        g.setColour(Colour(0xffc9ced8));
        g.fillEllipse(Rectangle<float>(p.R * 0.9f, p.R * 0.9f).withCentre(p.r.getCentre()));
        g.setColour(Colour(0xffc9ced8));
        for (int k = -1; k <= 1; k++)
            g.fillRect(p.r.getCentreX() + (float)k * p.R * 0.5f - 0.8f, b.getBottom(), 1.6f, p.R * 0.4f);
    }
    /* coiled cords: across the whole case, swinging */
    const Colour cords[] = {Colour(0xffd6c16a), Colour(0xff1cc8d4), Colour(0xffff4f9a)};
    if (!caseSecs.empty()) {
        Rectangle<float> all = caseSecs[0].r;
        for (auto &s2 : caseSecs)
            all = all.getUnion(s2.r);
        for (int k = 0; k < 2; k++) {
            std::vector<Point<float>> pts;
            const float y0 = all.getY() + all.getHeight() * (0.30f + 0.38f * (float)k);
            for (int i = 0; i <= 7; i++)
                pts.push_back({all.getX() - 20.0f + (all.getWidth() + 40.0f) * (float)i / 7.0f, y0 + (rnd.nextFloat() - 0.5f) * 90.0f});
            coilCord(g, pts, cords[k], 5.0f, 5.5f);
        }
    }
    /* the LEDs: each on a little board of its own, in the free place nearest the middle of its section */
    leds.clear();
    const std::pair<const char *, std::pair<uint32, int>> want[] = {
        {"DRONE 2", {0xffff2a20u, 0}}, {"5 STEP", {0xffffd21au, 1}}, {"DUAL", {0xff30f0ffu, 2}}, {"VCO B", {0xff40ff5au, 3}}};
    for (auto &w : want)
        for (auto &cs : caseSecs) {
            if (!cs.title.startsWith(w.first))
                continue;
            const auto area = cs.r.reduced(14.0f);
            Point<float> best = area.getCentre();
            float bestD = 1e9f;
            for (float y = area.getY() + 12.0f; y < area.getBottom() - 12.0f; y += 6.0f)
                for (float x = area.getX() + 18.0f; x < area.getRight() - 18.0f; x += 6.0f) {
                    auto b = Rectangle<float>(28.0f, 22.0f).withCentre({x, y});
                    bool free = true;
                    for (auto &p : parts)
                        free &= !p.all.expanded(2.0f).intersects(b);
                    for (auto &t : print)
                        free &= !t.expanded(2.0f).intersects(b);
                    const float d = Point<float>(x, y).getDistanceFrom(area.getCentre());
                    if (free && d < bestD)
                        bestD = d, best = {x, y};
                }
            const Colour lc((uint32)w.second.first);
            auto bd = Rectangle<float>(34.0f, 22.0f).withCentre(best.translated(4.0f, 0.0f));
            Path pb;
            pb.addRoundedRectangle(bd, 2.0f);
            DropShadow(Colours::black.withAlpha(0.45f), 4, {1, 2}).drawForPath(g, pb);
            g.setColour(Colour(0xff1f5a3a));
            g.fillPath(pb);
            g.setColour(Colour(0xffd9c49a));   /* its resistor */
            g.fillRoundedRectangle(Rectangle<float>(9.0f, 3.2f).withCentre(best.translated(13.0f, 4.0f)), 1.4f);
            g.setColour(Colour(0xffc9ced8));   /* the legs */
            g.fillRect(best.x - 2.0f, best.y + 3.0f, 0.9f, 6.0f);
            g.fillRect(best.x + 1.2f, best.y + 3.0f, 0.9f, 6.0f);
            g.setGradientFill(ColourGradient(lc.brighter(0.3f), best.x - 3.0f, best.y - 3.0f, lc.darker(0.8f), best.x + 4.0f, best.y + 4.0f, true));
            g.fillEllipse(Rectangle<float>(8.0f, 8.0f).withCentre(best));   /* the 5 mm dome */
            g.setColour(Colours::white.withAlpha(0.6f));
            g.fillEllipse(Rectangle<float>(2.4f, 1.8f).withCentre(best.translated(-1.6f, -1.8f)));
            leds.push_back({best, lc, w.second.second, {}, {}});
            break;
        }
    /* the controls on top throw their shadows through the plastic, down onto all this */
    for (auto &p : parts) {
        if (p.nut) {                     /* a toggle: a small round shadow of its nut and washer */
            auto c = p.r.getCentre().translated(3.0f, 3.0f);
            ColourGradient cg(Colours::black.withAlpha(0.3f), c.x, c.y, Colours::transparentBlack, c.x + p.R * 1.8f, c.y, true);
            g.setGradientFill(cg);
            g.fillEllipse(Rectangle<float>(p.R * 3.6f, p.R * 3.6f).withCentre(c));
        } else if (p.knob) {
            auto c = p.r.getCentre().translated(p.R * 0.55f + 4.0f, p.R * 0.45f + 3.5f);
            ColourGradient cg(Colours::black.withAlpha(0.35f), c.x, c.y, Colours::transparentBlack, c.x + p.R * 1.6f, c.y, true);
            cg.addColour(0.5, Colours::black.withAlpha(0.22f));
            g.setGradientFill(cg);
            g.fillEllipse(Rectangle<float>(p.R * 3.2f, p.R * 3.2f).withCentre(c));
        } else if (p.all.getWidth() <= 400.0f) {
            Path pr;
            pr.addRoundedRectangle(p.r.reduced(2.0f).translated(6.0f, 5.0f), 4.0f);
            DropShadow(Colours::black.withAlpha(0.2f), 8, {}).drawForPath(g, pr);
        }
    }
}

void clearPlastic(Image &img, const AffineTransform &t)
{
    const float sx = t.mat00, sy = t.mat11, ox = t.mat02, oy = t.mat12;
    const int W = img.getWidth(), H = img.getHeight();
    Image src = img.createCopy();
    /* the haze: what is beneath seen through cloudy plastic - two blurs, one soft, one deep */
    const int f1 = jmax(2, (int)std::lround(3.0f * sx)), f2 = jmax(4, (int)std::lround(11.0f * sx));
    Image mid = src.rescaled(jmax(1, W / f1), jmax(1, H / f1), Graphics::highResamplingQuality);
    Image deep = mid.rescaled(jmax(1, W / f2), jmax(1, H / f2), Graphics::highResamplingQuality);
    Image::BitmapData sd(src, Image::BitmapData::readOnly), md(mid, Image::BitmapData::readOnly), dpd(deep, Image::BitmapData::readOnly);
    Image::BitmapData dd(img, Image::BitmapData::readWrite);
    const float kx1 = (float)mid.getWidth() / (float)W, ky1 = (float)mid.getHeight() / (float)H;
    const float kx2 = (float)deep.getWidth() / (float)W, ky2 = (float)deep.getHeight() / (float)H;
    const float rad = 6.0f, rimW = 12.0f;
    auto rows = [&](int ya, int yb) {
        for (int y = ya; y < yb; y++)
            for (int x = 0; x < W; x++) {
                const float u = ((float)x + 0.5f - ox) / sx, v = ((float)y + 0.5f - oy) / sy;
                /* which piece of plastic is here (the clear smoky shell between the pieces) */
                const CaseSec *cs = nullptr;
                for (auto &s : caseSecs)
                    if (s.r.contains(u, v)) {
                        cs = &s;
                        break;
                    }
                if (cs == nullptr)
                    continue;
                float tc[3], inside = 1e9f, rim = 0.0f, lit = 0.0f, edge = 0.0f, step = 0.0f;
                const Colour col = cs ? TINT[cs->slot] : Colour(0xff9aa3b4);
                tc[0] = col.getFloatRed(), tc[1] = col.getFloatGreen(), tc[2] = col.getFloatBlue();
                if (cs) {
                    const auto r = cs->r;
                    const float dl = u - r.getX(), dr = r.getRight() - u, dt = v - r.getY(), db = r.getBottom() - v;
                    const float qx = jmax(0.0f, rad - jmin(dl, dr)), qy = jmax(0.0f, rad - jmin(dt, db));
                    inside = (qx > 0.0f && qy > 0.0f) ? rad - std::sqrt(qx * qx + qy * qy) : jmin(jmin(dl, dr), jmin(dt, db));
                    if (inside <= 0.0f)
                        continue;
                    {
                        rim = jlimit(0.0f, 1.0f, 1.0f - inside / rimW);
                        float nx = 0.0f, ny = 0.0f;
                        if (qx > 0.0f && qy > 0.0f) {
                            nx = (dl < dr ? -qx : qx), ny = (dt < db ? -qy : qy);
                            const float l = std::sqrt(nx * nx + ny * ny) + 1e-6f;
                            nx /= l, ny /= l;
                        } else {
                            const float m = jmin(jmin(dl, dr), jmin(dt, db));
                            if (m == dl) nx = -1.0f; else if (m == dr) nx = 1.0f; else if (m == dt) ny = -1.0f; else ny = 1.0f;
                        }
                        lit = -(nx * LX + ny * LY) / std::sqrt(LX * LX + LY * LY);
                        edge = jlimit(0.0f, 1.0f, 1.0f - inside / 1.8f);
                        step = std::exp(-std::pow((inside - 4.5f) / 0.7f, 2.0f));
                    }
                }
                float a[3], m[3], dp[3], o[3];
                const float bend = rim * rim * 3.0f;
                getPx(sd, jlimit(0, W - 1, x + (int)std::lround(bend * sx)), jlimit(0, H - 1, y + (int)std::lround(bend * sy)), a);
                bilin(md, (float)x * kx1, (float)y * ky1, m);
                bilin(dpd, (float)x * kx2, (float)y * ky2, dp);
                /* the plastic's own unevenness: thicker and thinner in soft clouds, a fine frosted grain */
                const float off = (float)(cs->slot * 7 + (int)(cs->r.getX() * 0.1f));
                const float cloud = 0.5f * vnoise(u / 90.0f + off, v / 90.0f) + 0.3f * vnoise(u / 34.0f + off, v / 34.0f)
                                    + 0.2f * vnoise(u / 9.0f + off, v / 45.0f);   /* (the last one streaky, as the melt flowed) */
                const float grain = (hash2(x, y) - 0.5f) * 0.035f;
                const float gu = (u - cs->r.getCentreX()) / (cs->r.getWidth() * 0.5f), gv = (v - cs->r.getCentreY()) / (cs->r.getHeight() * 0.5f);
                const float light = (1.10f - 0.14f * (gu + gv)) * (1.0f - 0.22f * jlimit(0.0f, 1.0f, (gu * gu + gv * gv) * 0.5f));
                const float clear = 0.16f;
                for (int k = 0; k < 3; k++) {
                    float under = a[k] * clear + m[k] * 0.26f + dp[k] * (0.74f - clear);
                    float c = (under * (0.08f + 0.70f * tc[k]) + tc[k] * (0.42f + 0.14f * cloud)) * (0.82f + 0.36f * cloud) * light;
                    c = c * 0.92f + tc[k] * 0.18f * (1.0f - 0.8f * jlimit(0.0f, 1.0f, gu * gu + gv * gv));   /* lit from behind */
                    c += tc[k] * 0.75f * std::exp(-inside / 4.0f) + 0.25f * std::exp(-inside / 1.6f);   /* the edges carry the light */
                    c += edge * (lit > 0.0f ? 0.50f * lit * (0.6f + 0.4f * tc[k]) : 0.20f * lit);
                    c += step * (lit > 0.0f ? 0.10f * lit : 0.05f * lit);
                    o[k] = c + grain;
                }
                {                                /* neon: the colour pushed past what paint could do */
                    const float lum = 0.3f * o[0] + 0.59f * o[1] + 0.11f * o[2];
                    for (int k = 0; k < 3; k++)
                        o[k] = lum + (o[k] - lum) * 1.45f;
                }
                setPx(dd, x, y, o);
            }
    };
    const int cores = jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::thread> th;
    for (int k = 0; k < cores; k++)
        th.emplace_back(rows, H * k / cores, H * (k + 1) / cores);
    for (auto &tt : th)
        tt.join();
    /* each LED's light, as the cloudy plastic shows it: a hot, almost white point where the LED sits, its colour
       round it falling off fast, a wide faint haze scattered in the plastic - brightest where the plastic is thin,
       stopped by the frame, and none on the controls standing on top */
    for (auto &l : leds) {
        const CaseSec *home = nullptr;
        for (auto &s2 : caseSecs)
            if (s2.r.contains(l.c))
                home = &s2;
        if (home == nullptr)
            continue;
        const float Rl = 75.0f, ppu = 2.0f;
        l.area = Rectangle<float>(Rl * 2.0f, Rl * 2.0f).withCentre(l.c);
        const int n = (int)(Rl * 2.0f * ppu);
        Image li(Image::ARGB, n, n, true);
        Image::BitmapData ld(li, Image::BitmapData::writeOnly);
        const Colour tint = TINT[home->slot];
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                const float u = l.area.getX() + ((float)x + 0.5f) / ppu, v = l.area.getY() + ((float)y + 0.5f) / ppu;
                if (!home->r.reduced(3.0f).contains(u, v))
                    continue;
                bool covered = false;
                for (auto &p : caseParts) {
                    if (p.knob) {
                        covered |= p.r.getCentre().getDistanceFrom({u, v}) < p.R * 1.02f;
                    } else
                        covered |= p.r.contains(u, v);
                    if (covered)
                        break;
                }
                if (covered)
                    continue;
                const float d = l.c.getDistanceFrom({u, v});
                const float cloud = 0.55f + 0.45f * vnoise(u / 14.0f, v / 14.0f) + 0.25f * vnoise(u / 4.0f, v / 30.0f);
                const float hot = 1.0f / (1.0f + std::pow(d / 3.2f, 2.0f));
                const float spot = std::pow(1.0f / (1.0f + std::pow(d / 9.0f, 2.0f)), 1.3f);
                const float haze = std::exp(-(d * d) / (2.0f * 36.0f * 36.0f)) * cloud;
                const float a = jlimit(0.0f, 1.0f, hot * 0.8f + spot * 0.75f + haze * 0.40f);
                if (a < 0.004f)
                    continue;
                /* the colour: white at the hot point, the LED's own close by, mixed into the plastic's further out */
                const float w = jlimit(0.0f, 1.0f, hot * 1.4f);
                const Colour mixc = l.col.interpolatedWith(tint.brighter(0.4f), jlimit(0.0f, 0.6f, d / 120.0f)).interpolatedWith(Colours::white, w * 0.45f);
                ld.setPixelColour(x, y, mixc.withAlpha(a));
            }
        l.light = li;
    }
}

/* a key of clear frosted plastic (an old phone's): the light comes through it, it glows from below when lit */
void drawClearKey(Graphics &g, Rectangle<float> r, float corner, bool lit, bool down, uint32 seed, Colour glow)
{
    Random rnd((int64)seed);
    if (down)
        r = r.translated(0.5f, 1.0f);
    Path k;
    k.addRoundedRectangle(r, corner);
    DropShadow(Colours::black.withAlpha(down ? 0.3f : 0.45f), down ? 3 : 5, {1, down ? 1 : 3}).drawForPath(g, k);
    if (lit) {                           /* the light under it, spilling round its edge */
        ColourGradient og(glow.withAlpha(0.45f), r.getCentreX(), r.getCentreY(), glow.withAlpha(0.0f), r.getCentreX() + r.getWidth() * 0.9f, r.getCentreY(), true);
        g.setGradientFill(og);
        g.fillRoundedRectangle(r.expanded(r.getWidth() * 0.25f), corner * 1.5f);
    }
    g.setColour(Colour(0xffdfeaf2).withAlpha(lit ? 0.80f : 0.66f));
    g.fillPath(k);
    {
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(k);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.45f), r.getX(), r.getY(), Colour(0xff40506a).withAlpha(0.35f), r.getRight(), r.getBottom(), false));
        g.fillRect(r);
        if (lit) {
            ColourGradient ig(glow.brighter(0.4f).withAlpha(0.85f), r.getCentreX(), r.getCentreY(), glow.withAlpha(0.15f), r.getCentreX() + jmax(r.getWidth(), r.getHeight()) * 0.6f, r.getCentreY(), true);
            g.setGradientFill(ig);
            g.fillRect(r);
        }
        for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 25.0f); i++) {   /* the frost */
            g.setColour((rnd.nextBool() ? Colours::white : Colour(0xff5a6a80)).withAlpha(0.06f + 0.06f * rnd.nextFloat()));
            g.fillRect(r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 0.8f, 0.8f);
        }
        /* a thumb's polish in the middle, grime along the bottom */
        auto c = r.getCentre().translated((rnd.nextFloat() - 0.5f) * r.getWidth() * 0.2f, (rnd.nextFloat() - 0.5f) * r.getHeight() * 0.2f);
        ColourGradient th(Colours::white.withAlpha(0.18f), c.x, c.y, Colours::white.withAlpha(0.0f), c.x + r.getWidth() * 0.35f, c.y, true);
        g.setGradientFill(th);
        g.fillEllipse(Rectangle<float>(r.getWidth() * 0.7f, r.getHeight() * 0.6f).withCentre(c));
        for (int i = 0; i < 8; i++) {
            g.setColour(Colour(0xff3a3020).withAlpha(0.15f + 0.2f * rnd.nextFloat()));
            g.fillEllipse(r.getX() + rnd.nextFloat() * r.getWidth(), r.getBottom() - 2.5f - rnd.nextFloat() * 2.0f, 1.2f, 1.0f);
        }
        /* the gloss: the softbox, top left */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.55f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getX(), r.getY() + r.getHeight() * 0.45f, false));
        g.fillRoundedRectangle(r.reduced(r.getWidth() * 0.12f, 0.0f).withHeight(r.getHeight() * 0.42f).translated(0.0f, 1.2f), corner * 0.8f);
    }
    g.setColour(Colours::white.withAlpha(0.7f));   /* its rim */
    g.drawRoundedRectangle(r.reduced(0.5f), corner, 0.9f);
    g.setColour(Colour(0xff28324a).withAlpha(0.4f));
    g.drawRoundedRectangle(r.reduced(0.5f).translated(0.4f, 0.6f), corner, 0.7f);
}

void drawClearWear(Graphics &g, Rectangle<float> r, float px)
{
    Random rnd(1998);
    auto P = [&](float mx, float my) { return Point<float>(r.getX() + mx * r.getWidth(), r.getY() + my * r.getHeight()); };
    /* the studio's softbox mirrored in the clear top, upper left: soft-edged, fading downwards */
    const auto sb = Rectangle<float>(P(0.05f, 0.03f), P(0.36f, 0.30f));
    for (int i = 0; i < 14; i++) {
        auto e = sb.expanded((float)i * 7.0f, (float)i * 5.0f);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.013f), e.getX(), e.getY(), Colours::white.withAlpha(0.0f), e.getX(), e.getBottom() + 60.0f, false));
        g.fillRoundedRectangle(e, 30.0f + (float)i * 6.0f);
    }
    {                                    /* and the lamp, small and far, upper right */
        auto c = P(0.80f, 0.05f);
        ColourGradient cg(Colours::white.withAlpha(0.10f), c.x, c.y, Colours::white.withAlpha(0.0f), c.x + 180.0f, c.y, true);
        g.setGradientFill(cg);
        g.fillEllipse(Rectangle<float>(360.0f, 130.0f).withCentre(c));
    }
    /* polishing swirls, seen mostly where the light is */
    for (int i = 0; i < 240; i++) {
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        const float rr = 30.0f + rnd.nextFloat() * 220.0f, a0 = rnd.nextFloat() * 6.283f, len = 0.08f + 0.35f * rnd.nextFloat();
        const bool lit = sb.expanded(120.0f).contains(c);
        Path arc;
        arc.addCentredArc(c.x, c.y, rr, rr, 0.0f, a0, a0 + len, true);
        g.setColour(Colours::white.withAlpha((lit ? 0.10f : 0.035f) * (0.5f + rnd.nextFloat())));
        g.strokePath(arc, PathStrokeType(px));
    }
    for (int i = 0; i < 12; i++) {       /* a few real scratches */
        auto a = P(rnd.nextFloat(), rnd.nextFloat());
        const float ang = rnd.nextFloat() * 3.1416f, len = 15.0f + rnd.nextFloat() * 90.0f;
        g.setColour(Colours::white.withAlpha(0.14f + 0.12f * rnd.nextFloat()));
        g.drawLine(a.x, a.y, a.x + std::cos(ang) * len, a.y + std::sin(ang) * len, px * 1.2f);
    }
    for (int i = 0; i < 3; i++) {        /* fingerprints: faint ridges of grease */
        auto c = P(0.1f + 0.8f * rnd.nextFloat(), 0.2f + 0.7f * rnd.nextFloat());
        const float ang = rnd.nextFloat() * 3.1416f;
        Graphics::ScopedSaveState s(g);
        g.addTransform(AffineTransform::rotation(ang, c.x, c.y));
        for (int k = 1; k < 16; k++) {
            const float a = (float)k * 1.4f;
            g.setColour(Colours::white.withAlpha(0.05f * (1.0f - (float)k / 16.0f)));
            g.drawEllipse(Rectangle<float>(a * 1.6f, a * 2.1f).withCentre(c), px);
        }
    }
    /* dust on the top: specks, thicker along the walls; each with its own little shadow */
    for (int i = 0; i < 420; i++) {
        Point<float> c;
        if (rnd.nextFloat() < 0.5f || caseSecs.empty())
            c = P(rnd.nextFloat(), rnd.nextFloat());
        else {
            auto s = caseSecs[(size_t)rnd.nextInt((int)caseSecs.size())].r;
            if (rnd.nextBool())
                c = {rnd.nextBool() ? s.getX() + rnd.nextFloat() * 5.0f : s.getRight() - rnd.nextFloat() * 5.0f, s.getY() + rnd.nextFloat() * s.getHeight()};
            else
                c = {s.getX() + rnd.nextFloat() * s.getWidth(), rnd.nextBool() ? s.getY() + rnd.nextFloat() * 5.0f : s.getBottom() - rnd.nextFloat() * 5.0f};
        }
        const float rr = px * (0.5f + 1.2f * rnd.nextFloat());
        g.setColour(Colours::black.withAlpha(0.12f));
        g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c.translated(px * 0.8f, px * 0.8f)));
        g.setColour(Colour(0xff9a968c).withAlpha(0.45f + 0.35f * rnd.nextFloat()));
        g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(c));
    }
    for (int i = 0; i < 4; i++) {        /* lint */
        Path f;
        auto c = P(rnd.nextFloat(), rnd.nextFloat());
        f.startNewSubPath(c);
        for (int k = 0; k < 6; k++)
            f.lineTo(c += Point<float>((rnd.nextFloat() - 0.5f) * 7.0f, (rnd.nextFloat() - 0.5f) * 7.0f));
        g.setColour(Colour(0xff8f8a80).withAlpha(0.35f));
        g.strokePath(f, PathStrokeType(px * 0.9f, PathStrokeType::curved));
    }
}

void drawClearEdge(Graphics &g, Rectangle<float> r)
{
    /* the case's thick clear rim: its cut bright along the top and left, a deeper band inside it */
    for (int i = 0; i < 10; i++) {
        auto e = r.reduced((float)i + 0.5f);
        const float a = 0.30f * std::pow(1.0f - (float)i / 10.0f, 1.6f);
        g.setColour(Colours::white.withAlpha(a));
        g.drawLine(e.getX(), e.getY(), e.getRight(), e.getY(), 1.0f);
        g.drawLine(e.getX(), e.getY(), e.getX(), e.getBottom(), 1.0f);
        g.setColour(Colour(0xff2a4a58).withAlpha(a * 0.8f));
        g.drawLine(e.getX(), e.getBottom(), e.getRight(), e.getBottom(), 1.0f);
        g.drawLine(e.getRight(), e.getY(), e.getRight(), e.getBottom(), 1.0f);
    }
    g.setColour(Colours::white.withAlpha(0.9f));
    g.drawLine(r.getX() + 0.5f, r.getY() + 0.5f, r.getRight(), r.getY() + 0.5f, 1.0f);
    g.drawLine(r.getX() + 0.5f, r.getY() + 0.5f, r.getX() + 0.5f, r.getBottom(), 1.0f);
}


/* the case's frame: dark brushed steel round every tile, the openings chamfered, a screw at the corners */
void drawClearFrame(Graphics &g, Rectangle<float> r)
{
    Path frame;
    frame.setUsingNonZeroWinding(false);
    frame.addRectangle(r);
    for (auto &s : caseSecs)
        frame.addRoundedRectangle(s.r, 6.0f);
    {
        Graphics::ScopedSaveState st(g);
        g.reduceClipRegion(frame);
        g.setGradientFill(ColourGradient(Colour(0xff6c7078), r.getX(), r.getY(), Colour(0xff2a2c32), r.getRight(), r.getBottom(), false));
        g.fillRect(r);
        Random rnd(77);
        for (int i = 0; i < (int)(r.getHeight() * 2.5f); i++) {   /* brushed */
            float y = r.getY() + rnd.nextFloat() * r.getHeight(), x = r.getX() + rnd.nextFloat() * r.getWidth();
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.03f + 0.04f * rnd.nextFloat()));
            g.fillRect(x - 200.0f, y, 200.0f + rnd.nextFloat() * 500.0f, 0.6f);
        }
        ColourGradient lamp(Colours::white.withAlpha(0.16f), r.getX() + r.getWidth() * 0.2f, r.getY(), Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.7f, r.getY() + r.getHeight() * 0.6f, true);
        g.setGradientFill(lamp);
        g.fillRect(r);
        /* polished strips along the top and the bottom: the lamp mirrored in them, a bright streak and its falloff */
        float lowest = r.getY(), highest = r.getBottom();
        for (auto &s : caseSecs)
            lowest = jmax(lowest, s.r.getBottom()), highest = jmin(highest, s.r.getY());
        for (auto band : {Rectangle<float>(r.getX(), lowest + 3.0f, r.getWidth(), r.getBottom() - lowest - 3.0f),
                          Rectangle<float>(r.getX(), r.getY(), r.getWidth(), highest - 3.0f)}) {
            if (band.getHeight() < 4.0f)
                continue;
            const bool top = band.getY() <= r.getY() + 0.5f;   /* (the top: a dark smoked plate under the name and the displays) */
            g.setGradientFill(top ? ColourGradient(Colour(0xff2e3036), band.getX(), band.getY(), Colour(0xff15161a), band.getX(), band.getBottom(), false)
                                  : ColourGradient(Colour(0xffa8adb6), band.getX(), band.getY(), Colour(0xff3a3d44), band.getX(), band.getBottom(), false));
            g.fillRect(band);
            ColourGradient st(Colours::white.withAlpha(top ? 0.12f : 0.55f), band.getX() + band.getWidth() * 0.28f, band.getCentreY(), Colours::white.withAlpha(0.0f), band.getX() + band.getWidth() * 0.62f, band.getCentreY(), true);
            g.setGradientFill(st);
            g.fillRect(band.withHeight(band.getHeight() * 0.45f).translated(0.0f, band.getHeight() * 0.12f));
            for (int i = 0; i < (int)(band.getHeight() * 3.0f); i++) {
                float y = band.getY() + rnd.nextFloat() * band.getHeight();
                g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.04f + 0.05f * rnd.nextFloat()));
                g.fillRect(band.getX(), y, band.getWidth(), 0.5f);
            }
        }
    }
    for (auto &s : caseSecs) {
        auto o = s.r;
        /* the frame's lip throws a shadow onto the tile along the top and left */
        {
            Graphics::ScopedSaveState st(g);
            Path in;
            in.addRoundedRectangle(o, 6.0f);
            g.reduceClipRegion(in);
            g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.45f), o.getX(), o.getY(), Colours::transparentBlack, o.getX() + 7.0f, o.getY() + 7.0f, false));
            g.fillRect(o.withHeight(8.0f));
            g.fillRect(o.withWidth(8.0f));
        }
        /* the tile's light leaking out over the frame's seam */
        {
            const Colour tc = TINT[s.slot];
            for (int i = 6; i >= 1; i--) {
                g.setColour(tc.brighter(0.3f).withAlpha(0.07f * (7.0f - (float)i) / 6.0f + 0.02f));
                g.drawRoundedRectangle(o.expanded((float)i * 1.3f), 7.0f + (float)i, 2.0f);
            }
        }
        /* the chamfer: lit along the bottom and right (it faces the lamp there), dark along the top and left */
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.7f), o.getX(), o.getY(), Colours::white.withAlpha(0.45f), o.getRight(), o.getBottom(), false));
        g.drawRoundedRectangle(o.expanded(1.2f), 7.0f, 2.2f);
    }
    /* screws where the frame's bars meet */
    std::vector<Point<float>> sc;
    for (auto &s : caseSecs)
        for (auto q : {s.r.getTopLeft().translated(-5.0f, -5.0f), s.r.getTopRight().translated(5.0f, -5.0f), s.r.getBottomLeft().translated(-5.0f, 5.0f),
                       s.r.getBottomRight().translated(5.0f, 5.0f)}) {
            if (!r.reduced(3.0f).contains(q))
                continue;
            bool near = false;
            for (auto &p : sc)
                near |= p.getDistanceFrom(q) < 12.0f;
            if (!near)
                sc.push_back(q);
        }
    for (auto &p : sc) {
        const float rr = 3.6f;
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillEllipse(Rectangle<float>(rr * 2.4f, rr * 2.4f).withCentre(p.translated(0.6f, 0.9f)));
        g.setGradientFill(ColourGradient(Colour(0xffd8d8dc), p.x - rr, p.y - rr, Colour(0xff4a4a50), p.x + rr, p.y + rr, false));
        g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(p));
        g.setColour(Colours::black.withAlpha(0.6f));
        const float a = (p.x * 0.37f + p.y * 0.11f);
        g.drawLine(p.x - std::cos(a) * rr * 0.65f, p.y - std::sin(a) * rr * 0.65f, p.x + std::cos(a) * rr * 0.65f, p.y + std::sin(a) * rr * 0.65f, 0.9f);
    }
}

void drawClearVignette(Graphics &g, Rectangle<float> r)
{
    /* the photo: the studio window mirrored in the glossy top as two long soft bands, and a fine grain over all */
    {
        Graphics::ScopedSaveState st(g);
        g.addTransform(AffineTransform::rotation(-0.42f, r.getCentreX(), r.getCentreY()));
        for (auto b : {std::pair<float, float>{-0.18f, 90.0f}, {-0.05f, 34.0f}}) {
            const float x = r.getCentreX() + r.getWidth() * b.first;
            ColourGradient wg(Colours::white.withAlpha(0.0f), x - b.second, 0.0f, Colours::white.withAlpha(0.0f), x + b.second, 0.0f, false);
            wg.addColour(0.5, Colours::white.withAlpha(0.07f));
            g.setGradientFill(wg);
            g.fillRect(Rectangle<float>(x - b.second, r.getY() - r.getHeight(), b.second * 2.0f, r.getHeight() * 3.0f));
        }
    }
    {
        const Image grain = [] {   /* (made each time: nothing static left behind at unload) */
            Image im(Image::ARGB, 192, 192, true);
            Random rnd(5);
            for (int y = 0; y < 192; y++)
                for (int x = 0; x < 192; x++) {
                    const float v = rnd.nextFloat();
                    im.setPixelAt(x, y, (v > 0.5f ? Colours::white : Colours::black).withAlpha(std::fabs(v - 0.5f) * 0.10f));
                }
            return im;
        }();
        g.setTiledImageFill(grain, 0, 0, 1.0f);
        g.fillRect(r);
    }
    /* the photo's falloff: the lamp up left, the corners and the lower right in shade */
    ColourGradient v(Colours::transparentBlack, r.getX() + r.getWidth() * 0.32f, r.getY() + r.getHeight() * 0.25f, Colours::black.withAlpha(0.42f),
                     r.getRight() + r.getWidth() * 0.05f, r.getBottom() + r.getHeight() * 0.1f, true);
    v.addColour(0.55, Colours::black.withAlpha(0.06f));
    g.setGradientFill(v);
    g.fillRect(r);
}


/* a key cut like a flat pyramid: four facets meeting at a stud in the middle, each catching the lamp its own way.
   glass: pale cyan see-through, lit from below; else brushed silver */
void drawPyramidKey(Graphics &g, Rectangle<float> r, bool glass, bool lit, bool down, uint32 seed)
{
    Random rnd((int64)seed);
    if (down)
        r = r.translated(0.4f, 0.9f);
    const float cr = 3.0f;
    Path body;
    body.addRoundedRectangle(r, cr);
    DropShadow(Colours::black.withAlpha(down ? 0.35f : 0.55f), down ? 3 : 6, {1, down ? 1 : 3}).drawForPath(g, body);
    const Colour base = glass ? Colour(0xff86d6e6) : Colour(0xffb4b8c0);
    if (glass) {                         /* the light under the key, spilling round it */
        const Colour gl(0xff4fe6ff);
        ColourGradient og(gl.withAlpha(lit ? 0.55f : 0.22f), r.getCentreX(), r.getCentreY(), gl.withAlpha(0.0f), r.getCentreX() + r.getWidth() * 1.1f, r.getCentreY(), true);
        g.setGradientFill(og);
        g.fillEllipse(r.expanded(r.getWidth() * 0.45f, r.getHeight() * 0.3f));
    }
    /* the rim: a thin bevel all round */
    g.setGradientFill(ColourGradient(base.brighter(0.6f), r.getX(), r.getY(), base.darker(0.9f), r.getRight(), r.getBottom(), false));
    g.fillPath(body);
    const auto ir = r.reduced(2.2f);
    const auto c = ir.getCentre().translated((rnd.nextFloat() - 0.5f) * 0.6f, (rnd.nextFloat() - 0.5f) * 0.6f);
    struct F {
        Point<float> a, b;
        float light;                     /* facing the lamp (up and left) or away */
    } f[4] = {{ir.getTopLeft(), ir.getTopRight(), 1.07f}, {ir.getTopRight(), ir.getBottomRight(), 0.93f},
              {ir.getBottomRight(), ir.getBottomLeft(), 0.86f}, {ir.getBottomLeft(), ir.getTopLeft(), 1.0f}};
    const float alpha = glass ? (lit ? 0.85f : 0.72f) : 1.0f;
    for (auto &fc : f) {
        Path t;
        t.addTriangle(fc.a, fc.b, c);
        const auto mid = (fc.a + fc.b) * 0.5f;
        const Colour e = base.withMultipliedBrightness(fc.light * (glass ? 1.0f : 0.95f + 0.1f * rnd.nextFloat()));
        g.setGradientFill(ColourGradient(e.brighter(0.15f).withAlpha(alpha), mid.x, mid.y, e.darker(0.12f).withAlpha(alpha), c.x, c.y, false));
        g.fillPath(t);
        if (!glass) {                    /* brushed along the facet */
            Graphics::ScopedSaveState st(g);
            g.reduceClipRegion(t);
            for (int i = 0; i < 14; i++) {
                const float k = rnd.nextFloat();
                auto p0 = fc.a + (c - fc.a) * k, p1 = fc.b + (c - fc.b) * k;
                g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.05f + 0.05f * rnd.nextFloat()));
                g.drawLine(p0.x, p0.y, p1.x, p1.y, 0.5f);
            }
        }
    }
    if (glass && lit) {                  /* lit from below: the glass glows */
        ColourGradient ig(Colour(0xffe8fdff).withAlpha(0.75f), c.x, c.y, Colour(0xff5fe8ff).withAlpha(0.15f), c.x + ir.getWidth() * 0.7f, c.y, true);
        g.setGradientFill(ig);
        g.fillRoundedRectangle(ir, 1.5f);
    }
    /* the ridges: lit where they face up and left, dark where they face away */
    g.setColour(Colours::white.withAlpha(glass ? 0.28f : 0.25f));
    g.drawLine(ir.getX(), ir.getY(), c.x, c.y, 0.6f);
    g.drawLine(ir.getRight(), ir.getY(), c.x, c.y, 0.4f);
    g.setColour(Colours::black.withAlpha(0.14f));
    g.drawLine(ir.getRight(), ir.getBottom(), c.x, c.y, 0.7f);
    g.drawLine(ir.getX(), ir.getBottom(), c.x, c.y, 0.5f);
    /* the lamp along the top edge, the stud in the middle */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(glass ? 0.65f : 0.5f), ir.getCentreX(), ir.getY(), Colours::white.withAlpha(0.0f), ir.getCentreX() + ir.getWidth() * 0.45f, ir.getY(), true));
    g.fillRect(ir.withHeight(2.0f).reduced(ir.getWidth() * 0.08f, 0.0f));
    g.setColour(Colours::white.withAlpha(0.9f));
    g.fillEllipse(Rectangle<float>(2.2f, 2.2f).withCentre(c));
    g.setColour(Colours::black.withAlpha(0.35f));
    g.drawEllipse(Rectangle<float>(3.0f, 3.0f).withCentre(c.translated(0.4f, 0.5f)), 0.5f);
    g.setColour(glass ? Colour(0xffc8f8ff).withAlpha(0.85f) : Colours::white.withAlpha(0.45f));   /* the rim: glass carries the light to its edge */
    g.drawRoundedRectangle(r.reduced(0.5f), cr, glass ? 1.1f : 0.6f);
}

/* the polished stainless rim round the whole case: rounded corners, the lamp in it in bright patches, hairline
   scratches, a screw in each corner */
void drawClearRim(Graphics &g, Rectangle<float> r)
{
    const float w = 10.0f, rad = 22.0f;
    Path outer, inner, ring;
    outer.addRoundedRectangle(r, rad);
    {                                    /* beyond the rounded corners: the dark room */
        Path corners;
        corners.setUsingNonZeroWinding(false);
        corners.addRectangle(r);
        corners.addPath(outer);
        g.setColour(Colour(0xff0a0a0c));
        g.fillPath(corners);
    }
    ring.setUsingNonZeroWinding(false);
    ring.addRoundedRectangle(r, rad);
    ring.addRoundedRectangle(r.reduced(w), rad - w);
    {
        Graphics::ScopedSaveState st(g);
        g.reduceClipRegion(ring);
        g.setGradientFill(ColourGradient(Colour(0xffd6d9de), r.getX(), r.getY(), Colour(0xff4a4d54), r.getRight(), r.getBottom(), false));
        g.fillRect(r);
        Random rnd(4711);
        for (int i = 0; i < 900; i++) {  /* brushed, and scratched */
            float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.05f + 0.08f * rnd.nextFloat()));
            const bool horiz = std::min(y - r.getY(), r.getBottom() - y) < w + 1.0f;
            if (horiz)
                g.fillRect(x, y, 6.0f + rnd.nextFloat() * 40.0f, 0.5f);
            else
                g.fillRect(x, y, 0.5f, 6.0f + rnd.nextFloat() * 40.0f);
        }
        /* the lamp: hot patches along the top, a long soft one down the left */
        for (auto p : {std::pair<float, float>{0.20f, 1.0f}, {0.56f, 0.7f}, {0.83f, 0.9f}}) {
            const float x = r.getX() + r.getWidth() * p.first;
            ColourGradient hg(Colours::white.withAlpha(0.95f * p.second), x, r.getY() + 4.0f, Colours::white.withAlpha(0.0f), x + 60.0f, r.getY() + 4.0f, true);
            g.setGradientFill(hg);
            g.fillRect(Rectangle<float>(140.0f, 14.0f).withCentre({x, r.getY() + 5.0f}));
        }
        ColourGradient lg(Colours::white.withAlpha(0.6f), r.getX() + 5.0f, r.getY() + r.getHeight() * 0.3f, Colours::white.withAlpha(0.0f), r.getX() + 5.0f, r.getY() + r.getHeight() * 0.7f, true);
        g.setGradientFill(lg);
        g.fillRect(r.withWidth(w));
    }
    /* its two edges: the outer one bright, the inner one a dark groove */
    g.setColour(Colours::white.withAlpha(0.7f));
    g.drawRoundedRectangle(r.reduced(0.6f), rad, 1.0f);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(r.reduced(w), rad - w, 1.4f);
    g.setColour(Colours::white.withAlpha(0.25f));
    g.drawRoundedRectangle(r.reduced(w + 1.2f), rad - w, 0.8f);
    /* the corner screws: chrome, cross-headed, each turned its own way */
    for (auto q : {r.getTopLeft().translated(16.0f, 16.0f), r.getTopRight().translated(-16.0f, 16.0f), r.getBottomLeft().translated(16.0f, -16.0f),
                   r.getBottomRight().translated(-16.0f, -16.0f)}) {
        const float rr = 6.0f;
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillEllipse(Rectangle<float>(rr * 2.5f, rr * 2.5f).withCentre(q.translated(0.8f, 1.2f)));
        g.setGradientFill(ColourGradient(Colour(0xff9a9ea6), q.x - rr * 1.2f, q.y - rr * 1.2f, Colour(0xff2a2c30), q.x + rr * 1.2f, q.y + rr * 1.2f, false));
        g.fillEllipse(Rectangle<float>(rr * 2.4f, rr * 2.4f).withCentre(q));   /* the washer */
        g.setGradientFill(ColourGradient(Colour(0xfff4f4f6), q.x - rr, q.y - rr, Colour(0xff5a5c62), q.x + rr, q.y + rr, false));
        g.fillEllipse(Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre(q));
        g.setColour(Colours::white.withAlpha(0.8f));
        g.fillEllipse(Rectangle<float>(rr * 0.8f, rr * 0.5f).withCentre(q.translated(-rr * 0.4f, -rr * 0.5f)));
        const float a = q.x * 0.21f + q.y * 0.07f;
        g.setColour(Colour(0xff1a1b1e));
        for (float k : {0.0f, 1.5708f})
            g.drawLine(q.x - std::cos(a + k) * rr * 0.6f, q.y - std::sin(a + k) * rr * 0.6f, q.x + std::cos(a + k) * rr * 0.6f, q.y + std::sin(a + k) * rr * 0.6f, 1.3f);
    }
}

} // namespace s23
