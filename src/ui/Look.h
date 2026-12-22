/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* SOLARIUM-23A's look: a heavy-aged relic. A black, rough steel panel with decades of wear (scratches, scuffs to the
 * primer, chipped edges, grime, rust at the screws), bone print worn thin, black bakelite / brushed aluminium / bone /
 * oxide-red caps, dulled chrome toggles, push buttons, drone keys, old glass light sensors, amber LCDs, brass touch
 * plates. Fonts embedded (Fira Sans, Anonymous Pro: SIL OFL, fonts/). */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace s23
{
/* the knobs' caps */
enum class KS { black, slate, light, blue, red };
/* the switches */
enum class SW { toggle, button, buttonGrey, key };
/* where a section sits (only the touch field is drawn differently: black) */
enum class Sec { panel, field };

/* the panel's finish */
/* CLEAR: the see-through case; RELIC: the old black panel; the four dark ones (2.3, Dark.h): the panel modelled in 3D.
 * (The numbers are saved in projects: new ones only at the end) */
enum Finish { F_CLEAR, F_RELIC, F_PETROL, F_OXBLOOD, F_GLACIER, F_MOSS, NFINISH };
const int FINISH_ORDER[] = {F_PETROL, F_OXBLOOD, F_GLACIER, F_MOSS, F_RELIC, F_CLEAR};   /* (as the menu lists them) */
bool darkSkin();
const char *finishName(int f);
void setFinish(int f);
int finish();
juce::Colour panelColour();
juce::Colour ink();                      /* the print: black, or white on the blue panel */
juce::Colour lcdText();
juce::Colour inkOn();
juce::Colour fieldInk();                 /* the print on the touch field */                    /* the print on a bar of the print's colour */

/* The CLEAR case (2.0): every section a piece of cloudy coloured see-through plastic, a different colour each, the
 * insides half seen through it; the print in neon ink; the knobs greys and frosted white; the keys clear frosted. */
bool clearCase();
void setCaseSections(const std::vector<std::pair<juce::Rectangle<float>, juce::String>> &s);
int caseGroup(juce::Point<float> p);     /* the colour slot of the section at p (-1: outside any) */
juce::Colour caseTint(int slot);
juce::Colour caseInk(int slot);
inline int inkSlot = -1;                 /* the section the next print belongs to (its neon ink); -1: neon yellow */
void drawClearFloor(juce::Graphics &, juce::Rectangle<float> r);
/* the LEDs inside (red, yellow, cyan, green), each blinking its own way; their glow is drawn live over the case */
struct InnerLed {
    juce::Point<float> c;
    juce::Colour col;
    int pattern;
    juce::Rectangle<float> area;          /* (its light: the plastic it brightens, page units) */
    juce::Image light;                    /* (that light, the controls on top cut out of it) */
};
const std::vector<InnerLed> &innerLeds();
float innerLedLevel(int pattern, double seconds);
inline bool innerLedsLit = false;       /* (pictures: every LED at its brightest) */
void drawInnerGlow(juce::Graphics &, const InnerLed &, float level);
struct CasePart {
    juce::Rectangle<float> r;            /* where it sits (page units) */
    bool knob;                           /* a knob: a neon block under it, a round shadow */
    float R;                             /* (a knob's radius) */
    juce::Rectangle<float> all;          /* the whole control with its legend */
    bool nut = false;                    /* a toggle: round, but no pot under it (only its shadow) */
};
void drawClearInside(juce::Graphics &, const std::vector<CasePart> &parts, const std::vector<juce::Rectangle<float>> &print);
/* the plastic itself, pixel by pixel over what is beneath: coloured, a little hazy, deeper at its rim, the rim lit */
void clearPlastic(juce::Image &img, const juce::AffineTransform &pageToImage);
void drawClearWear(juce::Graphics &, juce::Rectangle<float> r, float px);
void drawClearEdge(juce::Graphics &, juce::Rectangle<float> r);
void drawClearFrame(juce::Graphics &, juce::Rectangle<float> r);
void drawClearVignette(juce::Graphics &, juce::Rectangle<float> r);
void drawClearRim(juce::Graphics &, juce::Rectangle<float> r);
void drawPyramidKey(juce::Graphics &, juce::Rectangle<float> r, bool glass, bool lit, bool down, juce::uint32 seed);
juce::Colour titleInk();
void drawClearKey(juce::Graphics &, juce::Rectangle<float> r, float corner, bool lit, bool down, juce::uint32 seed,
                  juce::Colour glow = juce::Colour(0xff7dffb0));

enum class Face { label, title, logo, mono };
/* the print's size: the desktop panel prints its legends larger than set, readable at the window's usual size (the
 * panel is mostly shown at about 0.8 of its size); 1 for pictures made of the panel alone */
inline float printScale = 1.0f;
/* the letters' own outline (their ink, not the font's box), set on a baseline starting at x = 0 */
juce::Rectangle<float> textInk(const juce::String &s, float size, float squeeze);
/* a name printed on the panel: screen-printed ink, a little uneven, sitting on the surface (not a crisp overlay);
 * centred on x, standing on the baseline y */
void drawPrint(juce::Graphics &g, const juce::String &s, juce::Point<float> baseline, float size, float squeeze);
/* the fonts and pictures: held from the first editor's opening to the last one's closing */
void acquireResources();
void releaseResources();
juce::Font font(Face f, float height);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override;
    juce::Font getPopupMenuFont() override { return font(Face::label, 15.0f); }
    void tint();                         /* the menus in the shown finish's colours */
    void drawPopupMenuBackground(juce::Graphics &, int w, int h) override;
};

