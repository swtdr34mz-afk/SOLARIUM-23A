/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
#include "PluginEditor.h"
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "PatchFolderIO.h"
#include "WindowSize.h"
#include "Dark.h"

using namespace s23;
using namespace juce;

/* a small key of the bottom strip, as PHONE looks (OUTS, SKIN); `left`: kept free for a mark */
static void stripKey(Graphics &g, Rectangle<float> r, const String &text, bool hover = false, float left = 0.0f)
{
    const auto k = r.reduced(1.5f, 2.0f).withTrimmedBottom(0.5f);
    const Colour face = Colour(0xff232120).brighter(hover ? 0.10f : 0.0f);
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(k.translated(0.0f, 1.6f).expanded(0.6f), 4.1f);
    g.setGradientFill(ColourGradient(face.brighter(0.18f), k.getX(), k.getY(), face.darker(0.35f), k.getX(), k.getBottom(), false));
    g.fillRoundedRectangle(k, 3.5f);
    g.setColour(Colours::white.withAlpha(0.10f));
    g.drawLine(k.getX() + 3.5f, k.getY() + 0.8f, k.getRight() - 3.5f, k.getY() + 0.8f, 1.0f);
    g.setColour(Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(k, 3.5f, 1.0f);
    g.setColour(Colour(0xffe2d6b8).withAlpha(hover ? 1.0f : 0.88f));
    g.setFont(Font(FontOptions(10.0f, Font::bold)).withExtraKerningFactor(0.08f));
    g.drawText(text, k.withTrimmedLeft(left), Justification::centred);
}

/* a skin's three colours side by side: on the SKIN key and in its list */
static void drawSwatch(Graphics &g, Rectangle<float> r, int f)
{
    static const uint32 C[NFINISH][3] = {{0xffff2f6e, 0xff28c840, 0xff2f7dff}, {0xff161616, 0xffe2d7bc, 0xffc8561e}, {0xff2a6069, 0xffc98a63, 0xff6f4638},
                                         {0xff842a37, 0xffd8c29c, 0xff584169}, {0xff345591, 0xffa9c4cc, 0xff5d5190}, {0xff4a6d47, 0xffc9a878, 0xff7a5a39}};
    Path clip;
    clip.addRoundedRectangle(r, r.getHeight() * 0.3f);
    {
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(clip);
        for (int i = 0; i < 3; i++) {
            g.setColour(Colour(C[f][i]));
            g.fillRect(r.withWidth(r.getWidth() / 3.0f + 0.5f).translated(r.getWidth() / 3.0f * (float)i, 0.0f));
        }
    }
    g.setColour(Colours::white.withAlpha(0.25f));
    g.strokePath(clip, PathStrokeType(jmax(0.5f, r.getHeight() * 0.05f)));
}

/* the header's controls: the program (click: the list), its arrows, SAVE, the readout */
struct SolarisEditor::Header : Component {
    SolarisEditor &ed;
    explicit Header(SolarisEditor &e) : ed(e) {}
    Rectangle<float> logo() const { return {22.0f, 10.0f, 330.0f, 44.0f}; }
    Rectangle<float> prog() const { return {560.0f, 15.0f, 300.0f, 32.0f}; }
    Rectangle<float> prev() const { return {522.0f, 18.0f, 26.0f, 26.0f}; }
    Rectangle<float> next() const { return {872.0f, 18.0f, 26.0f, 26.0f}; }
    Rectangle<float> save() const { return {912.0f, 18.0f, 26.0f, 26.0f}; }
    Rectangle<float> read() const { return {1000.0f, 15.0f, 520.0f, 32.0f}; }
    /* the mouse on the name plate: the readout says what a click does there */
    bool overName = false;
    static String skinHint() { return String("SKIN: ") + finishName(finish()) + "   -   CLICK TO CHANGE"; }
    void hover(bool on)
    {
        if (on == overName)
            return;
        overName = on;
        setMouseCursor(on ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
    void mouseMove(const MouseEvent &e) override { hover(logo().contains(e.position)); }
    void mouseExit(const MouseEvent &) override { hover(false); }
    void paintDark(Graphics &g)          /* (logo, arrows and frames are in the panel's picture and print) */
    {
        const int p = ed.proc.getCurrentProgram();
        drawDarkLcd(g, String(p + 1).paddedLeft('0', 2) + "   " + ed.proc.getProgramName(p).toUpperCase(), prog().reduced(12.0f, 0.0f), 18.5f, Justification::left);
        const auto r = read().reduced(14.0f, 0.0f);
        if (auto t = ed.learnText(); t.isNotEmpty())
            drawDarkLcd(g, t.toUpperCase(), r, 14.5f, Justification::left);
        else if (overName)
            drawDarkLcd(g, skinHint(), r, 14.5f, Justification::left, 0.85f);
        else if (ed.inHand) {
            drawDarkLcd(g, ed.inHand->getName(40).toUpperCase(), r.withTrimmedRight(r.getWidth() * 0.4f), 14.5f, Justification::left, 0.72f);
            drawDarkLcd(g, ed.inHand->getCurrentValueAsText().toUpperCase(), r.withTrimmedLeft(r.getWidth() * 0.62f), 14.5f, Justification::right);
        }
    }
    void paint(Graphics &g) override
    {
        if (darkSkin())
            return paintDark(g);
        drawLogo(g, logo());
        drawLegend(g, juce::String::fromUTF8("drone  ·  ambient\nmicrotonal"), {360.0f, 16.0f, 140.0f, 32.0f}, 10.5f);
        drawLcd(g, prog());
        g.setColour(lcdText());
        g.setFont(font(Face::mono, 17.0f));
        int p = ed.proc.getCurrentProgram();
        g.drawText(String(p + 1).paddedLeft('0', 2) + "  " + ed.proc.getProgramName(p), prog().reduced(10.0f, 0.0f),
                   Justification::centredLeft, true);
        for (int d : {-1, 1}) {
            auto a = d < 0 ? prev() : next();
            drawButton(g, a, false, false, false);
            Path t;
            const bool clear = clearCase();   /* (CLEAR: the arrow printed on the key itself, clear of the rim) */
            auto c = a.getCentre().translated(0.0f, clear ? 0.0f : -20.0f);
            const float k = clear ? 0.8f : 1.0f;
            t.addTriangle(c.x + 5.0f * k * (float)d, c.y, c.x - 4.0f * k * (float)d, c.y - 5.0f * k, c.x - 4.0f * k * (float)d, c.y + 5.0f * k);
            g.setColour(clear ? Colour(0xff1a2230).withAlpha(0.85f) : ink());
            g.fillPath(t);
        }
        drawButton(g, save(), false, false, true);
        if (clearCase())
            drawLegend(g, "SAVE", save().withY(save().getBottom() + 1.0f).withHeight(10.0f).expanded(8.0f, 0.0f), 7.5f);
        else
            drawLegend(g, "save", save().translated(0.0f, -20.0f), 10.0f);
        drawLcd(g, read());
        if (auto t = ed.learnText(); t.isNotEmpty()) {   /* MIDI learn: what it waits for, or what it has learned */
            g.setFont(font(Face::mono, 14.0f));
            g.setColour(lcdText());
            g.drawFittedText(t, read().reduced(12.0f, 0.0f).toNearestInt(), Justification::centredLeft, 1, 0.6f);
        } else if (overName) {
            g.setFont(font(Face::mono, 14.0f));
            g.setColour(lcdText());
            g.drawFittedText(skinHint(), read().reduced(12.0f, 0.0f).toNearestInt(), Justification::centredLeft, 1, 0.6f);
        } else if (ed.inHand) {
            g.setFont(font(Face::mono, 14.0f));
            g.setColour(lcdText().withAlpha(0.75f));
            g.drawText(ed.inHand->getName(40), read().reduced(12.0f, 0.0f), Justification::centredLeft, true);
            g.setColour(lcdText());
            g.drawText(ed.inHand->getCurrentValueAsText(), read().reduced(12.0f, 0.0f), Justification::centredRight, true);
        }
    }
    void mouseDown(const MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())        /* (a right click changes nothing) */
            return;
        int n = ed.proc.programCount(), p = ed.proc.getCurrentProgram();
        if (prog().contains(e.position))
            ed.programMenu();
        else if (prev().expanded(4.0f).contains(e.position))
            ed.proc.setCurrentProgram((p + n - 1) % n);
        else if (next().expanded(4.0f).contains(e.position))
            ed.proc.setCurrentProgram((p + 1) % n);
        else if (save().expanded(4.0f).contains(e.position))
            ed.saveProgram();
        else if (logo().contains(e.position))   /* (the name plate: the panel's finish) */
            ed.finishMenu(*this);
        repaint();
    }
};

SolarisEditor::SolarisEditor(SolarisProcessor &p) : AudioProcessorEditor(&p), proc(p)
{
    s23::printScale = 1.7f;              /* (the desktop panel's print: larger, readable on a 1080p screen too) */
    acquireResources();
    setFinish(proc.uiFinish.load());
    look.tint();
    setLookAndFeel(&look);
    Builder b{proc.apvts, page, this};
    b.keys = &proc.keyboardState;
    b.meters.light = [this] { return proc.light.load(); };
    b.meters.lfo = [this](int l) { return proc.lfo[l].load(); };
    b.meters.voice = [this](int v) { return proc.voice[v].load(); };
    b.meters.step = [this] { return proc.seqStep.load(); };

    /* rows 1-2 (since 1.9, SOLARIUM-23A's own order): the four drones as one block on the left; the signal's column
       in the middle - the effector, the filters and the distortion, the mixer; on the right the voices to play,
       VCO A and B over the two chaos drones */
    b.classic(1, {16, 64, 300, 290});
    b.classic(2, {324, 64, 300, 290});
    b.classic(4, {16, 362, 300, 290});
    b.classic(5, {324, 362, 300, 290});
    b.effector({632, 64, 296, 290});
    b.filter({632, 362, 296, 142});
    b.mixer({632, 512, 296, 140});
    b.vco(0, {936, 64, 300, 290});
    b.vco(1, {1244, 64, 300, 290});
    b.chaos(3, {936, 362, 300, 290});
    b.chaos(6, {1244, 362, 300, 290});
    /* row 3: the modulation */
    b.lfo(0, {16, 660, 190, 150});
    b.joystick({214, 660, 270, 150});
    b.sequencer({492, 660, 636, 150});
    b.light({1136, 660, 210, 150});
    b.lfo(1, {1354, 660, 190, 150});
    /* row 4: the touch plates, the drone keys, glide and tuning */
    b.plates({16, 818, 1040, 140});
    b.droneKeys({1064, 818, 260, 140});
    b.global({1332, 818, 212, 140});
    page.extra = [](Graphics &g) {
        if (darkSkin())
            return drawTag(g, {1344.0f, 967.0f, 188.0f, 24.0f});
        drawTag(g, {1330.0f, 966.0f, 200.0f, 26.0f});
        drawLegend(g, juce::String::fromUTF8("MICROTONAL DRONE MACHINE  ·  No. 23"), {24.0f, 968.0f, 360.0f, 22.0f}, 10.0f);
    };
    for (float sx : {10.0f, 780.0f, 1550.0f})   /* the panel's screws */
        for (float sy : {10.0f, 990.0f})
            page.screws.push_back({sx, sy});
    page.setSize(W, H);
    addAndMakeVisible(page);
    header = std::make_unique<Header>(*this);
    header->setBounds(0, 0, W, 60);
    page.addAndMakeVisible(*header);
    /* PHONE: the phone remote's QR code, in the bottom strip beside the model line */
    phone = proc.remote.makeButton(juce::Colour(0xffe2d6b8), juce::Colour(0xff232120));
    phone->setBounds(372, 967, 92, 24);
    page.addAndMakeVisible(*phone);
    /* OUTS: the mixer's channels on outputs of their own (the host switches them on): MIX keeps every channel in the
     * main mix as well, SPLIT takes a channel with its own output out of it */
    struct OutsKey : juce::Component, juce::SettableTooltipClient {
        SolarisProcessor &p;
        explicit OutsKey(SolarisProcessor &pp) : p(pp)
        {
            setTooltip("OUTS: MIX - every channel in the main output. SPLIT - a channel whose own output is on in the DAW "
                       "(Drone 1-6, VCO A, VCO B) plays only there.");
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void paint(juce::Graphics &g) override
        {
            stripKey(g, getLocalBounds().toFloat(), p.splitOuts.load() ? "OUTS: SPLIT" : "OUTS: MIX");
        }
        void mouseUp(const juce::MouseEvent &e) override
        {
            if (!e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition())) {
                p.splitOuts = !p.splitOuts.load();
                repaint();
            }
        }
    };
    outs = std::make_unique<OutsKey>(proc);
    outs->setBounds(472, 967, 104, 24);
    page.addAndMakeVisible(*outs);
    /* SKIN: the shown look's colours and name; a click lists them all */
    struct SkinKey : Component, SettableTooltipClient {
        SolarisEditor &ed;
        bool hover = false;
        explicit SkinKey(SolarisEditor &e) : ed(e)
        {
            setTooltip("SKIN: how the panel looks. Click to choose one; every project keeps its own, new ones start with the last chosen.");
            setMouseCursor(MouseCursor::PointingHandCursor);
        }
        void paint(Graphics &g) override
        {
            stripKey(g, getLocalBounds().toFloat(), String("SKIN: ") + finishName(finish()), hover, 28.0f);
            drawSwatch(g, {9.0f, 7.0f, 20.0f, 9.0f}, finish());
        }
        void mouseEnter(const MouseEvent &) override { hover = true; repaint(); }
        void mouseExit(const MouseEvent &) override { hover = false; repaint(); }
        void mouseUp(const MouseEvent &e) override
        {
            if (!e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition()))
                ed.finishMenu(*this);
        }
    };
    skin = std::make_unique<SkinKey>(*this);
    skin->setBounds(584, 967, 134, 24);
    page.addAndMakeVisible(*skin);
    makeShade();                         /* (the section zoom's veil, hidden until a section is zoomed) */
    page.onSection = [this](int i) { zoomTo(i); };
    for (auto *c : page.getChildren())
        if (dynamic_cast<Lamp *>(c) || dynamic_cast<Plates *>(c))
            lamps.push_back(c);

    /* the size it was left at, read before the window is made resizable; a new instance (still at the default
     * size): the size last used anywhere */
    float s = proc.uiScale.load();
    if (std::abs(s - 0.8f) < 1e-4f)
        s = juce::jlimit(0.5f, 1.5f, (float)winsize::last("SOLARIUM-23A", 0.8));
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)W / (double)H);
    setResizeLimits(W / 2, H / 2, (int)(W * 1.5f), (int)(H * 1.5f));
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    startTimerHz(30);
    help.withManual(kManual, juce::String::fromUTF8("SOLARIUM-23A"));
    addAndMakeVisible(help);
    help.place(0.6127f, 0.03f, 0.012f);   /* ? + Ko-fi centred between SAVE and the strip */
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<s23::Knob *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<s23::Switch *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<s23::Cartridge *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<s23::FxLabel *>(&c)) f = k->tip();
        return f;
    });
}

