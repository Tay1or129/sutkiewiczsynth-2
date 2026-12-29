#include <JuceHeader.h>
#include "BinaryData.h"
#include <deque>
using namespace juce;

static const char* bankNames[] = {"Synth", "Pads", "Keys", "Synth Bass", "Choir"};
static const char* fxNames[] = {"+", "Reverb", "Chorus", "Delay", "Distortion", "Phaser", "Flanger", "Compressor"};

// wave: 0 saw, 1 square, 2 sine, 3 triangle
struct Preset { const char* name; int wave; float detune, ratio, mix, fm, noise, cutoff, sweep, decay, sustain, attack, release; int vowel; };
static const Preset presets[40] = {
 {"Fat Saw Lead",0,18,1,.5f,0,0,9000,1,1,1,0,0},      {"Chip Lead",1,0,2,.25f,0,0,18000,0,1,1,0,0},
 {"Pluck",0,7,1,.5f,0,0,600,8,.3f,0,0,.1f},           {"Wind Noise",2,0,1,0,0,1,900,2,1,1,.4f,1},
 {"Neon Lead",1,12,2,.4f,0,0,5000,1,1,1,0,.2f},       {"Acid Line",0,0,1,0,0,0,300,12,.3f,.4f,0,0},
 {"Super Saw",0,30,1,.5f,0,0,14000,0,1,1,0,.2f},      {"Laser Zap",1,0,1,0,6,0,12000,0,.2f,0,0,0},
 {"Soft Square",1,4,1,.3f,0,0,2500,0,1,1,.02f,.2f},   {"Night Drive",0,10,.5f,.5f,0,0,1800,3,1,.8f,0,.3f},
 {"Warm Pad",0,14,1,.5f,0,0,1400,0,1,1,.6f,1.2f},     {"Strings",0,10,2,.35f,0,0,4000,0,1,1,.4f,.8f},
 {"Soft Flute",3,3,2,.1f,0,.04f,3000,0,1,1,.15f,.2f}, {"Glass Bells",2,0,3.5f,.4f,2,0,16000,0,1.5f,0,0,1.5f},
 {"Dark Cloud",0,22,.5f,.5f,0,.05f,600,0,1,1,.8f,2},  {"Choir Air",3,16,1,.5f,0,.08f,2200,0,1,1,.5f,1},
 {"Slow Sweep",0,12,1,.5f,0,0,200,14,4,1,.5f,1.5f},   {"Frozen Lake",3,8,4,.25f,1,0,9000,0,1,1,.9f,2.5f},
 {"Velvet",3,9,1,.5f,0,0,1800,0,1,1,.3f,.9f},         {"Space Drift",2,25,1.5f,.5f,1.5f,.03f,5000,2,3,1,1,2.5f},
 {"E-Piano",2,3,1,.3f,1.2f,0,6000,0,1.5f,0,0,.2f},    {"Organ",2,0,2,.5f,0,0,12000,0,1,1,0,0},
 {"Grand Piano",3,2,2,.3f,.8f,0,2500,3,2,0,0,.2f},    {"Clav",1,0,3,.3f,0,0,1500,6,.4f,0,0,0},
 {"Toy Piano",2,0,4,.3f,1,0,15000,0,.5f,0,0,.2f},     {"Church Organ",3,4,2,.5f,0,0,9000,0,1,1,.08f,.6f},
 {"Vibraphone",2,0,4,.2f,.3f,0,9000,0,1.8f,0,0,.8f},  {"Music Box",2,0,5.4f,.25f,.5f,0,16000,0,.8f,0,0,.8f},
 {"Lo-Fi Keys",3,15,1,.5f,.6f,.02f,1800,1,1.5f,.2f,0,.2f}, {"Marimba",2,0,4,.3f,0,0,8000,0,.3f,0,0,.2f},
 {"Sub Bass",2,0,1,0,0,0,900,0,1,1,0,0},              {"Square Bass",1,0,.5f,.4f,0,0,1200,3,.5f,.8f,0,0},
 {"Reese Bass",0,28,1,.5f,0,0,800,0,1,1,0,0},         {"Acid Bass",0,0,1,0,0,0,200,14,.25f,.3f,0,0},
 {"808 Boom",2,0,1,0,.4f,0,3000,0,2,0,0,.4f},         {"Pluck Bass",0,6,.5f,.5f,0,0,300,10,.25f,0,0,0},
 {"Wobble",0,12,.5f,.5f,0,0,300,0,1,1,0,0},           {"FM Bass",2,0,1,0,3,0,5000,0,.8f,.5f,0,0},
 {"Rubber Bass",3,0,2,.2f,1,0,600,5,.3f,.6f,0,0},     {"Growl",0,10,.5f,.5f,4,0,1200,2,.6f,.8f,0,0}};

