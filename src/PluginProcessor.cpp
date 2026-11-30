/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SOLARIUM-23A) */
#include "PluginProcessor.h"
#include "PanelDialog.h"
#include "PluginEditor.h"

using namespace sol;

juce::AudioProcessorValueTreeState::ParameterLayout SolarisProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NPARAMS; i++) {
        const ParamDef &d = PARAMS[i];
        juce::ParameterID pid{d.id, 1};
        if (d.kind == K_CH) {
            juce::StringArray ch;
            for (int k = 0; k < d.nChoices; k++)
                ch.add(d.choices[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(pid, d.name, ch, (int)d.def));
        } else if (d.kind == K_SW) {   /* (a choice of two: its value always 0 or 1, whatever a host sets) */
            layout.add(std::make_unique<juce::AudioParameterChoice>(pid, d.name, juce::StringArray{"OFF", "ON"}, d.def >= 0.5f ? 1 : 0));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                pid, d.name, juce::NormalisableRange<float>(0.0f, 1.0f), d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) {
                    char t[32];
                    paramText(i, v, t, sizeof t);
                    return juce::String(t);
                })));
        }
    }
    return layout;
}

SolarisProcessor::SolarisProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SOLARIS23", createLayout())
{
    for (int i = 0; i < NPARAMS; i++)
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
    for (auto &a : lfo)
        a = 0.0f;
    for (auto &a : voice)
        a = 0.0f;
    for (auto &c : ccParam)
        c = -1;
    {                                    /* (the MIDI map last used, in any instance) */
        auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("SOLARIUM-23A").getChildFile("midimap.txt");
        if (f.existsAsFile())
            setMidiMap(f.loadFileAsString());
    }
    loadUserPresets();
    setCurrentProgram(1);                /* (a program that sounds when the plugin opens) */
    setupRemote();
}

/* the phone remote: for a drone, the mixer's faders and the drones' holds, the filters and effects, the joystick,
 * the LFOs and the sequencer, and the presets (< >) */
void SolarisProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [id, label] : {std::pair{"d1_vol", "Drone 1"}, {"d2_vol", "Drone 2"}, {"d3_vol", "Drone 3"}, {"d4_vol", "Drone 4"},
                             {"d5_vol", "Drone 5"}, {"d6_vol", "Drone 6"}, {"va_vol", "VCO A"}, {"vb_vol", "VCO B"}})
        remote.addParam(id, label, "MIXER", K::fader);
    for (auto [id, label] : {std::pair{"d1_hold", "Hold 1"}, {"d2_hold", "Hold 2"}, {"d3_hold", "Hold 3"}, {"d4_hold", "Hold 4"},
                             {"d5_hold", "Hold 5"}, {"d6_hold", "Hold 6"}, {"va_hold", "Hold A"}, {"vb_hold", "Hold B"}})
        remote.addParam(id, label, "HOLD", K::toggle);
    for (auto [id, label] : {std::pair{"fl_freq", "Filter L"}, {"fl_res", "Reso L"}, {"fr_freq", "Filter R"}, {"fr_res", "Reso R"},
                             {"dist", "Dist"}, {"gain", "Dist Gain"}, {"fx_x", "Effect X"}, {"fx_y", "Effect Y"}, {"fx_z", "Effect Z"},
                             {"blend", "Blend"}, {"volume", "Volume"}})
        remote.addParam(id, label, "FILTER / FX");
    remote.addParam("f_link", "Filter Link", "FILTER / FX", K::toggle);
    remote.addParam("joy_x", "Joystick X", "JOYSTICK", K::hfader);
    remote.addParam("joy_y", "Joystick Y", "JOYSTICK", K::hfader);
    for (auto [id, label] : {std::pair{"la_rate", "LFO A Rate"}, {"la_depth", "LFO A Depth"}, {"lb_rate", "LFO B Rate"}, {"lb_depth", "LFO B Depth"},
                             {"light_depth", "Light Depth"}, {"seq_rate", "Seq Pulser"}, {"glide", "Glide"}})
        remote.addParam(id, label, "MOTION");
    remote.addParam("seq_run", "Seq Run", "MOTION", K::toggle);
    remote.addParam("poly", "VCO Poly", "MOTION", K::toggle);
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return getProgramName(program); });
    remote.start();
}