SolarisEditor::~SolarisEditor()
{
    keepSize();
    stopTimer();
    page.removeChildComponent(header.get());   /* (the header is the editor's own; the page deletes the rest) */
    page.removeChildComponent(phone.get());    /* (so is PHONE) */
    page.removeChildComponent(outs.get());     /* (and OUTS) */
    page.removeChildComponent(skin.get());     /* (and SKIN) */
    page.deleteAllChildren();
    setLookAndFeel(nullptr);
    look.setDefaultSansSerifTypeface(nullptr);
    releaseResources();                  /* (the last editor: the fonts and pictures go now, not at unload) */
}

/* the zoom's veil: the panel around the shown section darkened (a click there, or on the X, shows the whole panel
   again); the section itself takes the clicks as ever */
struct SolarisEditor::Shade : Component {
    SolarisEditor &ed;
    Rectangle<float> hole;               /* (the section, in the editor's coordinates) */
    explicit Shade(SolarisEditor &e) : ed(e) { setInterceptsMouseClicks(true, false); }
    Rectangle<float> closeBox() const
    {
        float d = jlimit(26.0f, 40.0f, hole.getWidth() * 0.05f);
        return {hole.getRight() - d * 0.55f, hole.getY() - d * 0.45f, d, d};
    }
    bool hitTest(int x, int y) override
    {
        Point<float> p((float)x, (float)y);
        return closeBox().contains(p) || !hole.contains(p);
    }
    void paint(Graphics &g) override
    {
        Path veil;
        veil.addRectangle(getLocalBounds().toFloat());
        veil.addRoundedRectangle(hole.expanded(3.0f), 6.0f);
        veil.setUsingNonZeroWinding(false);
        g.setColour(Colours::black.withAlpha(0.72f));
        g.fillPath(veil);
        auto c = closeBox();             /* the X: a round bone-coloured button */
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillEllipse(c.translated(0.0f, 2.0f));
        g.setColour(Colour(0xffd8d2c4));
        g.fillEllipse(c);
        g.setColour(Colour(0xff151515));
        auto x = c.reduced(c.getWidth() * 0.32f);
        g.drawLine({x.getTopLeft(), x.getBottomRight()}, 2.4f);
        g.drawLine({x.getTopRight(), x.getBottomLeft()}, 2.4f);
    }
    void mouseDown(const MouseEvent &) override { ed.zoomTo(-1); }
    void mouseMove(const MouseEvent &e) override
    {
        setMouseCursor(closeBox().contains(e.position) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    }
};

void SolarisEditor::makeShade()
{
    shade = std::make_unique<Shade>(*this);
    addChildComponent(*shade);
}

AffineTransform SolarisEditor::pageTransform(int section) const
{
    const float s = (float)getWidth() / (float)W;
    if (section < 0 || section >= (int)page.sections.size())
        return AffineTransform::scale(s);
    /* the section (and a margin) as large as the window allows, in its middle; at most 4 times the panel's size */
    auto r = page.sections[(size_t)section].r.expanded(14.0f);
    float z = jmin((float)getWidth() / r.getWidth(), (float)getHeight() / r.getHeight(), s * 4.0f);
    float tx = ((float)getWidth() - r.getWidth() * z) * 0.5f - r.getX() * z;
    float ty = ((float)getHeight() - r.getHeight() * z) * 0.5f - r.getY() * z;
    return AffineTransform::scale(z).translated(tx, ty);
}

void SolarisEditor::zoomTo(int section)
{
    if (section == zoomed)
        section = -1;                    /* (its tab again: back) */
    zoomed = section;
    animFrom = page.getTransform();
    animTo = pageTransform(section);
    animStart = Time::getMillisecondCounterHiRes() - (isShowing() ? 0.0 : 1000.0);   /* (not on screen: no animation) */
    getProperties().set("liveResize", true);   /* (while it moves: everything only stretched) */
    page.setZoom({});
    if (section >= 0) {
        shade->setVisible(true);
        shade->toFront(false);
    }
    anim.startTimerHz(60);
    animate();
}

void SolarisEditor::animate()
{
    double t = jlimit(0.0, 1.0, (Time::getMillisecondCounterHiRes() - animStart) / 220.0);
    float e = (float)(1.0 - std::pow(1.0 - t, 3.0));   /* (eases out) */
    auto lerp = [e](float a, float b) { return a + (b - a) * e; };
    AffineTransform m(lerp(animFrom.mat00, animTo.mat00), 0.0f, lerp(animFrom.mat02, animTo.mat02),
                      0.0f, lerp(animFrom.mat11, animTo.mat11), lerp(animFrom.mat12, animTo.mat12));
    page.setTransform(m);
    auto *sh = static_cast<Shade *>(shade.get());
    if (zoomed >= 0) {
        sh->hole = page.sections[(size_t)zoomed].r.transformedBy(m);
        sh->repaint();
    }
    if (t >= 1.0) {
        anim.stopTimer();
        getProperties().set("liveResize", false);
        if (zoomed >= 0)
            page.setZoom(page.sections[(size_t)zoomed].r);
        else
            sh->setVisible(false);
        page.repaint();
    }
}

void SolarisEditor::paint(Graphics &g)
{
    if (frozen.isValid()) {              /* (being resized: the panel's picture, stretched) */
        g.setImageResamplingQuality(Graphics::lowResamplingQuality);
        g.drawImage(frozen, getLocalBounds().toFloat());
    } else
        g.fillAll(Colours::black);
}

void SolarisEditor::resized()
{
    help.place(0.6127f, 0.03f, 0.012f);   /* ? + Ko-fi centred between SAVE and the strip */
    float s = (float)getWidth() / (float)W;
    const bool onScreen = isShowing();   /* (before the window is up - the host setting its first size - there is
                                            nothing to stretch: no picture taken, the panel drawn once, sharp) */
    if (sized && onScreen && zoomed < 0 && !frozen.isValid() && page.isVisible() && page.getWidth() > 0) {
        /* the window is being dragged larger or smaller: the panel as one picture, taken once at the size it had,
           only stretched while it moves (drawing ~200 controls afresh at every step made it judder); drawn sharp
           again once it has come to rest */
        float before = page.getTransform().getScaleFactor();
        float dpi = 1.0f;
        if (auto *d = Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds()))
            dpi = (float)d->scale;
        frozen = page.createComponentSnapshot(page.getLocalBounds(), true, jlimit(0.5f, 4.0f, before * dpi));
        page.setVisible(false);
    }
    page.setTransform(pageTransform(zoomed));
    if (shade) {
        shade->setBounds(getLocalBounds());
        if (zoomed >= 0)
            static_cast<Shade *>(shade.get())->hole = page.sections[(size_t)zoomed].r.transformedBy(page.getTransform());
    }
    if (sized && onScreen) {
        getProperties().set("liveResize", true);
        resizeTicks = 0;
        repaint();
    }
    if (!sized || (bool)getProperties()["fitting"])   /* (shrunk only to fit this screen: the size chosen stays kept) */
        return;
    proc.uiScale = s;
    sizeChanged = true;
    if (!onScreen)
        keepSize();
}

