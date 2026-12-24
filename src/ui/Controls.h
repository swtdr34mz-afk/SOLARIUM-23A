/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* The panel's controls, each tied to host parameters: a knob (on a choice it steps, its value in a small LCD), a
 * switch (a metal toggle, a round push button, a drone key), the joystick (X and Y), a cartridge slot (an effect
 * program), the touch plates, a lamp (an LED, the light sensor). Touching one reports it, for the readout. */
#pragma once
#include "Look.h"
#include "Dark.h"
#include "../SwtdHelp.h"
#include <array>
#include <cmath>
#include "../../common/SwtdPicture.h"

namespace s23
{
using APVTS = juce::AudioProcessorValueTreeState;

/* while the window is being resized, everything already drawn is only stretched (drawn afresh once it is let go:
   the editor sets the property "liveResize" on itself) */
bool liveResizing(const juce::Component &);

/* a control's picture, drawn at the screen's pixel density and only again when its look (key) changes */
/* a control on the panel: its name is printed on the panel (Page::legends), not drawn by the control itself */
inline bool printedLegend(const juce::Component &c) { return (bool)c.getProperties()["printedLegend"]; }

struct Snap {
    juce::Image img;
    float scale = 0.0f;
    juce::String key;
    template <class Draw> void paint(juce::Component &c, juce::Graphics &g, const juce::String &k, Draw draw)
    {
        const float sc = juce::jlimit(1.0f, 8.0f, (float)g.getInternalContext().getPhysicalPixelScaleFactor());
        const bool fits = std::fabs(sc - scale) < 0.01f || liveResizing(c);
        if (!img.isValid() || k != key || !fits || img.getWidth() < 1) {
            scale = sc;
            key = k;
            img = swtd::picture(juce::Image::ARGB, juce::jmax(1, (int)std::ceil((float)c.getWidth() * sc)),
                              juce::jmax(1, (int)std::ceil((float)c.getHeight() * sc)), true);
            juce::Graphics ig(img);
            ig.addTransform(juce::AffineTransform::scale((float)img.getWidth() / (float)juce::jmax(1, c.getWidth()),
                                                         (float)img.getHeight() / (float)juce::jmax(1, c.getHeight())));
            draw(ig);
        }
        g.drawImage(img, c.getLocalBounds().toFloat());
    }
};

/* the plugin's own MIDI learn, as the editor offers it to the controls' right-click menu */
struct MidiLearner {
    virtual ~MidiLearner() = default;
    virtual int ccFor(juce::RangedAudioParameter &) = 0;   /* -1: none */
    virtual bool isLearning(juce::RangedAudioParameter &) = 0;
    virtual void learn(juce::RangedAudioParameter *) = 0;  /* nullptr: stop */
    virtual void forget(juce::RangedAudioParameter &) = 0;
};
/* how a control's right-click menu is shown (the last argument kept alive until it closes) */
extern std::function<void(juce::PopupMenu &, juce::Component &, std::shared_ptr<void>)> showControlMenu;

struct Touch {
    virtual ~Touch() = default;
    virtual void touched(juce::RangedAudioParameter &) = 0;
};

class Knob : public juce::Slider
{
public:
    Knob(APVTS &, const juce::String &id, const juce::String &legend, KS style, Touch *);
    void paint(juce::Graphics &) override;
    void paintFace(juce::Graphics &);
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    juce::RangedAudioParameter &param;
    juce::String legend;
    KS style;
    bool ticks = false;                  /* a printed scale around it */
    bool fader = false;                  /* a vertical fader (set by Builder::fader) */
    bool printed() const { return printedLegend(*this); }
    bool showValue = false;              /* the value in an LCD under it (a choice: always) */
    float knobSize = 0.0f;               /* 0: as large as fits */
    juce::Rectangle<float> knobArea() const;

private:
    bool bipolar = false;
    Touch *touch;
    Snap snap;
    std::unique_ptr<APVTS::SliderAttachment> att;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = &param; f.label = legend; return f; }
};