/* ----------------------------------------------------------------------------------- programs --- */
juce::File SolarisProcessor::presetFolder()
{
    auto docs = pdlg::docsOrAppData();
    auto dir = docs.getChildFile("SOLARIUM-23A").getChildFile("Presets");
    /* (the plugin was called SOLARIS-23 before v1.3: its own programs come along, copied once) */
    auto old = docs.getChildFile("SOLARIS-23").getChildFile("Presets");
    if (!dir.isDirectory() && old.isDirectory() && dir.createDirectory())
        for (auto &f : old.findChildFiles(juce::File::findFiles, false, "*.s23"))
            f.copyFileTo(dir.getChildFile(f.getFileName()));
    return dir;
}

void SolarisProcessor::loadUserPresets()
{
    userPresets.clear();
    auto files = presetFolder().findChildFiles(juce::File::findFiles, false, "*.s23");
    files.sort();
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("SOLARIS23PRESET"))
                continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize(NPARAMS);
            for (int i = 0; i < NPARAMS; i++)   /* (a parameter the file lacks: its default) */
                u.v[(size_t)i] = juce::jlimit(0.0f, paramMax(i), (float)xml->getDoubleAttribute(PARAMS[i].id, PARAMS[i].def));
            userPresets.push_back(std::move(u));
        }
}

int SolarisProcessor::writePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 16);
    if (clean.isEmpty())
        return -1;
    juce::XmlElement xml("SOLARIS23PRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < NPARAMS; i++)
        xml.setAttribute(PARAMS[i].id, raw[(size_t)i]->load());
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".s23")))
        return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = numPresets() + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

void SolarisProcessor::setCurrentProgram(int index)
{
    std::vector<float> v((size_t)NPARAMS);
    if (index >= 0 && index < numPresets())
        presetValues(index, v.data());
    else if (index >= numPresets() && index < programCount())
        v = userPresets[(size_t)(index - numPresets())].v;
    else
        return;
    program = index;
    for (int i = 0; i < NPARAMS; i++)
        if (auto *p = apvts.getParameter(paramId(i)))
            p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
}

const juce::String SolarisProcessor::getProgramName(int index)
{
    if (index >= 0 && index < numPresets())
        return presetName(index);
    if (index >= numPresets() && index < programCount())
        return userPresets[(size_t)(index - numPresets())].name;
    return {};
}

/* -------------------------------------------------------------------------------------- audio --- */
bool SolarisProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SolarisProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate);
    fresh = true;
}

void SolarisProcessor::handleMidi(const juce::MidiMessage &m)
{
    const bool plate = m.getChannel() == PLATE_CHANNEL;   /* (the touch plates play on their own channel) */
    if (m.isNoteOn())
        engine.noteOn(m.getNoteNumber(), m.getFloatVelocity(), plate);
    else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber(), plate);
    else if (m.isPitchWheel())
        engine.bend((float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isAllSoundOff())
        engine.panic();
    else if (m.isAllNotesOff())
        engine.allNotesOff();
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc < 120) {                  /* MIDI learn: the next CC moved belongs to the parameter waiting for one */
            int l = learning.load();
            if (l >= 0 && l < NPARAMS && cc != 0 && cc != 32) {   /* (bank select is never learned) */
                for (auto &c : ccParam)
                    if (c.load() == l)
                        c = -1;
                ccParam[(size_t)cc] = l;
                learning = -1;
                lastLearned = l;
                mapChanged = true;
            }
            int p = ccParam[(size_t)cc].load();
            if (p >= 0 && p < NPARAMS) { /* a mapped CC moves its parameter (and does nothing else) */
                if (auto *prm = apvts.getParameter(paramId(p))) {
                    prm->setValueNotifyingHost((float)v / 127.0f);
                    float val = raw[(size_t)p]->load();
                    engine.set(p, val);
                    sent[p] = val;
                }
                return;
            }
        }
        if (cc == 1)
            engine.modWheel((float)v / 127.0f);
        else if (cc == 121) {
            engine.bend(0.0f);
            engine.modWheel(0.0f);
        }
    }
}

void SolarisProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);
    for (int i = 0; i < NPARAMS; i++) {  /* the parameters, when they change */
        float v = raw[(size_t)i]->load();
        if (fresh || v != sent[i]) {
            engine.set(i, v);
            sent[i] = v;
        }
    }
    fresh = false;
    if (auto *ph = getPlayHead())        /* the host's tempo and position (the sequencer's clock) */
        if (auto pos = ph->getPosition()) {
            if (auto bpm = pos->getBpm())
                engine.tempo(*bpm);
            auto ppq = pos->getPpqPosition();
            engine.position(ppq ? *ppq : 0.0, pos->getIsPlaying() && ppq.hasValue());
        }
    keyboardState.processNextMidiBuffer(midi, 0, n, true);   /* the touch plates join the host's notes */
    int done = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > done) {
            engine.render(L + done, R + done, at - done);
            done = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > done)
        engine.render(L + done, R + done, n - done);
    if (buffer.getNumChannels() > 2)
        for (int c = 2; c < buffer.getNumChannels(); c++)
            buffer.clear(c, 0, n);
    light = engine.light();
    seqStep = engine.seqStep();
    for (int l = 0; l < 2; l++)
        lfo[l] = engine.lfo(l);
    for (int v = 0; v < 8; v++)
        voice[v] = engine.voiceLevel(v);
}

/* -------------------------------------------------------------------------------------- state --- */
int SolarisProcessor::ccFor(int param) const
{
    for (int c = 0; c < 120; c++)
        if (ccParam[(size_t)c].load() == param)
            return c;
    return -1;
}

void SolarisProcessor::forget(int param)
{
    for (auto &c : ccParam)
        if (c.load() == param)
            c = -1;
    mapChanged = true;
}

juce::String SolarisProcessor::midiMap() const
{
    juce::StringArray a;
    for (int c = 0; c < 120; c++)
        if (int p = ccParam[(size_t)c].load(); p >= 0 && p < NPARAMS)
            a.add(juce::String(c) + ":" + paramId(p));
    return a.joinIntoString(" ");
}

void SolarisProcessor::setMidiMap(const juce::String &s)
{
    for (auto &c : ccParam)
        c = -1;
    for (auto &t : juce::StringArray::fromTokens(s, " ,;\n", ""))
        if (t.containsChar(':')) {
            int c = t.upToFirstOccurrenceOf(":", false, false).getIntValue();
            int p = sol::paramIndex(t.fromFirstOccurrenceOf(":", false, false).trim().toRawUTF8());
            if (c >= 0 && c < 120 && p >= 0)
                ccParam[(size_t)c] = p;
        }
}

void SolarisProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    state.setProperty("midimap", midiMap(), nullptr);
    state.setProperty("program", program, nullptr);
    state.setProperty("uiScale", uiScale.load(), nullptr);
    state.setProperty("uiFinish", uiFinish.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void SolarisProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType())) {
            auto state = juce::ValueTree::fromXml(*xml);
            program = juce::jlimit(0, juce::jmax(0, programCount() - 1), (int)state.getProperty("program", 0));
            uiScale = juce::jlimit(0.5f, 1.5f, (float)state.getProperty("uiScale", 0.8f));
            uiFinish = juce::jlimit(0, 4, (int)state.getProperty("uiFinish", 0));
            if (state.hasProperty("midimap"))   /* (older projects: the map last used stays) */
                setMidiMap(state.getProperty("midimap").toString());
            apvts.replaceState(state);
        }
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new SolarisProcessor(); }