void SolarisEditor::keepSize()
{
    if (!sizeChanged)
        return;
    sizeChanged = false;
    winsize::remember("SOLARIUM-23A", (double)proc.uiScale.load());   /* (the size for new instances) */
}

void SolarisEditor::settle()
{
    keepSize();
    getProperties().set("liveResize", false);
    frozen = {};
    page.setVisible(true);
    page.repaint();
}

void SolarisEditor::timerCallback()
{
    if (int i = watch.poll(proc); i >= 0) if (auto *rp = dynamic_cast<juce::RangedAudioParameter *>(proc.getParameters()[i])) touched(*rp);
    if ((bool)getProperties()["liveResize"] && !anim.isTimerRunning() && ++resizeTicks > 8)   /* ~0.25 s at rest: sharp again */
        settle();
    for (auto *c : lamps) {              /* only what has moved */
        if (auto *l = dynamic_cast<Lamp *>(c)) {
            if (l->changed())
                l->repaint();
        } else if (auto *p = dynamic_cast<Plates *>(c)) {
            if (p->changed())
                p->repaint();
        } else
            c->repaint();
    }
    /* the header: only when its program or the value in hand changes */
    int pr = proc.getCurrentProgram();
    if (proc.mapChanged.exchange(false)) {   /* a CC learned or forgotten: shown, and kept for the next instance */
        if (int l = proc.lastLearned.exchange(-1); l >= 0) {
            shownLearned = l;
            learnedAt = Time::getMillisecondCounterHiRes();
        }
        auto f = File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("SOLARIUM-23A").getChildFile("midimap.txt");
        f.getParentDirectory().createDirectory();
        f.replaceWithText(proc.midiMap());
    }
    String key = String(pr) + proc.getProgramName(pr) + (inHand ? inHand->getName(40) + inHand->getCurrentValueAsText() : String()) + learnText();
    if (key != headerKey) {
        headerKey = key;
        header->repaint();
    }
}

