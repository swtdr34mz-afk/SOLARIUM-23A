/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* The panel: every section laid out on a page of 1560 x 1000 (src/ui/Sections.cpp), scaled to the window. On top
 * the logo, the program (its list, the arrows, SAVE) and the readout of the control in hand. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "ui/Sections.h"
#include "../common/SwtdPicture.h"

class SolarisEditor : public juce::AudioProcessorEditor, public s23::MidiLearner, private juce::Timer, private s23::Touch
{
public:
    static constexpr int W = 1560, H = 1000;
    explicit SolarisEditor(SolarisProcessor &);
    ~SolarisEditor() override;
    void resized() override;
    void paint(juce::Graphics &) override;
    void settle();                       /* (a resize at rest: the panel drawn sharp again) */
    bool sized = false;                      /* (resizes during the constructor keep nothing) */

private:
    void timerCallback() override;
    void touched(juce::RangedAudioParameter &) override;
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    /* MIDI learn (s23::MidiLearner) */
    int ccFor(juce::RangedAudioParameter &) override;
    bool isLearning(juce::RangedAudioParameter &) override;
    void learn(juce::RangedAudioParameter *) override;
    void forget(juce::RangedAudioParameter &) override;
    juce::String learnText() const;      /* (the readout while learning, or just after) */
    double learnedAt = 0.0;
    int shownLearned = -1;
    void programMenu();
    void saveProgram();
    void finishMenu(juce::Component &at);
    void zoomTo(int section);            /* -1: back to the whole panel */
    juce::AffineTransform pageTransform(int section) const;
    void animate();
    void makeShade();

    SolarisProcessor &proc;
    s23::Look look;
    s23::Page page;
    juce::RangedAudioParameter *inHand = nullptr;
    juce::String headerKey;
    int resizeTicks = 0;
    bool sizeChanged = false;            /* (the size to keep: written once it is let go, not at every step) */
    void keepSize();
    juce::Image frozen;                  /* (the panel's picture while the window is resized) */
    /* the section zoom: a click on a section's name tab shows it as large as the window allows */
    int zoomed = -1;
    juce::AffineTransform animFrom, animTo;
    double animStart = 0.0;
    struct Shade;
    std::unique_ptr<juce::Component> shade;
    struct Anim : juce::Timer {
        SolarisEditor &ed;
        explicit Anim(SolarisEditor &e) : ed(e) {}
        void timerCallback() override { ed.animate(); }
    } anim{*this};
    struct Header;
    std::unique_ptr<juce::Component> header;
    std::unique_ptr<juce::Component> phone, outs, skin;   /* (OUTS: MIX or SPLIT, the own outputs) */
    std::vector<juce::Component *> lamps;
private:
/* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "solaris-23", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "solaris-23" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
};
