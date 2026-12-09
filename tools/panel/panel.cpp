/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
/* The plugin's panel as a picture, drawn by its own editor without a host:  s23_panel <out.png> [scale]
 * s23_panel --rightclick: every control right-clicked and right-dragged in a (pretend) host: no value
 * may change, and in the host each control's click opens the host's menu for its parameter */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Controls.h"
#include "Sections.h"
#include <cstring>

using namespace juce;

namespace
{
int shown = 0, withLearn = 0, withHost = 0;
const AudioProcessorParameter *lastParam = nullptr;
struct Menu : HostProvidedContextMenu {
    PopupMenu getEquivalentPopupMenu() const override
    {
        PopupMenu m;
        m.addItem("Host: Learn MIDI CC", [] {});
        m.addItem("Host: Show automation", [] {});
        return m;
    }
    void showNativeMenu(Point<int>) const override {}
};
struct Host : AudioProcessorEditorHostContext {
    std::unique_ptr<HostProvidedContextMenu> getContextMenuForParameter(const AudioProcessorParameter *p) const override
    {
        lastParam = p;
        return std::make_unique<Menu>();
    }
};

bool clicks(Component &c)
{
    bool self = false, kids = false;
    c.getInterceptsMouseClicks(self, kids);
    return self;
}

int rightClicks(SolarisProcessor &proc, AudioProcessorEditor &ed, bool host)
{
    s23::showControlMenu = [](PopupMenu &m, Component &, std::shared_ptr<void>) {   /* (no screen: the menu read) */
        shown++;
        bool learn = false, hostItems = false;
        for (PopupMenu::MenuItemIterator it(m, true); it.next();) {
            learn = learn || it.getItem().text.contains("MIDI Learn");
            hostItems = hostItems || it.getItem().text.startsWith("Host:");
        }
        withLearn += learn ? 1 : 0;
        withHost += hostItems ? 1 : 0;
    };
    Host h;
    ed.setHostContext(host ? &h : nullptr);
    auto &params = proc.getParameters();
    std::vector<float> before;
    for (auto *p : params)
        before.push_back(p->getValue());
    int controls = 0, failures = 0;
    std::function<void(Component &)> walk = [&](Component &c) {
        for (auto *k : c.getChildren())
            walk(*k);
        if (&c == &ed || c.getWidth() < 4 || c.getHeight() < 4 || !clicks(c) || c.getNumChildComponents() > 0)
            return;
        controls++;
        auto src = Desktop::getInstance().getMainMouseSource();
        auto mods = ModifierKeys(ModifierKeys::rightButtonModifier);
        for (auto at : {Point<float>(c.getWidth() * 0.3f, c.getHeight() * 0.5f), Point<float>(c.getWidth() * 0.7f, c.getHeight() * 0.5f)}) {
            auto now = Time::getCurrentTime();
            MouseEvent down(src, at, mods, 1.0f, 0, 0, 0, 0, &c, &c, now, at, now, 1, false);
            MouseEvent drag(src, at + Point<float>(0.0f, -60.0f), mods, 1.0f, 0, 0, 0, 0, &c, &c, now, at, now, 1, true);
            int s0 = shown;
            c.mouseDown(down);
            c.mouseDrag(drag);
            c.mouseUp(drag);
            if (host && shown == s0 && (dynamic_cast<s23::Knob *>(&c) || dynamic_cast<s23::Switch *>(&c))) {
                std::printf("no host menu: %s\n", c.getName().toRawUTF8());
                failures++;
            }
        }
    };
    walk(ed);
    for (size_t i = 0; i < before.size(); i++)
        if (params[(int)i]->getValue() != before[i]) {
            std::printf("changed by a right click: %s\n", params[(int)i]->getName(40).toRawUTF8());
            failures++;
        }
    if (withLearn != shown || (host && withHost != shown)) {
        std::printf("menus without MIDI learn or the host's items: %d of %d / %d\n", shown - withLearn, shown, shown - withHost);
        failures++;
    }
    std::printf("%s: %d controls right-clicked, %d menus (all with MIDI learn and the host's items), %d failures\n",
                host ? "in a host" : "standalone", controls, shown, failures);
    ed.setHostContext(nullptr);
    return failures;
}
} // namespace