int SolarisEditor::ccFor(RangedAudioParameter &p) { return proc.ccFor(sol::paramIndex(p.paramID.toRawUTF8())); }
bool SolarisEditor::isLearning(RangedAudioParameter &p)
{
    int i = sol::paramIndex(p.paramID.toRawUTF8());
    return i >= 0 && proc.learningParam() == i;
}
void SolarisEditor::learn(RangedAudioParameter *p)
{
    proc.learn(p != nullptr ? sol::paramIndex(p->paramID.toRawUTF8()) : -1);
    shownLearned = -1;
}
void SolarisEditor::forget(RangedAudioParameter &p) { proc.forget(sol::paramIndex(p.paramID.toRawUTF8())); }

String SolarisEditor::learnText() const
{
    int l = proc.learningParam();
    if (l >= 0 && l < sol::NPARAMS)
        return "MIDI LEARN " + String(sol::PARAMS[l].shortName).toUpperCase() + ": MOVE A KNOB";
    if (shownLearned >= 0 && Time::getMillisecondCounterHiRes() - learnedAt < 2500.0)
        return "CC " + String(proc.ccFor(shownLearned)) + " -> " + String(sol::PARAMS[shownLearned].shortName).toUpperCase();
    return {};
}

void SolarisEditor::touched(RangedAudioParameter &p)
{
    inHand = &p;
    header->repaint();
}