void drawPanel(juce::Graphics &, juce::Rectangle<float> r);
void drawWear(juce::Graphics &, juce::Rectangle<float> r, float px);   /* over the print (px: a screen pixel in panel units) */
void drawPanelEdge(juce::Graphics &, juce::Rectangle<float> r);
const juce::Image &coatTile(float pixelsPerUnit);   /* the coat's relief, made for this density (tiles seamlessly) */
void drawScrew(juce::Graphics &, juce::Point<float> c, float r);
void drawSection(juce::Graphics &, juce::Rectangle<float> r, const juce::String &title, Sec s);
juce::Rectangle<float> sectionTab(juce::Rectangle<float> r, const juce::String &title);   /* its name tab (click: zoom) */
void drawKnob(juce::Graphics &, juce::Rectangle<float> r, float pos, KS style, bool bipolar, bool ticks, bool choice = false,
              juce::uint32 seed = 0);   /* choice: a chicken-head; seed: this knob's own little differences */
void drawFader(juce::Graphics &, juce::Rectangle<float> r, float pos, juce::uint32 seed = 0);
void drawToggle(juce::Graphics &, juce::Rectangle<float> r, bool up);
extern int switchSeed;   /* (which nut and lever the next switch gets: set from its place) */
void drawSwitch(juce::Graphics &, juce::Point<float> centre, float size, bool up);   /* (size 1: its washer 20 points wide) */
void drawButton(juce::Graphics &, juce::Rectangle<float> r, bool on, bool down, bool lens);
void drawDroneKey(juce::Graphics &, juce::Rectangle<float> r, bool on, bool down);
void drawLed(juce::Graphics &, juce::Point<float> c, float r, float level, juce::Colour col);
void drawDome(juce::Graphics &, juce::Rectangle<float> r, float level);
void drawOrbit(juce::Graphics &, juce::Rectangle<float> r, float phase);   /* five LEDs round a dark well */
void drawOrbitWell(juce::Graphics &, juce::Rectangle<float> r);            /* (its still part) */
juce::Point<float> orbitLed(juce::Rectangle<float> r, float phase, float *ledR);   /* (where an LED is, its size) */
const juce::Colour ORBIT_LED{0xffffa630};
void drawLcd(juce::Graphics &, juce::Rectangle<float> r);
void drawLegend(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float size = 11.0f,
                juce::Colour c = juce::Colours::transparentBlack);
void drawTag(juce::Graphics &, juce::Rectangle<float> r);   /* the maker's tag (res/swtdr34mz-tag.png), in the print */
void drawLogo(juce::Graphics &, juce::Rectangle<float> r);
const juce::Colour RED_LED{0xffff4a24}, AMBER_LED{0xffffa820}, BLUE_LED{0xffffa820};
} // namespace s23
