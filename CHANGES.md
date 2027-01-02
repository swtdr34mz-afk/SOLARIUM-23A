# SOLARIUM-23A – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.8
- Closing the plugin window while a menu is open no longer risks a crash <!-- no-announce -->

## 2.7
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 2.6
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->

## 2.5
- The toggle switches are rebuilt as real 3D models: up and down now read at a glance. <!-- no-announce -->

## 2.4
- New SKIN key at the bottom, next to PHONE and OUTS: one click lists all six looks with their colours. Clicking the SOLARIUM name still works too.
- New since 2.3: PETROL, a dark panel in petrol, slate and rust with copper caps and one warm light. Every plate, knob, lever and key is modelled in 3D and lit by one studio lamp, easy on the eyes for long sessions.
- And three more dark skins: OXBLOOD (wine red and champagne), GLACIER (midnight blue and ice), MOSS (forest green and brass). The old CLEAR and RELIC looks are still there.

## 2.3
- A new look: PETROL, a dark panel in petrol, slate and rust with copper caps and one warm light. Every plate, knob, lever and key is modelled in 3D and lit by one studio lamp, easy on the eyes for long sessions.
- Three more dark skins: OXBLOOD (wine red and champagne), GLACIER (midnight blue and ice), MOSS (forest green and brass). Click the SOLARIUM name at the top left to choose; the old CLEAR and RELIC looks are still in the list.
- All lettering is calm, sharp and evenly sized, at any window size.

## 2.2
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.1
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.0
- Version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 1.12
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.11.22
- Touch controller: HOLD (under EDIT). With it on, a tap latches a plate on, a second tap lets it go, so each note can drone on its own. The drone voices already have their HOLD switches.

## 1.11.21
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 1.11.20
- Filters: the resonance gives out towards the very top, as an analogue filter's does - no piercing whistle with FREQ and RES all the way up. Below 10 kHz as before. <!-- no-announce -->

## 1.11.19
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.11.18
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: a project keeps its program by name; the split outputs are guarded against broken values like the main pair. <!-- no-announce -->

## 1.11.17
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.11.16
- Sound: a new output stage keeps dense drones clean - a limiter rides the level instead of bending the wave, a little low-end weight, shrill highs tamed (never past -3 dBFS). <!-- no-announce -->

## 1.11.15
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.11.14
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.11.13
- Fixed: the skin you choose (RELIC or CLEAR) is kept - a new instance starts with the one you last chose, and the project tells the DAW it changed, so it is saved with it

## 1.11.12
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.11.11
- BEND RANGE now goes up to 24 and 48 semitones, so slides on an MPE controller land on the right pitch

## 1.11.10
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 1.11.9
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 1.11.8
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 1.11.7
- Lighter on the CPU: the plate editor redraws only when something in it changes <!-- no-announce -->

## 1.11.6
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 1.11.5
- Click the SOLARIUM-23A name plate to switch the panel's finish between CLEAR and RELIC again

## 1.11.4
- CLEAR: the names are now chunky plastic capitals in 90s colours, glued on one by one - a few slipped, one broken off

## 1.11.3
- No more crash when closing the plugin or the host: the lit case's lamp pictures now go with the last window

## 1.11.2
- No more hang when closing FL Studio with the plugin loaded: no settings object is left over for the moment the host unloads it
- Section zoom by clicking a section's name is now off by default (switch it on with the ? button), as in the other plugins

## 1.11.1
- The names on the panel are now printed on it: screen-print ink under the panel's wear, no longer floating over it
- No more cut-off or half-hidden names: each name fits its room and keeps clear of lines, parts and other names
- One calm size for all control names
- Toggle switches no longer show a square around them over the lit case
- Step sequencer: stages and clock moved up a little, so stages clears the depth knob

## 1.11.0
- New look: CLEAR - every section a tile of cloudy neon plastic lit from behind, set in a brushed-steel frame with a polished rim; boards, wires and coiled cords half seen inside, four LEDs blinking under the plastic
- Chrome knobs that mirror the neon round them, pyramid-cut keys (cyan glass on the touch strip, brushed silver for the drone voices), a glowing ON key per oscillator
- The orbit display tidied: the dome under DRIFT, its three modes listed beside it
- The old black panel stays as RELIC in the finish menu