class Switch : public juce::Component
{
public:
    Switch(APVTS &, const juce::String &id, const juce::String &legend, SW style, Touch *);
    void paint(juce::Graphics &) override;
    void paintFace(juce::Graphics &);
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    juce::RangedAudioParameter &param;
    juce::String legend;
    SW style;
    bool momentary = false;              /* on while pressed (the drone keys), else a press switches it */
    bool on() const { return param.getValue() >= 0.5f; }
    bool printed() const { return printedLegend(*this); }
    juce::Rectangle<float> bodyArea() const;   /* what stands on the panel: the switch's nut, the button, the key */

private:
    Touch *touch;
    bool down = false;
    juce::ParameterAttachment att;
    Snap snap;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = &param; f.label = legend; return f; }
};

class XYPad : public juce::Component
{
public:
    XYPad(APVTS &, const juce::String &xid, const juce::String &yid, Touch *);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    juce::RangedAudioParameter &px, &py;

private:
    void moveTo(juce::Point<float>);
    Touch *touch;
    juce::ParameterAttachment ax, ay;
    bool dragging = false;
};

/* a cartridge slot: the program of one side (the cartridge in the slot, its program in the LCD); click for the list,
 * the 1-2-3 switch for the cartridge's next program */
class Cartridge : public juce::Component
{
public:
    Cartridge(APVTS &, const juce::String &id, const juce::String &side, Touch *);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::RangedAudioParameter &param;
    int fx() const;

private:
    juce::String side;
    Touch *touch;
    juce::ParameterAttachment att;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = &param; return f; }
};

/* what X, Y or Z does on one side: follows that side's program */
class FxLabel : public juce::Component
{
public:
    FxLabel(APVTS &, const juce::String &id, const juce::String &side, int k);
    void paint(juce::Graphics &) override;
    juce::RangedAudioParameter &param;
    juce::String side;
    int k;

private:
    juce::ParameterAttachment att;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = &param; return f; }
};

/* the touch plates: twelve plates from C, the octave chosen by the two buttons, each plate tuned by its PLATE
 * parameter (+-12 semitones, free or in semitones as TUNE GRID says). EDIT: a click selects a plate (it sounds, and
 * keeps sounding while it is selected, so its tuning is heard while the NOTE knob turns) */
class Plates : public juce::Component
{
public:
    Plates(juce::MidiKeyboardState &, APVTS &, int channel);
    ~Plates() override;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void setEdit(bool on);
    bool editing() const { return edit; }
    int selectedPlate() const { return selected; }
    juce::String plateName(int i) const;   /* the note it plays now: "D3 +14 ct" */
    std::function<void()> onSelect;
    int octave = 3;                      /* C3 (48) */
    void setHold(bool on);               /* HOLD: a tap latches a plate on, a second tap lets it go */
    bool holding() const { return hold; }
    bool changed();                      /* (a plate lit or let go, a tuning, the octave: to be drawn again) */

private:
    juce::MidiKeyboardState &ks;
    APVTS &apvts;
    int channel;
    bool edit = false;
    int selected = -1, preview = -1;
    int held = -1;
    bool hold = false;
    std::array<bool, 128> latched{};     /* the notes HOLD keeps on (by note: they stay when the octave changes) */
    void releaseLatched();
    juce::int64 drawnSig = -1;
    juce::int64 signature() const;
    void select(int i);
    float offset(int i) const;           /* semitones */
    int baseNote(int i) const { return octave * 12 + 12 + i; }
    int plateAt(juce::Point<float>) const;
    juce::Rectangle<float> plate(int i) const;
    juce::Rectangle<float> arrow(int dir) const;
};

/* EDIT and NOTE for the plates: the switch, the knob that tunes the selected plate, its note in an LCD */
class PlateEditor : public juce::Component, private juce::Timer
{
public:
    PlateEditor(Plates &, APVTS &, Touch *);
    void paint(juce::Graphics &) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent &) override;

private:
    void timerCallback() override;
    Plates &plates;
    APVTS &apvts;
    Touch *touch;
    juce::Slider knob;
    juce::RangedAudioParameter *param() const;
    juce::Rectangle<float> editBox() const { return {10.0f, 4.0f, 30.0f, 30.0f}; }
    juce::Rectangle<float> holdBox() const { return {10.0f, 48.0f, 30.0f, 30.0f}; }
    juce::Rectangle<float> knobBox() const { return {60.0f, 8.0f, 78.0f, 78.0f}; }
    juce::Rectangle<float> lcdBox() const { return {6.0f, 92.0f, (float)getWidth() - 12.0f, 20.0f}; }
    double shownSig = -1.0;
};

