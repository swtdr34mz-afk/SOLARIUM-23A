# HANDOFF – facelift (branch `facelift`, draft PR #49, label hold)

- State: panel colour preview (S23_PANEL env in panelColour(), panel job in build.yml) – both are preview-only, remove before merging.
- New direction: clear acrylic case (90s see-through phone look). Concept picture: `tools/concept/clear_case.py <out.png>`
  (one drone section, joystick, LFO): board under the acrylic, neon knobs per section, frosted label pads, softbox in the acrylic.
- Next: wait for the decision on the concept, then build it into src/ui/Look.cpp (board texture as a cached image, frosted pads, cast shadows 4 mm deep).