// 350-359: choir. vowel: 1 aah, 2 ooh, 3 eee, 4 ohh, 5 eh
static const Preset choir[10] = {
 {"Choir Aah",0,14,1,.5f,0,.03f,6000,0,1,1,.25f,.8f,1},    {"Choir Ooh",0,12,1,.5f,0,.03f,4000,0,1,1,.3f,.9f,2},
 {"Choir Eee",0,12,1,.5f,0,.02f,8000,0,1,1,.25f,.7f,3},    {"Choir Ohh",0,15,1,.5f,0,.03f,5000,0,1,1,.3f,.9f,4},
 {"Gospel Stack",0,22,2,.4f,0,.02f,9000,0,1,1,.08f,.4f,5}, {"Monk Chant",0,8,.5f,.5f,0,.02f,3000,0,1,1,.4f,1,4},
 {"Angel Voices",0,18,2,.5f,0,.08f,10000,0,1,1,.8f,2.5f,1},{"Dark Choir",0,20,.5f,.5f,0,.05f,1400,0,1,1,.6f,2,2},
 {"Vox Stab",0,16,1,.5f,0,0,8000,0,.3f,0,0,.15f,1},        {"Ghost Choir",0,30,1.5f,.5f,0,.2f,7000,0,1,1,1,3,2}};
// 340-349: underground rap sounds, shown first in the Synth list
static const Preset hot[10] = {
 {"Rage Lead",0,32,2,.45f,0,0,11000,1,1,1,0,.1f},       {"Rage Stab",0,28,1,.5f,0,0,2500,5,.3f,0,0,.1f},
 {"Plugg Bell",2,4,3.5f,.35f,1.5f,0,14000,0,.7f,0,0,.8f}, {"Jerk Pluck",1,6,2,.3f,0,0,900,8,.2f,0,0,.05f},
 {"Hyper Keys",1,18,2,.5f,.5f,0,8000,1,.8f,.3f,0,.2f},  {"Ice Flute",3,6,2,.25f,0,.06f,7000,0,1,1,.03f,.5f},
 {"Cloud Haze",0,26,2,.4f,0,.04f,1600,0,1,1,.4f,1.8f},  {"Glitch Lead",1,9,1.5f,.5f,2.5f,0,9000,2,.6f,.7f,0,.1f},
 {"Knock 808",2,0,1,0,.9f,0,2500,3,2.5f,0,0,.3f},       {"Dirty 808",2,0,1,0,2.2f,0,1800,2,2.5f,.3f,0,.3f}};
// 0-39 are the originals; 40-239 are five variations of each original, 50 per category
static const char* variants[] = {"Bright", "Dark", "Wide", "Octave", "Swell", "Short", "Gritty", "Airy"};
static int indexOf(int bank, int k) { return bank == 4 ? 350 + k : k < 10 ? bank * 10 + k : k < 60 ? 40 + bank * 50 + k - 10 : 240 + bank * 25 + k - 60; }
static int bankOf(int i) { return i >= 350 ? 4 : i >= 340 ? 0 : i < 40 ? i / 10 : i < 240 ? (i - 40) / 50 : (i - 240) / 25; }
static int slotOf(int i) { return i < 240 ? (i - 40) % 50 : 50 + (i - 240) % 25; } // place among a category's variations
static Preset presetAt(int i) {
    if (i >= 350) return choir[i - 350];
    if (i >= 340) return hot[i - 340];
    if (i < 40) return presets[i];
    const int k = slotOf(i), v = k / 10;
    Preset p = presets[bankOf(i) * 10 + k % 10];
    if (v == 0) p.cutoff *= 2.5f;
    if (v == 1) p.cutoff *= .4f;
    if (v == 2) { p.detune += 20; p.mix = .5f; }
    if (v == 3) { p.ratio *= 2; p.mix = jmax(p.mix, .4f); }
    if (v == 4) { p.attack += .5f; p.release += 1; }
    if (v == 5) { p.sustain = 0; p.decay *= .35f; p.release *= .3f; }
    if (v == 6) p.fm += 1.5f;
    if (v == 7) p.noise += .12f;
    return p;
}
static int rowCount(int tab) { return tab == 4 ? 10 : tab == 0 ? 95 : 85; }
static int rowSound(int tab, int k) { return tab != 0 ? indexOf(tab, k) : k < 10 ? 340 + k : indexOf(0, k - 10); }
static String presetName(int i) { return i >= 350 ? String(choir[i - 350].name) : i >= 340 ? String(hot[i - 340].name) : i < 40 ? String(presets[i].name) : String(variants[slotOf(i) / 10]) + " " + presetAt(i).name; }