int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI gui;
    if (argc < 2) {
        std::fprintf(stderr, "usage: s23_panel <out.png> [scale]\n");
        return 2;
    }
    if (!std::strcmp(argv[1], "--rightclick")) {
        SolarisProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
        ed->setSize(SolarisEditor::W, SolarisEditor::H);
        int f = rightClicks(proc, *ed, true);   /* (the standalone's own choice list needs a screen) */
        return f == 0 ? 0 : 1;
    }
    if (!std::strcmp(argv[1], "--resizebench")) {   /* (the window dragged larger and smaller: ms per frame) */
        SolarisProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
        ed->setSize(SolarisEditor::W, SolarisEditor::H);
        ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        double worst = 0, sum = 0;
        for (int i = 0; i < 20; i++) {
            float s = 0.8f + 0.03f * (float)i;
            ed->setSize((int)(SolarisEditor::W * s), (int)(SolarisEditor::H * s));
            auto t0 = Time::getMillisecondCounterHiRes();
            ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
            double ms = Time::getMillisecondCounterHiRes() - t0;
            worst = jmax(worst, ms);
            sum += ms;
        }
        std::printf("resize: %.1f ms per frame on average, %.1f ms the slowest\n", sum / 20.0, worst);
        return 0;
    }
    if (!std::strcmp(argv[1], "--midilearn")) {   /* learn, turn, save, load: the plugin's own MIDI learn */
        int f = 0;
        auto block = [](SolarisProcessor &p, std::initializer_list<MidiMessage> msgs) {
            AudioBuffer<float> buf(2, 256);
            MidiBuffer mb;
            for (auto &m : msgs)
                mb.addEvent(m, 10);
            p.processBlock(buf, mb);
        };
        SolarisProcessor a;
        a.prepareToPlay(48000.0, 256);
        const int volt = sol::paramIndex("d1_volt"), cut = sol::paramIndex("fl_freq");
        a.learn(volt);
        block(a, {MidiMessage::controllerEvent(1, 21, 0)});
        if (a.ccFor(volt) != 21 || a.learningParam() != -1) { std::printf("not learned\n"); f++; }
        block(a, {MidiMessage::controllerEvent(1, 21, 127)});
        if (a.apvts.getRawParameterValue("d1_volt")->load() < 0.99f) { std::printf("CC 21 did not move VOLT\n"); f++; }
        block(a, {MidiMessage::controllerEvent(1, 21, 0)});
        if (a.apvts.getRawParameterValue("d1_volt")->load() > 0.01f) { std::printf("CC 21 did not move VOLT back\n"); f++; }
        a.learn(cut);                    /* a second CC, and the same CC taken over */
        block(a, {MidiMessage::controllerEvent(3, 74, 64)});
        a.learn(volt);
        block(a, {MidiMessage::controllerEvent(1, 22, 10)});
        if (a.ccFor(volt) != 22 || a.ccFor(cut) != 74) { std::printf("relearn wrong: %d %d\n", a.ccFor(volt), a.ccFor(cut)); f++; }
        block(a, {MidiMessage::controllerEvent(1, 0, 5)});   /* bank select is never learned */
        a.learn(cut);
        block(a, {MidiMessage::controllerEvent(1, 0, 5)});
        if (a.ccFor(cut) != 74) { std::printf("bank select learned\n"); f++; }
        a.learn(-1);
        MemoryBlock mbk;                 /* kept with the project */
        a.getStateInformation(mbk);
        SolarisProcessor b;
        b.setMidiMap({});
        b.setStateInformation(mbk.getData(), (int)mbk.getSize());
        if (b.ccFor(volt) != 22 || b.ccFor(cut) != 74) { std::printf("not restored: %s\n", b.midiMap().toRawUTF8()); f++; }
        b.forget(volt);
        if (b.ccFor(volt) != -1) { std::printf("not forgotten\n"); f++; }
        std::printf("MIDI learn: map %s, %d failures\n", a.midiMap().toRawUTF8(), f);
        return f == 0 ? 0 : 1;
    }
    if (!std::strcmp(argv[1], "--zoom") && argc > 3) {   /* s23_panel --zoom <section> <out.png> [window scale]: a section's tab clicked */
        SolarisProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
        float ws = argc > 4 ? (float)std::atof(argv[4]) : 0.75f;
        ed->setSize((int)(SolarisEditor::W * ws), (int)(SolarisEditor::H * ws));
        static_cast<SolarisEditor *>(ed.get())->settle();
        for (auto *c : ed->getChildren())
            if (auto *pg = dynamic_cast<s23::Page *>(c))
                pg->onSection(std::atoi(argv[2]));
        Image img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        File f = File::getCurrentWorkingDirectory().getChildFile(argv[3]);
        f.deleteFile();
        FileOutputStream out(f);
        return out.openedOk() && PNGImageFormat().writeImageToStream(img, out) ? 0 : 1;
    }
    if (!std::strcmp(argv[1], "--size")) {   /* the size kept: a chosen size survives closing, a fit to a small screen does not overwrite it */
        int f = 0;
        {
            SolarisProcessor proc;
            std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
            ed->setSize((int)(SolarisEditor::W * 1.25f), (int)(SolarisEditor::H * 1.25f));   /* the user drags it larger */
            ed->getProperties().set("fitting", true);                                         /* a small screen shrinks it */
            ed->setSize((int)(SolarisEditor::W * 0.6f), (int)(SolarisEditor::H * 0.6f));
            ed->getProperties().set("fitting", false);
            if (std::abs(proc.uiScale.load() - 1.25f) > 0.01f) { std::printf("fit overwrote the size: %.3f\n", proc.uiScale.load()); f++; }
            MemoryBlock mb;
            proc.getStateInformation(mb);
            ed.reset();
            SolarisProcessor again;
            again.setStateInformation(mb.getData(), (int)mb.getSize());
            std::unique_ptr<AudioProcessorEditor> ed2(again.createEditor());
            if (std::abs((float)ed2->getWidth() / (float)SolarisEditor::W - 1.25f) > 0.01f) { std::printf("project size lost: %d\n", ed2->getWidth()); f++; }
        }
        {
            SolarisProcessor fresh;      /* a new instance: the size last used anywhere */
            std::unique_ptr<AudioProcessorEditor> ed(fresh.createEditor());
            if (std::abs((float)ed->getWidth() / (float)SolarisEditor::W - 1.25f) > 0.01f) { std::printf("new instance size: %d\n", ed->getWidth()); f++; }
        }
        std::printf(f == 0 ? "size: ok\n" : "size: %d failed\n", f);
        return f == 0 ? 0 : 1;
    }
    if (!std::strcmp(argv[1], "--opentime")) {   /* s23_panel --opentime [scale]: how long the plugin takes to open */
        float sc = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
        auto t0 = Time::getMillisecondCounterHiRes();
        SolarisProcessor proc;
        auto t1 = Time::getMillisecondCounterHiRes();
        std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
        ed->setSize(SolarisEditor::W, SolarisEditor::H);
        static_cast<SolarisEditor *>(ed.get())->settle();
        auto t2 = Time::getMillisecondCounterHiRes();
        Image img = ed->createComponentSnapshot(ed->getLocalBounds(), true, sc);
        auto t3 = Time::getMillisecondCounterHiRes();
        std::printf("processor %.0f ms, editor %.0f ms, first picture %.0f ms\n", t1 - t0, t2 - t1, t3 - t2);
        return 0;
    }
    float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    SolarisProcessor proc;
    std::unique_ptr<AudioProcessorEditor> ed(proc.createEditor());
    ed->setSize(SolarisEditor::W, SolarisEditor::H);
    static_cast<SolarisEditor *>(ed.get())->settle();   /* (the panel itself, not the picture shown while resizing) */
    Image img = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale);
    for (auto &l : s23::innerLeds())   /* (where the LEDs inside sit) */
        std::printf("inner LED %.0f,%.0f pattern %d\n", l.c.x, l.c.y, l.pattern);
    for (auto *c : ed->getChildren())
        if (auto *pg = dynamic_cast<s23::Page *>(c))
            std::printf("glow %d,%d %dx%d visible %d\n", pg->glow->getX(), pg->glow->getY(), pg->glow->getWidth(), pg->glow->getHeight(), (int)pg->glow->isVisible());
    File f = File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    f.deleteFile();
    FileOutputStream out(f);
    return out.openedOk() && PNGImageFormat().writeImageToStream(img, out) ? 0 : 1;
}
