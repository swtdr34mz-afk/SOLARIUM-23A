# Dark skin (22.12.2026, branch dark-skin) – in progress

- Why: many users find the CLEAR look (bright, see-through, 90s letters) tiring. Wanted: darker, subtle, photoreal, timeless.
- tools/skin/skin.py models the whole panel in 3D (Blender Cycles, `pip install bpy pillow opencv-python-headless`) from the plugin's own
  layout: `s23_panel --layout layout.json`, then `PPU=1.6 SAMPLES=26 python3 tools/skin/skin.py layout.json petrol out.png`.
  FONTS: folder with Barlow (npm @fontsource/barlow-semi-condensed, -condensed, woff2 -> ttf). Palettes: petrol, oxblood, glacier, moss.
- Status: four palettes rendered as proposals; the choice is open.
- Next: with the chosen palette render the still panel without moving parts plus every moving part (knobs without pointer, levers, caps, LEDs) as
  pictures with alpha, put them in as a new finish (default), values and LEDs live; CLEAR and RELIC stay in the name-plate menu.

# HANDOFF – CLEAR look

- Released via PR #49 (9.12.2026): finish CLEAR (default) + RELIC. Code: src/ui/Look.cpp ("the CLEAR case"),
  Page::render / InnerGlow in Sections.*, panel pictures by the CI job `panel` (S23_LEDS=1: LEDs lit).
- Open ideas: more coloured LEDs, Voice Mixer faders and the effect cartridges in the CLEAR style, bloom, a bluish sheen on the frame.