static float blep(float t, float d) {
    if (t < d) { t /= d; return t + t - t * t - 1; }
    if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; }
    return 0;
}
static float osc(int w, float p, float d) {
    if (w == 0) return 2 * p - 1 - blep(p, d);
    if (w == 1) return (p < .5f ? 1.f : -1.f) + blep(p, d) - blep(std::fmod(p + .5f, 1.f), d);
    if (w == 2) return std::sin(MathConstants<float>::twoPi * p);
    return 4 * std::abs(p - .5f) - 1;
}

struct Voice {
    ADSR env; dsp::StateVariableTPTFilter<float> filter, formant[2];
    int note = -1; bool held = false, pedal = false; float p1 = 0, p2 = 0, vel = 0, age = 0, lfo = 0;
};
struct Fx {
    dsp::Reverb reverb; dsp::Chorus<float> chorus, flanger; dsp::Phaser<float> phaser; dsp::Compressor<float> comp;
    dsp::DelayLine<float> delay { 192000 }; int type = 0;
    void prepare(const dsp::ProcessSpec& s) { reverb.prepare(s); chorus.prepare(s); flanger.prepare(s); phaser.prepare(s); comp.prepare(s); delay.prepare(s); delay.setMaximumDelayInSamples(192000); reset(); }
    void reset() { reverb.reset(); chorus.reset(); flanger.reset(); phaser.reset(); comp.reset(); delay.reset(); }
    void process(int t, float a, AudioBuffer<float>& buf, double sr) {
        if (t != type) { type = t; reset(); }
        dsp::AudioBlock<float> block(buf); dsp::ProcessContextReplacing<float> c(block);
        if (t == 1) { dsp::Reverb::Parameters p; p.roomSize = .75f; p.wetLevel = a * .6f; p.dryLevel = 1 - a * .4f; reverb.setParameters(p); reverb.process(c); }
        if (t == 2) { chorus.setRate(.8f); chorus.setDepth(.3f); chorus.setCentreDelay(8); chorus.setFeedback(0); chorus.setMix(a * .6f); chorus.process(c); }
        if (t == 5) { phaser.setRate(.5f); phaser.setDepth(.8f); phaser.setFeedback(.4f); phaser.setMix(a * .7f); phaser.process(c); }
        if (t == 6) { flanger.setRate(.25f); flanger.setDepth(.15f); flanger.setCentreDelay(2); flanger.setFeedback(.7f); flanger.setMix(a * .7f); flanger.process(c); }
        if (t == 7) { comp.setThreshold(-30 * a); comp.setRatio(4); comp.setAttack(5); comp.setRelease(120); comp.process(c); buf.applyGain(Decibels::decibelsToGain(12 * a)); }
        if (t == 3 || t == 4)
            for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
                auto* d = buf.getWritePointer(ch);
                for (int i = 0; i < buf.getNumSamples(); ++i) {
                    if (t == 4) d[i] += a * (std::tanh(d[i] * (1 + 20 * a)) * .6f - d[i]);
                    else { float w = delay.popSample(ch, (float) (sr * .375)); delay.pushSample(ch, d[i] + w * .45f); d[i] += w * a * .7f; }
                }
            }
    }
};

static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](String id, float lo, float hi, float def) { l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, id, NormalisableRange<float>(lo, hi, hi > 10000 ? 1.f : .1f, hi > 10000 ? .25f : 1.f), def)); };
    const char* n[] = {"Attack","Decay","Sustain","Release","Volume","Voices","Pitch bend","Tune","Velocity","Cutoff","Chorus","Reverb"};
    const float d[] = {15, 35, 70, 40, 80, 50, 15, 50, 75, 100, 0, 15};
    for (int i = 0; i < 12; ++i) add(n[i], 0, 100, d[i]);
    const float f[] = {120, 1000, 6000}, g[] = {3, -2, 4}, q[] = {1, 1.5f, 1};
    for (int i = 0; i < 3; ++i) {
        String s(i);
        add("freq" + s, 20, 20000, f[i]); add("gain" + s, -12, 12, g[i]); add("q" + s, .3f, 8, q[i]);
        add("amt" + s, 0, 100, 50);
        l.add(std::make_unique<AudioParameterInt>(ParameterID { "fx" + s, 1 }, "FX " + String(i + 1), 0, 7, 0));
    }
    l.add(std::make_unique<AudioParameterInt>(ParameterID { "preset", 1 }, "Sound", 0, 359, 0));
    return l;
}