/* anything lit: a lambda's 0..1 */
class Lamp : public juce::Component
{
public:
    enum Kind { led, dome, orbit };
    Lamp(Kind k, std::function<float()> level, juce::Colour c = RED_LED) : kind(k), level(std::move(level)), col(c)
    {
        setInterceptsMouseClicks(false, false);
    }
    /* has it moved since it was last drawn? (the editor's timer asks; a lamp at rest is not drawn again: on the Mac
       every small repaint can become one big one) */
    bool changed()
    {
        float v = level();
        bool c = kind == orbit ? std::fabs(v - shown) > 0.0015f : (int)std::lround(steps(v)) != (int)std::lround(steps(shown));
        if (c)
            shown = v;
        return c;
    }
    void paint(juce::Graphics &g) override
    {
        const float sc = juce::jlimit(1.0f, 8.0f, (float)g.getInternalContext().getPhysicalPixelScaleFactor());
        if ((std::fabs(sc - scale) > 0.01f && !(scale > 0.0f && liveResizing(*this))) || getWidth() != w || getHeight() != h || finish() != fin) {
            fin = finish();
            scale = sc;
            w = getWidth();
            h = getHeight();
            for (auto &f : frames)
                f = {};
            well = {};
            sprite[0] = sprite[1] = {};
        }
        auto r = getLocalBounds().toFloat();
        shown = level();
        if (kind == orbit && darkSkin()) {
            drawDarkOrbit(g, r, shown);
            return;
        }
        if (kind == orbit) {
            if (!well.isValid())
                well = render(r.getWidth(), r.getHeight(), [r](juce::Graphics &ig) { drawOrbitWell(ig, r); });
            g.drawImage(well, r);
            float lr = 0.0f;
            orbitLed(r, 0.0f, &lr);
            const float box = lr * 7.4f;
            for (int k = 0; k < 5; k++) {
                auto &sp = sprite[k == 0 ? 0 : 1];
                if (!sp.isValid()) {
                    float lv = k == 0 ? 1.0f : 0.72f;
                    sp = render(box, box, [box, lr, lv](juce::Graphics &ig) { drawLed(ig, {box * 0.5f, box * 0.5f}, lr, lv, ORBIT_LED); });
                }
                auto p = orbitLed(r, shown + 0.2f * (float)k, nullptr);
                g.drawImage(sp, juce::Rectangle<float>(box, box).withCentre(p));
            }
            return;
        }
        int q = juce::jlimit(0, STEPS, (int)std::lround(steps(shown)));
        auto &f = frames[(size_t)q];
        if (!f.isValid()) {
            float lv = (float)q / (float)STEPS;
            f = render(r.getWidth(), r.getHeight(), [this, r, lv](juce::Graphics &ig) {
                if (darkSkin())
                    drawDarkLed(ig, r.getCentre(), r.getWidth() < 14.0f ? 3.0f : 3.6f, lv, juce::jmin(r.getWidth(), r.getHeight()) * 0.5f);
                else if (kind == dome)
                    drawDome(ig, r, lv);
                else
                    drawLed(ig, r.getCentre(), (r.getWidth() < r.getHeight() ? r.getWidth() : r.getHeight()) * 0.28f, lv, col);
            });
        }
        g.drawImage(f, r);
    }
    Kind kind;
    std::function<float()> level;
    juce::Colour col;

private:
    static constexpr int STEPS = 40;     /* the brightness in 40 steps, each drawn once */
    static float steps(float v) { return juce::jlimit(0.0f, 1.0f, v) * (float)STEPS; }
    juce::Image render(float wd, float ht, std::function<void(juce::Graphics &)> draw) const
    {
        juce::Image im = swtd::picture(juce::Image::ARGB, juce::jmax(1, (int)std::ceil(wd * scale)), juce::jmax(1, (int)std::ceil(ht * scale)), true);
        juce::Graphics ig(im);
        ig.addTransform(juce::AffineTransform::scale((float)im.getWidth() / wd, (float)im.getHeight() / ht));
        draw(ig);
        return im;
    }
    std::array<juce::Image, STEPS + 1> frames;
    int fin = -1;                        /* (the finish the pictures were drawn in) */
    juce::Image well, sprite[2];
    float scale = 0.0f, shown = -1.0f;
    int w = 0, h = 0;
};
} // namespace s23
