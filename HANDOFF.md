# HANDOFF – dark skins (22.12.2026, PR #81)

- PETROL (default for new instances and for older projects that had CLEAR), OXBLOOD, GLACIER, MOSS; RELIC and CLEAR stay in the
  name-plate menu. Saved as `uiSkin` in the project; the numbers in `enum Finish` never change.
- Code: src/ui/Dark.* (still panel = one JPEG, moving parts = one PNG sheet, print / values / light drawn live).
- Pictures from tools/skin (needs `pip install bpy`, the Barlow fonts): `s23_panel --layout layout.json`, then
  `MODE=print PRINT=src/ui/DarkPrint.inc skin.py layout.json petrol x`, `MODE=parts PARTS_INC=src/ui/DarkParts.inc ... <pal>-parts.png`,
  `MODE=bg PPU=2.4 SAMPLES=30 ... <pal>-panel.png` (JPEG quality 91). A control moved or renamed: print and bg again for all four.
- SKIN key in the bottom strip (`SkinKey`, PluginEditor.cpp), its list is `finishMenu`.
- Checks: `s23_panel --skinkey --skins --close --labels`; `S23_INUSE=1 S23_FINISH=2..5 s23_panel out.png 2` shows everything lit.

# HANDOFF – CLEAR look

- Released via PR #49 (9.12.2026): finish CLEAR (default) + RELIC. Code: src/ui/Look.cpp ("the CLEAR case"),
  Page::render / InnerGlow in Sections.*, panel pictures by the CI job `panel` (S23_LEDS=1: LEDs lit).
- Open ideas: more coloured LEDs, Voice Mixer faders and the effect cartridges in the CLEAR style, bloom, a bluish sheen on the frame.