struct Synth : AudioProcessor {
    AudioProcessorValueTreeState state { *this, nullptr, "state", layout() };
    Voice voices[16]; Fx fx[5]; Random rng; float bend = 0, clock = 0; bool sustain = false; double sr = 44100;
    dsp::ProcessorDuplicator<dsp::IIR::Filter<float>, dsp::IIR::Coefficients<float>> eq[3];
    Synth() : AudioProcessor(BusesProperties().withOutput("Out", AudioChannelSet::stereo(), true)) {}
    float get(const String& id) const { return state.getRawParameterValue(id)->load(); }
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
    void prepareToPlay(double rate, int size) override {
        sr = rate; dsp::ProcessSpec s { rate, (uint32) size, 2 };
        for (auto& v : voices) { v.env.setSampleRate(rate); v.env.reset(); v.filter.prepare({ rate, (uint32) size, 1 }); v.note = -1;
            for (auto& f : v.formant) { f.prepare({ rate, (uint32) size, 1 }); f.setType(dsp::StateVariableTPTFilterType::bandpass); f.setResonance(5); } }
        for (auto& f : fx) f.prepare(s);
        for (auto& e : eq) { *e.state = dsp::IIR::ArrayCoefficients<float>::makePeakFilter(rate, 1000, 1, 1); e.prepare(s); }
    }
    void releaseResources() override {}
    void midi(const MidiMessage& m, int count) {
        if (m.isNoteOn()) {
            Voice* v = nullptr;
            for (int i = 0; i < count && !v; ++i) if (!voices[i].env.isActive()) v = &voices[i];
            if (!v) { v = voices; for (int i = 1; i < count; ++i) if (voices[i].age < v->age) v = &voices[i]; }
            v->note = m.getNoteNumber(); v->vel = m.getFloatVelocity(); v->held = true; v->pedal = false; v->age = ++clock; v->lfo = 0;
            v->filter.reset(); v->formant[0].reset(); v->formant[1].reset(); v->env.noteOn();
        } else if (m.isNoteOff()) {
            for (auto& v : voices) if (v.held && v.note == m.getNoteNumber()) { v.held = false; if (sustain) v.pedal = true; else v.env.noteOff(); }
        } else if (m.isPitchWheel()) bend = (m.getPitchWheelValue() - 8192) / 8192.f;
        else if (m.isSustainPedalOn()) sustain = true;
        else if (m.isSustainPedalOff()) { sustain = false; for (auto& v : voices) if (v.pedal) { v.pedal = false; v.env.noteOff(); } }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) for (auto& v : voices) { v.held = v.pedal = false; v.env.noteOff(); }
    }
    void render(AudioBuffer<float>& out, int start, int end) {
        const auto p = presetAt((int) get("preset"));
        const float semis = bend * get("Pitch bend") * .12f + (get("Tune") - 50) * .02f, sens = get("Velocity") / 100;
        const float knob = std::pow(1000.f, get("Cutoff") / 100 - 1);
        ADSR::Parameters a;
        a.attack = .002f + p.attack + std::pow(get("Attack") / 100, 3.f) * 5;
        a.decay = (.02f + std::pow(get("Decay") / 100, 2.f) * 4) * p.decay;
        a.sustain = get("Sustain") / 100 * p.sustain;
        a.release = .01f + p.release + std::pow(get("Release") / 100, 2.f) * 4;
        for (auto& v : voices) {
            if (!v.env.isActive()) continue;
            if (v.held || v.pedal) v.env.setParameters(a); // keeps release tails intact
            const float hz = 440 * std::pow(2.f, (v.note - 69 + semis) / 12);
            const float d1 = jmin(.45f, hz / (float) sr), d2 = jmin(.45f, d1 * p.ratio * std::pow(2.f, p.detune / 1200));
            const float level = .22f * (1 - sens + sens * v.vel);
            v.filter.setResonance(p.sweep > 5 ? 3.f : .7f);
            if (p.vowel) {
                static const float vowels[5][2] = {{800, 1150}, {350, 800}, {300, 2300}, {500, 900}, {550, 1800}};
                for (int f = 0; f < 2; ++f) v.formant[f].setCutoffFrequency(vowels[p.vowel - 1][f]);
            }
            for (int i = start; i < end; ++i) {
                if ((i - start) % 16 == 0) {
                    float c = p.cutoff * (1 + p.sweep * std::exp(-v.lfo / (.25f * p.decay)));
                    if (String(p.name) == "Wobble") c *= 1 + 8 * (.5f - .5f * std::cos(v.lfo * 25));
                    v.filter.setCutoffFrequency(jlimit(30.f, (float) sr * .45f, c * knob));
                }
                const float mod = p.fm > 0 ? p.fm * .16f * std::sin(MathConstants<float>::twoPi * v.p2) : 0.f;
                const float ph = v.p1 + mod - std::floor(v.p1 + mod);
                float s = osc(p.wave, ph, d1) * (1 - p.mix) + osc(p.wave, v.p2, d2) * p.mix;
                s += p.noise * (rng.nextFloat() * 2 - 1 - s);
                s = v.filter.processSample(0, s);
                if (p.vowel) s = .45f * v.formant[0].processSample(0, s) + .3f * v.formant[1].processSample(0, s);
                s *= v.env.getNextSample() * level;
                out.addSample(0, i, s); out.addSample(1, i, s);
                const float vib = p.vowel ? 1 + .006f * std::sin(v.lfo * 34) : 1.f;
                v.p1 += d1 * vib; v.p1 -= std::floor(v.p1); v.p2 += d2 * vib; v.p2 -= std::floor(v.p2);
                v.lfo += 1 / (float) sr;
                if (!v.env.isActive()) break;
            }
        }
    }
    void processBlock(AudioBuffer<float>& buf, MidiBuffer& mb) override {
        ScopedNoDenormals noDenormals; buf.clear();
        const int count = 1 + roundToInt(get("Voices") * .15f);
        int pos = 0;
        for (const auto m : mb) { render(buf, pos, m.samplePosition); pos = m.samplePosition; midi(m.getMessage(), count); }
        render(buf, pos, buf.getNumSamples());
        for (int i = 0; i < 3; ++i) fx[i].process((int) get("fx" + String(i)), get("amt" + String(i)) / 100, buf, sr);
        fx[3].process(get("Chorus") > 0 ? 2 : 0, get("Chorus") / 100, buf, sr);
        fx[4].process(get("Reverb") > 0 ? 1 : 0, get("Reverb") / 100, buf, sr);
        dsp::AudioBlock<float> block(buf);
        for (int i = 0; i < 3; ++i) {
            String s(i);
            *eq[i].state = dsp::IIR::ArrayCoefficients<float>::makePeakFilter(sr, jmin(get("freq" + s), (float) sr * .45f), get("q" + s), Decibels::decibelsToGain(get("gain" + s)));
            eq[i].process(dsp::ProcessContextReplacing<float>(block));
        }
        buf.applyGain(get("Volume") / 80);
    }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const String getName() const override { return "Sutkiewicz Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String&) override {}
    void getStateInformation(MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
    void setStateInformation(const void* d, int n) override { if (auto x = getXmlFromBinary(d, n)) state.replaceState(ValueTree::fromXml(*x)); }
};

struct Look : LookAndFeel_V4 {
    Look() { setColour(Slider::thumbColourId, Colour(0xffd0d0d0)); setColour(Slider::trackColourId, Colour(0xffd0d0d0)); setColour(Slider::backgroundColourId, Colours::black); }
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float from, float to, Slider&) override {
        auto r = Rectangle<int>(x, y, w, h).toFloat().reduced(2.5f);
        g.setColour(Colours::white); g.drawEllipse(r, 5);
        Path p; p.addRoundedRectangle(-2.f, -r.getHeight() / 2 + 1, 4.f, 10.f, 2.f);
        g.fillPath(p, AffineTransform::rotation(from + pos * (to - from)).translated(r.getCentreX(), r.getCentreY()));
    }
};