## 1.10.0
 New: separate outputs - Drone 1-6, VCO A and VCO B each get a stereo output of their own (switch them on in the DAW). OUTS in the bottom strip: MIX keeps everything in the main output too, SPLIT plays a channel with its own output only there

## 1.9.10
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.9.9
- Tests: a click test (wave, the effects, BLEND, DIST, a cutoff jump while the drones sound) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 1.9.8
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.9.7
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 1.9.6
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 1.9.5
- Opens much faster: each toggle switch picture is traced once and shared, instead of once per switch
- No extra full panel picture taken while the window is first being set up
- The window size you choose is kept again: fitting the window to a smaller screen no longer overwrites it
- The window may open as large as the screen allows (only shrunk when it really does not fit)
- The size is written once the window is let go, not at every step of the drag

## 1.9.4
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.9.3
New toggle switches: real 3D chrome toggles (from HEXENKESSEL) - washer, hex nut, threaded bushing and a polished bat, traced pixel by pixel with soft shadows and reflections. A little larger, and easy to read both up and down.

## 1.9.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.9.1
Photorealistic knobs: every cap is now lit pixel by pixel like a real object - the knurl's diamonds catch the lamp, the polished edge gleams, the spun faces show the lathe's bow-tie of light, the rubber stays matt and the bakelite chicken-heads shine like old plastic.
Drawn on all CPU cores, sharp at any window size.
## 1.9.0
A new look of its own: the panel is laid out by what the parts do - the four drones together on the left, the signal's way down the middle (effects, filters and distortion, mixer), the voices to play on the right (VCO A and B over the two chaos drones).
New knobs: machined, knurled aluminium with an anodised face and an engraved amber line, copper ones on the effects, soft rubber grips with a dot for the small ones, and bakelite chicken-heads for every choice.
The mixer has real faders now.
Only the look changed: every control does what it did, and your projects and presets sound the same.
## 1.8.2
- Larger print on the panel: the legends and the small value windows (waveform, LFO and sequencer destinations, ranges) are easier to read, also on a 1080p screen.

## 1.8.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.8.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.7.0
New: PHONE REMOTE. Click PHONE in the bottom strip, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the voice mixer as faders, the holds, both filters, distortion and the Dual Effector, the joystick as two big faders, the LFOs, the light, the sequencer, POLY and the presets - for playing a drone from the couch. Nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.6.0
New: **POLY**. A switch in KEYS / TUNING turns VCO A and B into six voices, one per key, each with its own envelope, glide and a little analog drift of its own. Play chords, or let notes ring on while you play the next. Off (the default) is the one voice as before, as on the original instrument, so your projects and patches sound exactly as they did.
Thanks to PEZ Sessions for the idea.

## 1.5.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.5.1
Easier to read: the panel's print is almost half again as large - the knobs' and switches' names, the sections' titles a little, the keys' notes and the effects' names; long names are fitted to their place.

## 1.5.0
New: MIDI Learn built right into the plugin, so it works in every host (also in Unify, the standalone app, or DAWs without their own MIDI learn). Right-click a knob or switch, choose **MIDI Learn**, then move a knob on your controller. Done. The display shows what is happening. **Forget CC** in the same menu removes it again. Your mappings are saved with the project, and a new instance starts with the mappings you used last.
The right-click menu also has your DAW's own items (its MIDI learn, automation) and, on choice knobs, the list of choices.

## 1.4.0
Sharing sounds made easy: the SAVE window has two new buttons.
- **Folder** opens the folder with your own presets in Explorer, Finder or the file manager.
- **Import...** takes in presets from someone else: pick one or more `.s23` files, or a `.zip` of them. They show up in the list right away; a preset you already have is not replaced.

## 1.3.5
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.3.4
New: zoom into any section. Click a section's name tab (with the small magnifier) and that section fills the window, sharp and fully playable. Great on small laptop screens. Click outside it, on the X, or on the tab again to see the whole panel.

## 1.3.3
Resizing the window is smooth now. Before, the whole panel was redrawn at every step while you dragged its corner, so it stuttered badly. Now the panel is only stretched while you drag and drawn sharp again the moment you let go.

## 1.3.2
New: SOLARIUM-23A for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.3.1
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.3
(see the release page on GitHub)