void SolarisEditor::programMenu()
{
    PopupMenu m;
    for (int i = 0; i < sol::numPresets(); i++)
        m.addItem(i + 1, String(i + 1).paddedLeft('0', 2) + "  " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    if (!proc.userPresets.empty()) {
        m.addSeparator();
        m.addSectionHeader("YOUR OWN");
        swtd::presets::addGrouped(m, proc.userCategories, proc.getCurrentProgram() - sol::numPresets(), [&](PopupMenu &t, int u) {
            int i = sol::numPresets() + u;
            t.addItem(i + 1, String(i + 1).paddedLeft('0', 2) + "  " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
        });
    }
    m.addSeparator();
    m.addItem(-2, "Open the presets folder");
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(header.get()), [this, here = juce::Component::SafePointer<juce::Component>(this)](int r) {
        if (r == 0 || here == nullptr) return;   /* (nothing chosen, or the window was closed under the open menu: this is gone) */
        if (r > 0)
            proc.setCurrentProgram(r - 1);
        else if (r == -2) {
            SolarisProcessor::presetFolder().createDirectory();
            SolarisProcessor::presetFolder().startAsProcess();
        }
        header->repaint();
    });
}

void SolarisEditor::finishMenu(Component &at)
{
    PopupMenu m;
    m.addSectionHeader("SKIN");
    for (int f : FINISH_ORDER) {
        if (f == F_RELIC)
            m.addSeparator();
        Image pic(Image::ARGB, 60, 30, true, SoftwareImageType());
        {
            Graphics pg(pic);
            drawSwatch(pg, {3.0f, 4.0f, 54.0f, 22.0f}, f);
        }
        PopupMenu::Item it(String(finishName(f)) + (f == finish() ? "   (shown)" : ""));   /* (a picture takes the tick's place) */
        it.itemID = f + 1;
        auto d = std::make_unique<DrawableImage>();
        d->setImage(pic);
        it.image = std::move(d);
        m.addItem(std::move(it));
    }
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&at), [this](int r) {
        if (r > 0) {
            setFinish(r - 1);
            proc.uiFinish = r - 1;
            winsize::rememberFinish("SOLARIUM-23A", r - 1);   /* (new instances start with it too) */
            proc.updateHostDisplay(AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));   /* (the project: changed, so it is saved) */
            releaseDark();               /* (only the shown panel's pictures are kept) */
            look.tint();
            page.invalidate();
            for (auto *c : page.getChildren())
                c->repaint();
            repaint();
        }
    });
}

void SolarisEditor::saveProgram()
{
    auto *w = new AlertWindow("SAVE", "The sound as it is now, under a name of its own (the same name again replaces it):",
                              MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", proc.getProgramName(proc.getCurrentProgram()));
    w->addButton("SAVE", 1, KeyPress(KeyPress::returnKey));
    w->addButton("CANCEL", 0, KeyPress(KeyPress::escapeKey));
    pfio::addButtons(*w);   /* Folder, Import... */
    pdlg::showInside(*this, w);
    w->enterModalState(true, ModalCallbackFunction::create([this, w](int r) {
                           if (pfio::handle(r, *this, SolarisProcessor::presetFolder(), ".s23", "preset", [this] { proc.rescanUser(); header->repaint(); }))
                               return;
                           if (r == 1)
                               pdlg::checked(proc.writePreset(w->getTextEditorContents("name")), *this);
                           header->repaint();
                       }),
                       true);
}

juce::AudioProcessorEditor *SolarisProcessor::createEditor() { return new SolarisEditor(*this); }