struct Snake { // 16 x 16 board
    std::deque<Point<int>> body; Point<int> dir, next, food; Random rng; bool running = false, dead = false; int frames = 0, kind = 0; // kind: 0 vape, 1 joint, 2 pill, 3 vodka, 4 CD, 5 snus
    Snake() { reset(); }
    bool on(Point<int> c) const { return std::find(body.begin(), body.end(), c) != body.end(); }
    void place() { if (body.size() < 256) do food = { rng.nextInt(16), rng.nextInt(16) }; while (on(food)); kind = rng.nextInt(6); }
    void reset() { body = { { 5, 8 }, { 4, 8 }, { 3, 8 } }; dir = next = { 1, 0 }; dead = running = false; place(); }
    void steer(int x, int y) {
        if (dead) reset();
        if (Point<int>(x, y) != -dir) { next = { x, y }; running = true; }
    }
    void tick() {
        if (!running || dead || ++frames % 4 != 0) return;
        dir = next;
        const auto head = body.front() + dir;
        const bool eat = head == food;
        const auto tail = body.back();
        if (!eat) body.pop_back();
        if (head.x < 0 || head.y < 0 || head.x > 15 || head.y > 15 || on(head)) { dead = true; if (!eat) body.push_back(tail); return; }
        body.push_front(head);
        if (eat) place();
    }
};

struct Panel : Component, Timer {
    Snake snake; TextButton arrows[4];
    Synth& s; Look look; Image photo, shot;
    TextButton screens[5], tabs[5], sounds[95]; Component list; Viewport scroller; TextButton slots[3], bands[3];
    Slider knobs[5], rows[9], eqs[3], amts[3]; std::unique_ptr<SliderParameterAttachment> ka[5], ra[9], ea[3], aa[3];
    int screen = 0, tab = 0, band = 0;
    const char* rowNames[9] = {"Attack","Decay","Sustain","Release","Volume","Voices","Pitch bend","Tune","Velocity"};
    const char* knobNames[5] = {"Attack","Release","Cutoff","Chorus","Reverb"};

