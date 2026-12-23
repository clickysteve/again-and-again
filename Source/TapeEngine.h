// Catches a passage, re-records it into the room take after take, and plays the takes back. Or, live, puts the input through all the takes at once.
#pragma once
#include "RoomResponse.h"

namespace again
{
enum class Catch { byHand, firstSound, transport };
enum class AtEnd { stay, startAgain, walkBack };
enum class State { empty, listening, waiting, recording, playing };

struct Controls
{
    bool live = false, hold = false, record = false, fromTop = false, clap = false;   // the last three act when they go on
    float takes = 12;
    double seconds = 6, beats = 0;       // beats > 0: cut to the host's tempo
    Catch when = Catch::firstSound; int pace = 1; AtEnd end = AtEnd::stay; float splice = 0.3f;
    float mix = 1, levelDb = 0; int machine = 1; float wear = 0.25f;
};
struct Host { bool known = false, playing = false, hasPpq = false; double ppq = 0, bpm = 120, barBeats = 4; };
struct Request { Sound sound; float takes = 12; bool live = false; };

struct Take
{
    int number = 0, revision = 0, tape = 0; Stereo audio;
    std::array<float, 600> peaks {};                 // for drawing
    std::array<float, 3> notes {};                   // the loudest pitches, in hertz
};
using TakePtr = std::shared_ptr<const Take>;

// Which takes are being heard, and how much of each (as power, adding to 1).
struct Blend
{
    std::array<int, 4> take {}; std::array<float, 4> power {}; int count = 0;
    void add (float at, float p);
    float centre() const { float s = 0; for (int i = 0; i < count; ++i) s += power[(size_t) i] * (float) take[(size_t) i]; return s; }
};
Blend walk (double passes, float takes, int first, int pace, AtEnd, float splice);

class TapeEngine : private juce::Thread
{
public:
    explicit TapeEngine (std::function<Request()> ask);
    ~TapeEngine() override;
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (const float* inL, const float* inR, float* outL, float* outR, int n, const Controls&, const Host&, bool offline);

    // Not from the audio thread
    bool loadPassage (const juce::AudioBuffer<float>&, double sampleRate, double beats = 0, double bpm = 0);
    juce::AudioBuffer<float> passage (double& beats, double& bpm) const;   // take 0; empty if there is none
    void erase();
    TakePtr take (int number) const;
    int currentRevision() const { return revision.load(); }
    std::array<float, 3> liveNotes() const { const juce::SpinLock::ScopedLockType l (lock); return liveNotes_; }
    double rate() const { return sr; }
    static constexpr double kMaxSeconds = 20.0;

    std::atomic<State> state { State::empty };
    std::atomic<bool> rolling { false };
    std::atomic<float> heard { 0 }, position { 0 }, inLevel { 0 }, outLevel { 0 }, reelSpeed { 0 };
    std::atomic<float> jumpTo { -1 };                                        // go straight to this take, and walk on from there
    std::atomic<int> made { 0 };                                             // the last take that is ready
    std::array<std::atomic<float>, 256> scope {}; std::atomic<int> scopeAt { 0 };

private:
    void run() override;
    bool workOnce();
    bool workTape (const Request&);
    bool workLive (const Request&);
    void catchUp() { const juce::ScopedLock l (workLock); while (workOnce()) {} }
    std::shared_ptr<Take> nextTake (const Take& before, const Sound&, int number);
    void finish (Take&, const Spectrum* s, int order) const;
    void collect();
    void publish (std::shared_ptr<Take>);
    size_t longest() const { return (size_t) std::min (sr * kMaxSeconds, 1920000.0); }

    // audio side
    struct Voice { TakePtr take; const std::array<std::vector<float>, 2>* raw = nullptr; int tape = 0, number = 0; size_t length = 0; double pos = 0; float gain = 0, goal = 0; bool on = false; };
    void beginRecording (const Controls&, const Host&);
    void endRecording();
    void aimVoices (const Blend&);
    void chunk (const float*, const float*, float*, float*, int, const Controls&, const Host&, bool offline);
    float readVoice (const Voice&, int ch) const;

    std::function<Request()> ask_;
    double sr = 48000; int maxBlock_ = 512; bool prepared = false;

    // shared, briefly, under `lock`
    mutable juce::SpinLock lock;
    std::array<TakePtr, kMaxTakes + 1> slots;
    std::array<float, 3> liveNotes_ {};
    juce::AudioBuffer<float> freshIr; bool haveFreshIr = false;
    std::atomic<int> tapeId { 0 }, revision { 0 };
    std::atomic<int> loadedLength { 0 };
    std::atomic<double> tapeBeats { 0 }, tapeBpm { 0 };

    // from the audio thread to the worker
    std::atomic<int> pending { -1 }, pendingLength { 0 }, pendingId { 0 };
    std::atomic<bool> copying { false };

    // worker's own
    juce::CriticalSection workLock;
    Responses responses; Fourier fourier;
    std::vector<TakePtr> old;
    Sound building; int buildingTape = -1, nextNumber = 1; std::array<float, 2> reference {};
    Request lastLive; Blend lastLiveBlend; bool haveLive = false; int irCount = 0;
    std::map<int, std::array<Spectrum, 2>> products;                          // takes 1 to n multiplied together, for the few n in use

    // audio thread's own
    std::array<std::array<std::vector<float>, 2>, 2> tapes; int tapeIn = 0; size_t recorded = 0, wanted = 0, length = 0; int extra = 0; bool tailing = false;
    std::array<std::vector<float>, 2> pre; size_t preAt = 0;
    std::array<Voice, 12> voices;
    double pos = 0, passes = 0, livePasses = 0, startPpq = 0; float speed = 0, thru = 1, liveAmount = 0;
    bool wasPlaying = false, wasRecord = false, wasTop = false, wasClap = false, first = true; float gainNow = 1;
    std::vector<float> clap; size_t clapAt = 0;
    std::array<std::vector<float>, 2> wet, flutter; size_t flutterAt = 0; double wobble = 0; std::minstd_rand hiss; std::array<float, 2> hissLow {};
    std::unique_ptr<juce::dsp::Convolution> conv;
    std::array<std::atomic<int>, 4> liveTake {}; std::array<std::atomic<float>, 4> livePower {}; std::atomic<int> liveCount { 0 };
    float scopeHold = 0; int scopeN = 0, sinceIr = 0, expectIr = 64;
};
} // namespace again
