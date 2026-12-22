/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* The dark panels (2.3): PETROL, OXBLOOD, GLACIER, MOSS - one instrument modelled in 3D and lit by one lamp, in four
 * colours (tools/skin). The still panel is one picture, every moving part a picture of its own; the print, the values
 * and the light are drawn here, sharp at any size. */
#pragma once
#include "Look.h"

namespace s23
{
/* the lit colour, the metal's accent and the print of the dark panel shown */
juce::Colour darkLight();
juce::Colour darkAccent();
juce::Colour darkInk();
enum class DF { semi, condensed, bold, medium };
juce::Font darkFont(DF f, float size);
bool darkHeld();                         /* (tests: is any of it still held?) */
void releaseDark();                      /* the pictures and fonts let go (another finish, or the last editor closed) */

void drawDarkPanel(juce::Graphics &, juce::Rectangle<float> r);
void drawDarkPrint(juce::Graphics &);
enum class DK { hero, std, soft, bar };
DK darkKind(float width, KS style, bool choice, bool tune);
void drawDarkKnob(juce::Graphics &, juce::Rectangle<float> area, float pos, DK kind, bool ticks, juce::uint32 seed);
void drawDarkFader(juce::Graphics &, juce::Rectangle<float> r, float pos);
void drawDarkToggle(juce::Graphics &, juce::Point<float> nut, float nutWidth, bool up);
void drawDarkButton(juce::Graphics &, juce::Point<float> c, float r, bool on, bool down);
void drawDarkKey(juce::Graphics &, juce::Rectangle<float> r, bool on, bool down);
void drawDarkLed(juce::Graphics &, juce::Point<float> c, float r, float level, float room);
void drawDarkOrbit(juce::Graphics &, juce::Rectangle<float> r, float phase);
void drawDarkStick(juce::Graphics &, juce::Point<float> c, juce::Point<float> p);
void drawDarkPlate(juce::Graphics &, juce::Rectangle<float> r, bool lit, bool selected);
/* a value in a display: lit letters with their soft glow */
void drawDarkLcd(juce::Graphics &, const juce::String &, juce::Rectangle<float> r, float size, juce::Justification, float level = 1.0f);
void drawDarkText(juce::Graphics &, const juce::String &, juce::Rectangle<float> r, float size, juce::Colour, DF f = DF::semi);
} // namespace s23