    std::unique_ptr<SliderParameterAttachment> link(const String& id, Slider& sl) { return std::make_unique<SliderParameterAttachment>(*s.state.getParameter(id), sl); }
    void set(const String& id, int v) { auto* p = s.state.getParameter(id); p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) v)); p->endChangeGesture(); }
    static Image load(const char* prefix) {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
            if (String(BinaryData::namedResourceList[i]).startsWith(prefix)) { int n = 0; auto* d = BinaryData::getNamedResource(BinaryData::namedResourceList[i], n); return ImageFileFormat::loadFrom(d, (size_t) n); }
        return {};
    }
    void button(TextButton& b, const String& text, std::function<void()> f) { b.setButtonText(text); b.onClick = f; addChildComponent(b); }
    void slider(Slider& sl, bool box) { sl.setSliderStyle(Slider::LinearHorizontal); sl.setTextBoxStyle(box ? Slider::TextBoxRight : Slider::NoTextBox, false, 58, 20); addChildComponent(sl); }

    Panel(Synth& p) : s(p) {
        setLookAndFeel(&look); photo = load("photo"); shot = load("shot");
        const char* sn[] = {"Main", "FX", "Envelope", "Config", "Game"};
        for (int i = 0; i < 5; ++i) { button(screens[i], sn[i], [this, i] { screen = i; if (i == 4) grabKeyboardFocus(); update(); }); }
        setWantsKeyboardFocus(true);
        for (int i = 0; i < 4; ++i) {
            button(arrows[i], StringArray { "Up", "Left", "Down", "Right" }[i], [this, i] { turn(i); grabKeyboardFocus(); });
            arrows[i].setMouseClickGrabsKeyboardFocus(false);
        }
        for (int i = 0; i < 5; ++i) { button(tabs[i], bankNames[i], [this, i] { tab = i; scroller.setViewPosition(0, 0); update(); }); }
        for (int i = 0; i < 95; ++i) {
            sounds[i].onClick = [this, i] { set("preset", rowSound(tab, i)); update(); };
            sounds[i].setBounds(16, i * 40, 320, 36); list.addAndMakeVisible(sounds[i]);
        }
        list.setSize(352, rowCount(tab) * 40);
        scroller.setViewedComponent(&list, false); scroller.setScrollBarsShown(true, false); scroller.setScrollBarThickness(8);
        addChildComponent(scroller);
        for (int i = 0; i < 3; ++i) {
            button(slots[i], "+", [this, i] {
                PopupMenu m; m.addItem(1, "None");
                for (int t = 1; t < 8; ++t) m.addItem(t + 1, fxNames[t]);
                Component::SafePointer<Panel> safe(this);
                m.showMenuAsync(PopupMenu::Options().withTargetComponent(slots[i]), [safe, i](int r) { if (safe != nullptr && r > 0) { safe->set("fx" + String(i), r - 1); safe->update(); } });
            });
            button(bands[i], StringArray { "Low", "Mid", "High" }[i], [this, i] { band = i; linkEq(); update(); });
            slider(amts[i], false); aa[i] = link("amt" + String(i), amts[i]); slider(eqs[i], true);
        }
        for (int i = 0; i < 9; ++i) { slider(rows[i], true); ra[i] = link(rowNames[i], rows[i]); }
        for (int i = 0; i < 5; ++i) { knobs[i].setSliderStyle(Slider::RotaryVerticalDrag); knobs[i].setTextBoxStyle(Slider::NoTextBox, false, 0, 0); addChildComponent(knobs[i]); ka[i] = link(knobNames[i], knobs[i]); }
        tab = bankOf((int) s.get("preset"));
        linkEq(); setSize(960, 732); update(); startTimerHz(30);
    }
    ~Panel() override { setLookAndFeel(nullptr); }
    void linkEq() {
        const char* id[] = {"freq", "gain", "q"};
        for (int i = 0; i < 3; ++i) { ea[i].reset(); ea[i] = link(id[i] + String(band), eqs[i]); }
    }
    static void style(TextButton& b, bool on) { b.setColour(TextButton::buttonColourId, Colour(on ? 0xffd0d0d0 : 0xff111111)); b.setColour(TextButton::textColourOffId, on ? Colours::black : Colours::white); }
    int eqTop() const { return 122 + 4 * 50 + 122; }
    void update() {
        const int cur = (int) s.get("preset");
        int y = 122;
        for (int i = 0; i < 5; ++i) { style(screens[i], i == screen); screens[i].setVisible(true); screens[i].setBounds(8 + i * 110, 36, 104, 44); }
        for (int i = 0; i < 4; ++i) {
            style(arrows[i], false); arrows[i].setVisible(screen == 4);
            arrows[i].setBounds(i == 0 ? 720 : 620 + (i - 1) * 100, i == 0 ? 510 : 560, 80, 44);
        }
        for (int i = 0; i < 5; ++i) {
            style(tabs[i], i == tab); tabs[i].setVisible(screen == 0);
            tabs[i].setBounds(580, y, 360, 36); y += 40;
            if (i == tab) { scroller.setBounds(580, y, 360, 116); y += 122; }
        }
        list.setSize(352, rowCount(tab) * 40);
        for (int k = 0; k < 95; ++k) {
            sounds[k].setVisible(k < rowCount(tab));
            if (k < rowCount(tab)) { const int n = rowSound(tab, k); sounds[k].setButtonText(presetName(n)); style(sounds[k], cur == n); }
        }
        scroller.setVisible(screen == 0);
        for (int i = 0; i < 3; ++i) {
            const int t = (int) s.get("fx" + String(i));
            slots[i].setButtonText(fxNames[t]); style(slots[i], false); slots[i].setVisible(screen == 1); slots[i].setBounds(596 + i * 112, 138, 104, 96);
            amts[i].setVisible(screen == 1 && t > 0); amts[i].setBounds(690, 250 + i * 48, 234, 32);
            style(bands[i], i == band); bands[i].setVisible(screen == 0); bands[i].setBounds(590 + i * 115, eqTop() + 82, 110, 30);
            eqs[i].setVisible(screen == 0); eqs[i].setBounds(626, eqTop() + 118 + i * 24, 308, 20);
        }
        for (int i = 0; i < 9; ++i) {
            const bool env = i < 4;
            rows[i].setVisible(screen == (env ? 2 : 3));
            rows[i].setBounds(690, env ? 264 + i * 54 : 138 + (i - 4) * 54, 234, 44);
        }
        for (int i = 0; i < 5; ++i) { knobs[i].setVisible(screen == 0); knobs[i].setBounds(592 + i * 72, 650, 40, 40); }
        repaint();
    }
    int jiggle = 0; // frames of wobble left
    void mouseDown(const MouseEvent& e) override { if (Rectangle<int>(0, 86, 560, 560).contains(e.getPosition())) jiggle = 24; }
    void timerCallback() override { if (jiggle > 0) --jiggle; if (screen == 4) snake.tick(); update(); }
    void turn(int i) { const int x[] = {0, -1, 0, 1}, y[] = {-1, 0, 1, 0}; snake.steer(x[i], y[i]); }
    bool keyPressed(const KeyPress& k) override {
        const int codes[] = {KeyPress::upKey, KeyPress::leftKey, KeyPress::downKey, KeyPress::rightKey};
        for (int i = 0; i < 4; ++i) if (screen == 4 && k.getKeyCode() == codes[i]) { turn(i); return true; }
        return false;
    }
    void text(Graphics& g, const String& t, int x, int y, int w, int h, float size, Justification j = Justification::centredLeft) { g.setColour(Colours::white); g.setFont(size); g.drawText(t, x, y, w, h, j); }
    void picture(Graphics& g, const Image& im, Rectangle<float> r, float radius) { Graphics::ScopedSaveState save(g); Path p; p.addRoundedRectangle(r, radius); g.reduceClipRegion(p); g.drawImage(im, r); }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff1c1c1c)); {
            Graphics::ScopedSaveState still(g);
            const float k = jiggle / 24.f, wave = std::sin(jiggle * 1.3f) * k;
            g.addTransform(AffineTransform::scale(1 + .03f * wave, 1 - .03f * wave, 280, 366).rotated(.06f * wave, 280, 366));
            picture(g, photo, { 0, 86, 560, 560 }, 28);
        }
        g.setColour(Colour(0xffd0d0d0)); g.setFont(Font(FontOptions(34, Font::bold))); g.drawText("Sutkiewicz Synth", 580, 72, 360, 40, Justification::centred);
        if (screen == 0) {
            for (int i = 0; i < 5; ++i) text(g, knobNames[i], 578 + i * 72, 696, 68, 18, 13, Justification::centred);
            const int top = eqTop();
            g.setColour(Colour(0xff333333)); g.fillRoundedRectangle(580, (float) top, 360, 192, 14);
            g.setColour(Colours::black); g.fillRoundedRectangle(590, (float) top + 6, 340, 70, 10);
            Path curve;
            for (int x = 0; x <= 340; x += 4) {
                const float f = 20 * std::pow(1000.f, x / 340.f);
                float db = 0;
                for (int b = 0; b < 3; ++b) { String n(b); float o = std::log2(f / s.get("freq" + n)) * s.get("q" + n) * 1.4f; db += s.get("gain" + n) / (1 + o * o); }
                const float px = 590.f + x, py = top + 6 + jlimit(3.f, 67.f, 35 - db * 2.4f);
                if (x == 0) curve.startNewSubPath(px, py); else curve.lineTo(px, py);
            }
            g.setColour(Colours::white); g.strokePath(curve, PathStrokeType(2));
            const char* n[] = {"Freq", "Gain", "Q"};
            for (int i = 0; i < 3; ++i) text(g, n[i], 590, top + 118 + i * 24, 34, 20, 12);
            return;
        }
        g.setColour(Colour(0xff333333)); g.fillRoundedRectangle(580, 122, 360, 500, 20);
        if (screen == 1) {
            for (int i = 0; i < 3; ++i) if (int t = (int) s.get("fx" + String(i))) text(g, fxNames[t], 596, 250 + i * 48, 90, 32, 14);
            picture(g, shot, { 596, 408, 328, 194 }, 14);
        }
        if (screen == 4) {
            g.setColour(Colour(0xff2e7d32)); g.fillRect(600, 160, 320, 320);
            g.setColour(Colour(0xffd0d0d0));
            for (auto c : snake.body) g.fillRect(601 + c.x * 20, 161 + c.y * 20, 18, 18);
            const float fx = 600.f + snake.food.x * 20, fy = 160.f + snake.food.y * 20;
            auto box = [&](Colour c, float x, float y, float w, float h) { g.setColour(c); g.fillRoundedRectangle(fx + x, fy + y, w, h, 2); };
            { Graphics::ScopedSaveState big(g); g.addTransform(AffineTransform::scale(1.8f, 1.8f, fx + 10, fy + 10));
            if (snake.kind < 2) { g.setColour(Colours::white.withAlpha(.6f)); g.fillEllipse(fx + 12, fy - 1, 5, 5); g.fillEllipse(fx + 15, fy - 5, 6, 6); }
            if (snake.kind == 0) { box(Colours::black, 6, 5, 8, 14); box(Colours::grey, 8, 1, 4, 4); box(Colours::cyan, 8, 13, 4, 3); }
            if (snake.kind == 1) { box(Colours::white, 2, 8, 14, 5); box(Colours::orange, 15, 8, 4, 5); box(Colour(0xffc8a878), 1, 9, 3, 3); }
            if (snake.kind == 2) { box(Colours::red, 2, 6, 9, 8); box(Colours::white, 10, 6, 8, 8); }
            auto disc = [&](Colour c, float d) { g.setColour(c); g.fillEllipse(fx + 10 - d / 2, fy + 10 - d / 2, d, d); };
            if (snake.kind == 3) { box(Colours::white, 5, 6, 10, 14); box(Colours::white, 8, 1, 4, 6); box(Colours::red, 8, 0, 4, 2); box(Colours::red, 5, 11, 10, 5); }
            if (snake.kind == 4) { disc(Colours::silver, 18); disc(Colours::skyblue, 12); disc(Colours::silver, 7); disc(Colour(0xff2e7d32), 3); }
            if (snake.kind == 5) { disc(Colours::black, 18); disc(Colour(0xff1e4fa3), 15); box(Colours::white, 4, 8, 12, 4); }
            }
            const char* items[] = {"VAPE", "JOINT", "PILL", "VODKA", "CD", "SNUS"};
            text(g, String("Collect the ") + items[snake.kind], 580, 484, 360, 22, 18, Justification::centred);
            const String score = "Score: " + String((int) snake.body.size() - 3);
            text(g, snake.dead ? "Game over. " + score + ". Press an arrow." : score, 580, 128, 360, 28, 16, Justification::centred);
        }
        if (screen == 2) {
            g.setColour(Colours::black); g.fillRoundedRectangle(596, 138, 328, 110, 12);
            const float ax = 604 + s.get("Attack") * .8f, dx = ax + s.get("Decay") * .8f, sy = 240 - s.get("Sustain") * .94f;
            Path p; p.startNewSubPath(604, 240); p.lineTo(ax, 146); p.lineTo(dx, sy); p.lineTo(816, sy); p.lineTo(816 + s.get("Release"), 240);
            g.setColour(Colours::white); g.strokePath(p, PathStrokeType(3));
        }
        for (int i = 0; i < 9; ++i) if (rows[i].isVisible()) text(g, rowNames[i], 596, rows[i].getY(), 90, 44, 14);
    }
};
// draws the 960x732 design at whatever size the window is
struct Editor : AudioProcessorEditor {
    Synth& s; Panel panel;
    Editor(Synth& p) : AudioProcessorEditor(p), s(p), panel(p) {
        const int w = p.state.state.getProperty("width", 640);
        addAndMakeVisible(panel);
        setResizable(true, true);
        getConstrainer()->setFixedAspectRatio(960.0 / 732.0);
        getConstrainer()->setSizeLimits(480, 366, 1440, 1098);
        setSize(w, roundToInt(w * 732 / 960.0));
    }
    void resized() override {
        panel.setTransform(AffineTransform::scale(getWidth() / 960.f));
        s.state.state.setProperty("width", getWidth(), nullptr);
    }
};
AudioProcessorEditor* Synth::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Synth(); }
