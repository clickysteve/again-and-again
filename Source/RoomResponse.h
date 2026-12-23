// What a room, a speaker, a microphone and a tape machine do to one take.
#pragma once
#include <JuceHeader.h>
#include "Rooms.h"
#include <complex>
#include <map>
#include <random>

namespace again
{
using Cplx = std::complex<float>;
using Spectrum = std::vector<Cplx>;                  // bins 0 to N/2
using Stereo = std::array<std::vector<float>, 2>;

// Real FFTs of any power of two. Not for sharing between threads.
class Fourier
{
public:
    void forward (const float* x, size_t n, int order, Spectrum& out);      // zero-padded to 2^order
    void inverse (const Spectrum& in, int order, std::vector<float>& out);
    static int orderFor (size_t n) { int o = 1; while (((size_t) 1 << o) < n) ++o; return o; }
private:
    juce::dsp::FFT& get (int order);
    std::array<std::unique_ptr<juce::dsp::FFT>, 26> ffts;
    std::vector<float> work;
};

class Responses
{
public:
    void prepare (double sampleRate);
    // The impulse response of take number `take` (from 1), trimmed to the part that matters.
    std::shared_ptr<const Stereo> forTake (const Sound&, int take);
    Fourier fourier;
    static float ringTime (const RoomSpec&, float hz);
    static RoomSpec tuned (RoomSpec, const Sound&);
private:
    struct Cached { RoomSpec spec; float spread = -1; Stereo ir; };
    const Stereo& room (int which, const Sound&);
    void build (const RoomSpec&, float spread, Stereo&);
    void minimumPhase (std::vector<float>& logMagnitude, Spectrum& out);
    double sr = 48000; int order = 18; size_t n = 0;
    std::array<Cached, 2> cached;
    Sound lastSound; bool haveSound = false;
    std::map<int, std::shared_ptr<const Stereo>> made;   // by room share, when takes do not otherwise differ
};
} // namespace again
