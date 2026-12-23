#include "TapeEngine.h"

namespace again
{
static constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
static constexpr int kSeam = 960;   // samples blended where the loop joins

void Blend::add (float at, float p)
{
    const auto put = [this] (int t, float q)
    {
        if (q <= 1.0e-5f) return;
        for (int i = 0; i < count; ++i) if (take[(size_t) i] == t) { power[(size_t) i] += q; return; }
        if (count < 4) { take[(size_t) count] = t; power[(size_t) count++] = q; }
    };
    const int lo = (int) std::floor (at); const float f = at - (float) lo;
    put (lo, p * (1 - f)); put (lo + 1, p * f);
}

// Passes of the tape so far, to takes heard. The last part of each pass melts into the next take.
Blend walk (double passes, float takes, int first, int pace, AtEnd end, float splice)
{
    Blend b;
    if (pace <= 0 || takes <= (float) first) { b.add (takes, 1); return b; }
    const double q = std::max (0.0, passes) / pace; const auto step = (juce::int64) q;
    const int top = (int) std::ceil (takes) - first;
    const auto at = [&] (juce::int64 i)
    {
        juce::int64 k = i;
        if (end == AtEnd::stay) k = std::min<juce::int64> (i, top);
        else if (end == AtEnd::startAgain) k = i % (top + 1);
        else { k = i % (2 * top); if (k > top) k = 2 * top - k; }
        return std::min ((float) (first + (int) k), takes);
    };
    const float x = splice <= 0 ? 0.0f : juce::jlimit (0.0f, 1.0f, ((float) (q - (double) step) - (1 - splice)) / splice);
    const float p = 0.5f - 0.5f * std::cos (x * juce::MathConstants<float>::pi);
    b.add (at (step), 1 - p); b.add (at (step + 1), p);
    return b;
}

TapeEngine::TapeEngine (std::function<Request()> ask) : juce::Thread ("Again and Again"), ask_ (std::move (ask)) {}
TapeEngine::~TapeEngine() { stopThread (20000); }

void TapeEngine::prepare (double rate, int maxBlock)
{
    stopThread (20000);
    juce::AudioBuffer<float> kept; double beats = 0, bpm = 0; const double before = sr;
    if (rate != sr) kept = passage (beats, bpm);
    const bool changed = ! prepared || rate != sr;
    sr = rate; maxBlock_ = juce::jlimit (32, 512, maxBlock);
    {
        const juce::ScopedLock l (workLock);
        responses.prepare (sr);
        if (changed)
        {
            for (auto& t : tapes) for (auto& c : t) c.assign (longest() + kSeam + 16, 0.0f);
            for (auto& v : voices) v = {};
            pending = -1; haveLive = false; products.clear();
            conv = std::make_unique<juce::dsp::Convolution> (juce::dsp::Convolution::NonUniform { 512 });
            conv->prepare ({ sr, 512, 2 });
            juce::AudioBuffer<float> d (2, 64); d.clear(); d.setSample (0, 0, 1); d.setSample (1, 0, 1);
            sinceIr = 0; expectIr = d.getNumSamples();
            conv->loadImpulseResponse (std::move (d), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
        }
        for (auto& c : pre) c.assign ((size_t) (sr * 0.006), 0.0f);
        for (auto& c : wet) c.assign (512, 0.0f);
        for (auto& c : flutter) c.assign ((size_t) 1 << 13, 0.0f);
        // Two hands, not quite together
        clap.assign ((size_t) (sr * 0.09), 0.0f); std::minstd_rand rng (5); float band = 0, low = 0;
        for (size_t i = 0; i < clap.size(); ++i)
        {
            const float t = (float) i / (float) sr; float e = 0;
            for (float at : { 0.0f, 0.007f, 0.013f }) if (t >= at) e += std::exp (-(t - at) * (at > 0.01f ? 95.0f : 420.0f));
            const float w = (float) rng() / (float) std::minstd_rand::max() * 2 - 1;
            low += (w - low) * std::min (1.0f, 15000.0f / (float) sr); band += (low - band) * std::min (1.0f, 4200.0f / (float) sr);
            clap[i] = (low - band) * e * 0.8f;
        }
        clapAt = clap.size();
    }
    prepared = true;
    if (kept.getNumSamples() > 0) loadPassage (kept, before, beats, bpm);
    first = true;
    startThread (juce::Thread::Priority::normal);
}

void TapeEngine::reset()
{
    for (auto& v : voices) v = {};
    if (conv) conv->reset();
    for (auto& c : flutter) std::fill (c.begin(), c.end(), 0.0f);
    clapAt = clap.size();
}

// ---------------------------------------------------------------- the worker

void TapeEngine::run()
{
    while (! threadShouldExit())
    {
        bool did; { const juce::ScopedLock l (workLock); did = workOnce(); }
        if (! did) wait (15);
    }
}

void TapeEngine::collect() { old.erase (std::remove_if (old.begin(), old.end(), [] (const TakePtr& t) { return t.use_count() == 1; }), old.end()); }

void TapeEngine::publish (std::shared_ptr<Take> t)
{
    const auto n = (size_t) t->number;
    TakePtr was, now = std::move (t);
    { const juce::SpinLock::ScopedLockType l (lock); was = slots[n]; slots[n] = now; }
    if (was) old.push_back (std::move (was));
}

bool TapeEngine::workOnce()
{
    collect();
    if (const int which = pending.load(); which >= 0)   // something has just been recorded
    {
        copying = true;
        const size_t len = (size_t) pendingLength.load(); const int id = pendingId.load();
        auto t = std::make_shared<Take>(); t->tape = id;
        for (size_t c = 0; c < 2; ++c)
        {
            const auto& from = tapes[(size_t) which][c];
            auto& a = t->audio[c]; a.assign (from.begin(), from.begin() + (std::ptrdiff_t) len);
            const size_t seam = std::min<size_t> (kSeam, len / 4);
            for (size_t i = 0; i < seam; ++i) { const float x = (float) i / (float) seam; a[i] = a[i] * std::sqrt (x) + from[len + i] * std::sqrt (1 - x); }
        }
        pending = -1; copying = false;
        finish (*t, nullptr, 0);
        std::array<TakePtr, kMaxTakes + 1> gone;
        if (id == tapeId.load())
        {
            { const juce::SpinLock::ScopedLockType l (lock); gone = slots; for (auto& s : slots) s.reset(); slots[0] = t; }
            for (auto& g : gone) if (g) old.push_back (std::move (g));
        }
        return true;
    }
    const auto want = ask_();
    return want.live ? workLive (want) : workTape (want);
}

bool TapeEngine::workTape (const Request& want)
{
    if (haveLive) { haveLive = false; products.clear(); }
    const auto origin = take (0);
    if (! origin) { made = 0; buildingTape = -1; return false; }
    const int need = std::min (kMaxTakes, (int) std::ceil (want.takes));
    const bool newTape = buildingTape != origin->tape, changed = newTape || ! (building == want.sound);
    // While something is being turned, finish as far as the take being heard before starting over, or it would never be heard to change.
    if (changed && (newTape || nextNumber > std::min (need, (int) std::ceil (heard.load()))))
    {
        building = want.sound; buildingTape = origin->tape; nextNumber = 1; ++revision; made = 0;
        if (newTape)
            for (size_t c = 0; c < 2; ++c)
            {
                double low = 0, sum = 0; const double k = 1 - std::exp (-kTwoPi * 160.0 / sr);
                for (float v : origin->audio[c]) { low += (v - low) * k; sum += juce::square (v - low); }
                reference[c] = std::max (0.004f, (float) std::sqrt (sum / (double) origin->audio[c].size()));
            }
    }
    if (nextNumber > need) return false;
    const auto before = take (nextNumber - 1);
    if (! before || before->tape != buildingTape) { nextNumber = 1; return false; }
    auto t = nextTake (*before, building, nextNumber);
    if (tapeId.load() != buildingTape) return true;
    publish (std::move (t)); made = nextNumber++;
    return true;
}

// Plays one take into the room and records it. The passage is a loop, so what rings past its end lands on its beginning.
std::shared_ptr<Take> TapeEngine::nextTake (const Take& before, const Sound& s, int number)
{
    const auto h = responses.forTake (s, number);
    const auto& m = machines()[(size_t) s.machine];
    const size_t L = before.audio[0].size();
    auto t = std::make_shared<Take>(); t->number = number; t->tape = before.tape; t->revision = revision.load();
    const int order = Fourier::orderFor (L + (*h)[0].size());
    std::array<Spectrum, 2> Y; Spectrum H; std::vector<float> y, x;
    std::array<float, 2> loud {};
    std::minstd_rand rng ((unsigned) (number * 7919 + 13));
    const auto random = [&rng] { return (float) rng() / (float) std::minstd_rand::max(); };
    // Wow and flutter go round a whole number of times, so that the loop still joins up
    const double secs = (double) L / sr; const float slow = (float) std::max (1.0, std::round (secs * (0.45 + 0.5 * random()))), quick = (float) std::max (1.0, std::round (secs * (5.0 + 3.0 * random())));
    const float p1 = random() * kTwoPi, p2 = random() * kTwoPi;
    for (size_t c = 0; c < 2; ++c)
    {
        const float* in = before.audio[c].data();
        if (s.turnOver) { x.assign (before.audio[c].rbegin(), before.audio[c].rend()); in = x.data(); }
        fourier.forward (in, L, order, Y[c]);
        fourier.forward ((*h)[c].data(), (*h)[c].size(), order, H);
        for (size_t i = 0; i < H.size(); ++i) Y[c][i] *= H[i];
        fourier.inverse (Y[c], order, y);
        auto& a = t->audio[c]; a.assign (L, 0.0f);
        for (size_t i = 0, end = std::min (y.size(), L + (*h)[c].size()), at = 0; i < end; ++i) { a[at] += y[i]; if (++at == L) at = 0; }

        const auto measure = [&] { double low = 0, sum = 0; const double k = 1 - std::exp (-kTwoPi * 160.0 / sr); for (float v : a) { low += (v - low) * k; sum += juce::square (v - low); } return (float) std::sqrt (sum / (double) L); };
        const auto settle = [&] (bool cap)   // the engineer sets the level
        {
            const float now = measure(); float g = now > 1.0e-9f ? reference[c] / now : 0.0f, peak = 0;
            for (float v : a) peak = std::max (peak, std::abs (v));
            if (cap && peak * g > 0.97f) g = 0.97f / peak;
            for (auto& v : a) v *= g;
            loud[c] = peak * g;
        };
        settle (false);
        if (s.wear > 0 && m.drive > 0)
        {
            const float d = m.drive * s.wear * 0.55f / std::max (0.02f, loud[c]);
            for (auto& v : a) v = std::tanh (v * d) / d;
        }
        if (s.wear > 0 && m.wowMs + m.flutterMs > 0)
        {
            x = a; const float w = m.wowMs * s.wear * 0.001f * (float) sr, f = m.flutterMs * s.wear * 0.001f * (float) sr;
            const auto n = (std::ptrdiff_t) L;
            for (size_t i = 0; i < L; ++i)
            {
                const float ph = kTwoPi * (float) ((double) i / (double) L);
                const float d = w * std::sin (slow * ph + p1) + f * std::sin (quick * ph + p2);
                const float fl = std::floor (d), q = d - fl; auto j = ((std::ptrdiff_t) i + (std::ptrdiff_t) fl) % n; if (j < 0) j += n;
                const auto at = [&] (std::ptrdiff_t k) { k += j; if (k < 0) k += n; else if (k >= n) k -= n; return x[(size_t) k]; };
                const float y0 = at (-1), y1 = at (0), y2 = at (1), y3 = at (2);
                a[i] = y1 + 0.5f * q * (y2 - y0 + q * (2 * y0 - 5 * y1 + 4 * y2 - y3 + q * (3 * (y1 - y2) + y3 - y0)));
            }
        }
        if (m.bits > 0) { const float q = (float) (1 << (m.bits - 1)), top = std::max (0.05f, loud[c]); for (auto& v : a) v = std::round (v / top * q) / q * top; }
        if (s.wear > 0 && m.hissDb > -150)
        {
            const float g = std::pow (10.0f, m.hissDb / 20) * s.wear * 1.6f; float low = 0;
            for (auto& v : a) { const float w = random() * 2 - 1; low += (w - low) * 0.35f; v += low * g; }
        }
        settle (true);
    }
    finish (*t, Y.data(), order);
    return t;
}

void TapeEngine::finish (Take& t, const Spectrum* Y, int order) const
{
    const size_t L = t.audio[0].size();
    for (size_t i = 0; i < t.peaks.size(); ++i)
    {
        float p = 0; for (size_t j = i * L / t.peaks.size(), e = (i + 1) * L / t.peaks.size(); j < e; ++j) p = std::max (p, std::abs (t.audio[0][j]) + std::abs (t.audio[1][j]));
        t.peaks[i] = p * 0.5f;
    }
    if (Y == nullptr) return;
    const float df = (float) (sr / (double) ((size_t) 1 << order));
    const size_t lo = (size_t) (45 / df) + 1, hi = std::min (Y[0].size(), (size_t) (3500 / df));
    for (size_t k = 0; k < t.notes.size(); ++k)
    {
        float best = 0;
        for (size_t i = lo; i < hi; ++i)
        {
            const float p = std::norm (Y[0][i]) + std::norm (Y[1][i]); if (p <= best) continue;
            const float f = (float) i * df; bool near = false;
            for (size_t j = 0; j < k; ++j) near = near || std::abs (std::log2 (f / t.notes[j])) < 0.09f;
            if (! near) { best = p; t.notes[k] = f; }
        }
    }
}

// Every take between the source and the listener, multiplied into one long response.
bool TapeEngine::workLive (const Request& want)
{
    buildingTape = -1;
    Blend b; b.count = juce::jlimit (0, 4, liveCount.load());
    for (size_t i = 0; i < 4; ++i) { b.take[i] = liveTake[i].load(); b.power[i] = std::round (livePower[i].load() * 24) / 24; }
    if (b.count == 0) b.add (want.takes, 1);
    { const juce::SpinLock::ScopedLockType l (lock); if (haveFreshIr) return false; }   // the last one has not been picked up yet
    if (haveLive && lastLive.sound == want.sound && lastLiveBlend.count == b.count && lastLiveBlend.take == b.take && lastLiveBlend.power == b.power) return false;
    if (! haveLive || ! (lastLive.sound == want.sound)) products.clear();
    lastLive = want; lastLiveBlend = b; haveLive = true;

    int top = 0; for (int i = 0; i < b.count; ++i) if (b.power[(size_t) i] > 0) top = std::max (top, b.take[(size_t) i]);
    top = std::min (top, kMaxTakes);
    const int order = Fourier::orderFor ((size_t) (sr * 6)); const size_t bins = ((size_t) 1 << (order - 1)) + 1; const float df = (float) (sr / (double) ((size_t) 1 << order));
    std::array<Spectrum, 2> all, sum, H; for (size_t c = 0; c < 2; ++c) { all[c].assign (bins, 1.0f); sum[c].assign (bins, 0.0f); }
    std::shared_ptr<const Stereo> last;
    std::array<double, 2> pink; double pinkAll = 0; for (size_t i = (size_t) (60 / df); i < std::min (bins, (size_t) (9000 / df)); ++i) pinkAll += 1.0 / (double) i;
    int start = 0, lowest = top;
    for (int i = 0; i < b.count; ++i) lowest = std::min (lowest, b.take[(size_t) i]);
    for (const auto& [k, v] : products) if (k <= lowest) { start = k; all = v; }
    for (int k = start; k <= top; ++k)
    {
        const auto known = products.find (k);
        if (known != products.end()) all = known->second;
        else if (k > 0)
        {
            const auto h = responses.forTake (want.sound, k);
            if (h != last) { for (size_t c = 0; c < 2; ++c) fourier.forward ((*h)[c].data(), (*h)[c].size(), order, H[c]); last = h; }
            for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < bins; ++i) all[c][i] *= H[c][i];
        }
        for (size_t c = 0; c < 2; ++c) { pink[c] = 0; for (size_t i = (size_t) (60 / df); i < std::min (bins, (size_t) (9000 / df)); ++i) pink[c] += std::norm (all[c][i]) / (double) i; }
        for (size_t c = 0; c < 2; ++c) { const float g = (float) std::sqrt (pinkAll / std::max (1.0e-30, pink[c])); for (auto& v : all[c]) v *= g; }
        if (k >= lowest) products[k] = all;
        for (int i = 0; i < b.count; ++i) if (b.take[(size_t) i] == k) { const float g = std::sqrt (b.power[(size_t) i]); for (size_t c = 0; c < 2; ++c) for (size_t j = 0; j < bins; ++j) sum[c][j] += g * all[c][j]; }
    }
    for (auto it = products.begin(); it != products.end();) it = it->first < lowest || it->first > top ? products.erase (it) : std::next (it);
    std::array<std::vector<float>, 2> ir; for (size_t c = 0; c < 2; ++c) fourier.inverse (sum[c], order, ir[c]);
    double total = 0; for (const auto& c : ir) for (float v : c) total += (double) v * v;
    size_t from = 0, to = ir[0].size(); double run = 0;
    const auto at = [&] (size_t i) { return (double) ir[0][i] * ir[0][i] + (double) ir[1][i] * ir[1][i]; };
    while (from + 64 < to && run + at (from) < total * 0.002) run += at (from++);          // many takes start slowly: skip most of the wait
    from = from > (size_t) (sr * 0.004) && b.take[0] > 0 ? from - (size_t) (sr * 0.004) : 0;
    run = 0; while (to > from + 256 && run + at (to - 1) < total * 1.0e-6) run += at (--to);
    const size_t len = std::min (to - from, (size_t) (sr * 8)), out = len < 4 ? 4 : len, fade = out / 8, in = from > 0 ? (size_t) (sr * 0.003) : 0;
    irCount = (irCount + 1) % 7;
    juce::AudioBuffer<float> buffer (2, (int) out + 1 + irCount); buffer.clear();   // never the same length twice running, so that its arrival can be seen
    for (int c = 0; c < 2; ++c) for (size_t i = 0; i < out && from + i < ir[0].size(); ++i)
        buffer.setSample (c, (int) i, ir[(size_t) c][from + i] * (i < in ? (float) i / (float) in : 1.0f) * (i + fade > out ? (float) (out - i) / (float) fade : 1.0f));

    Take look; std::array<float, 3> notes {};
    for (size_t k = 0; k < 3 && top > 0; ++k)
    {
        double best = 0;
        for (size_t i = (size_t) (45 / df); i < (size_t) (3500 / df); ++i)
        {
            const double p = (std::norm (sum[0][i]) + std::norm (sum[1][i])) / (double) i; if (p <= best) continue;
            const float f = (float) i * df; bool near = false; for (size_t j = 0; j < k; ++j) near = near || std::abs (std::log2 (f / notes[j])) < 0.09f;
            if (! near) { best = p; notes[k] = f; }
        }
    }
    const juce::SpinLock::ScopedLockType l (lock);
    std::swap (freshIr, buffer); haveFreshIr = true; liveNotes_ = notes;
    return true;
}

// ---------------------------------------------------------------- from outside

TakePtr TapeEngine::take (int n) const { const juce::SpinLock::ScopedLockType l (lock); return slots[(size_t) juce::jlimit (0, kMaxTakes, n)]; }

bool TapeEngine::loadPassage (const juce::AudioBuffer<float>& in, double rate, double beats, double bpm)
{
    if (in.getNumSamples() < 64 || in.getNumChannels() < 1 || rate <= 0) return false;
    const double ratio = rate / sr; const size_t n = std::min (longest(), (size_t) std::llround ((double) in.getNumSamples() / ratio));
    if ((double) n < sr * 0.05) return false;
    auto t = std::make_shared<Take>();
    for (int c = 0; c < 2; ++c)
    {
        const float* x = in.getReadPointer (std::min (c, in.getNumChannels() - 1)); auto& a = t->audio[(size_t) c]; a.resize (n);
        if (std::abs (ratio - 1) < 1.0e-9) std::copy_n (x, n, a.begin());
        else
        {
            std::vector<float> padded ((size_t) in.getNumSamples() + 16, 0.0f); std::copy_n (x, in.getNumSamples(), padded.begin());
            juce::WindowedSincInterpolator s; std::vector<float> o (n + 128, 0.0f); const int lag = (int) (juce::WindowedSincInterpolator::getBaseLatency() / ratio);
            s.process (ratio, padded.data(), o.data(), (int) n + lag, (int) padded.size(), 0);
            std::copy_n (o.begin() + lag, n, a.begin());
        }
    }
    finish (*t, nullptr, 0);
    const int id = ++tapeId; t->tape = id; tapeBeats = beats; tapeBpm = bpm;
    std::array<TakePtr, kMaxTakes + 1> gone;
    { const juce::SpinLock::ScopedLockType l (lock); gone = slots; for (auto& s : slots) s.reset(); slots[0] = t; }
    { const juce::ScopedLock l (workLock); for (auto& g : gone) if (g) old.push_back (std::move (g)); }
    loadedLength = (int) n;
    return true;
}
juce::AudioBuffer<float> TapeEngine::passage (double& beats, double& bpm) const
{
    const auto t = take (0); if (! t) return {};
    juce::AudioBuffer<float> b (2, (int) t->audio[0].size());
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, t->audio[(size_t) c].data(), b.getNumSamples());
    beats = tapeBeats.load(); bpm = tapeBpm.load();
    return b;
}
void TapeEngine::erase()
{
    ++tapeId; std::array<TakePtr, kMaxTakes + 1> gone;
    { const juce::SpinLock::ScopedLockType l (lock); gone = slots; for (auto& s : slots) s.reset(); }
    { const juce::ScopedLock l (workLock); for (auto& g : gone) if (g) old.push_back (std::move (g)); }
    loadedLength = -1;
}

// ---------------------------------------------------------------- the audio thread

void TapeEngine::beginRecording (const Controls& c, const Host& h)
{
    if (copying.load() || pending.load() >= 0) return;
    tapeIn ^= 1;
    for (auto& v : voices) if (v.on && v.raw == &tapes[(size_t) tapeIn]) v = {};
    const double secs = c.beats > 0 ? c.beats * 60.0 / juce::jlimit (20.0, 400.0, h.bpm) : c.seconds;
    wanted = std::min (longest(), (size_t) std::max (sr * 0.25, secs * sr));
    recorded = 0; tailing = false; state = State::recording;
    startPpq = h.ppq; tapeBeats = c.beats > 0 && h.hasPpq ? c.beats : 0.0; tapeBpm = h.bpm;
}
void TapeEngine::endRecording()
{
    length = recorded; ++tapeId; extra = kSeam; tailing = true;
    state = State::playing; rolling = true; pos = 0; passes = 0; speed = 1;
}

float TapeEngine::readVoice (const Voice& v, int ch) const
{
    const float* a = v.take ? v.take->audio[(size_t) ch].data() : (*v.raw)[(size_t) ch].data();
    const size_t i = std::min ((size_t) v.pos, v.length - 1); const float f = (float) (v.pos - (double) i);
    if (f < 1.0e-6f) return a[i];
    return a[i] + f * (a[i + 1 >= v.length ? 0 : i + 1] - a[i]);
}

void TapeEngine::aimVoices (const Blend& b)
{
    for (auto& v : voices) v.goal = 0;
    if (state.load() != State::playing || length == 0) return;
    const int id = tapeId.load();
    std::array<TakePtr, 4> want; std::array<bool, 4> found {}; bool any = false;
    {
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (! l.isLocked()) { for (auto& v : voices) if (v.tape == id && v.on) v.goal = v.gain; return; }
        for (int i = 0; i < b.count; ++i)
            for (int k = std::min (kMaxTakes, b.take[(size_t) i]); k >= 0 && ! found[(size_t) i]; --k)   // not made yet: the last one that is
                if (const auto& s = slots[(size_t) k]; s && s->tape == id) { want[(size_t) i] = s; found[(size_t) i] = any = true; }
    }
    const auto aim = [&] (const TakePtr& t, const std::array<std::vector<float>, 2>* raw, float power)
    {
        Voice* spare = nullptr;
        for (auto& v : voices)
        {
            if (v.on && v.tape == id && v.take == t && v.raw == raw) { v.goal = std::sqrt (juce::square (v.goal) + power); return; }
            if (! v.on && ! spare) spare = &v;
        }
        if (! spare) { spare = &voices[0]; for (auto& v : voices) if (v.goal == 0 && v.gain < spare->gain) spare = &v; }
        *spare = { t, raw, id, t ? t->number : 0, length, pos, 0, std::sqrt (power), true };
    };
    if (! any) { if (loadedLength.load() == 0) aim (nullptr, &tapes[(size_t) tapeIn], 1); return; }
    for (int i = 0; i < b.count; ++i) if (found[(size_t) i]) aim (want[(size_t) i], nullptr, b.power[(size_t) i]);
}

void TapeEngine::process (const float* inL, const float* inR, float* outL, float* outR, int n, const Controls& c, const Host& h, bool offline)
{
    if (! prepared) return;
    if (first) { liveAmount = c.live ? 1.0f : 0.0f; gainNow = juce::Decibels::decibelsToGain (c.levelDb); wasRecord = c.record; wasTop = c.fromTop; wasClap = c.clap; first = false; }
    if (const int len = loadedLength.exchange (0); len != 0)
    {
        if (len > 0) { length = (size_t) len; pos = passes = 0; state = State::playing; rolling = h.playing; startPpq = 0; tapeBeats = 0; speed = 0; }
        else { length = 0; state = State::empty; rolling = false; }
        tailing = false;
    }
    // Things that have just happened
    if (c.clap && ! wasClap) clapAt = 0;
    const bool begins = h.playing && ! wasPlaying, stops = ! h.playing && wasPlaying;
    bool record = c.record && ! wasRecord;
    if (c.fromTop && ! wasTop) { pos = passes = livePasses = 0; if (state.load() == State::playing) rolling = true; for (auto& v : voices) v.goal = 0, v.tape = -1; }
    if (const float to = jumpTo.exchange (-1); to >= 0) { const double at = std::max (0.0, (double) to - (c.live ? 0 : 1)) * std::max (1, c.pace); if (c.live) livePasses = at; else { passes = at + pos / (double) std::max<size_t> (1, length); if (length > 0 && state.load() == State::playing) rolling = true; } }
    wasClap = c.clap; wasRecord = c.record; wasTop = c.fromTop; wasPlaying = h.playing;
    if (begins) { livePasses = 0; if (length > 0 && state.load() == State::playing) rolling = true; if (c.when == Catch::transport && ! c.live) { beginRecording (c, h); record = false; } }
    if (stops)
    {
        rolling = false;
        if (state.load() == State::recording) { if ((double) recorded > sr * 0.25) { endRecording(); rolling = false; } else state = length > 0 ? State::playing : State::empty; }
        if (state.load() == State::waiting) state = length > 0 ? State::playing : State::empty;
    }
    if (! c.live)
    {
        if (record)
        {
            if (state.load() == State::recording) { if ((double) recorded > sr * 0.25) endRecording(); }
            else if (c.when == Catch::firstSound) state = state.load() == State::listening ? (length > 0 ? State::playing : State::empty) : State::listening;
            else if (c.beats > 0 && h.playing && h.hasPpq) state = State::waiting;
            else beginRecording (c, h);
        }
        if (state.load() == State::empty && c.when == Catch::firstSound) state = State::listening;
        if (state.load() == State::listening && c.when != Catch::firstSound) state = length > 0 ? State::playing : State::empty;
    }
    for (int at = 0; at < n;)
    {
        const int some = std::min (n - at, c.live || liveAmount > 0 ? std::min (512, maxBlock_) : 128);
        Host here = h; if (h.playing) here.ppq += (double) at / sr * h.bpm / 60.0;
        chunk (inL + at, inR + at, outL + at, outR + at, some, c, here, offline);
        at += some;
    }
}

void TapeEngine::chunk (const float* inL, const float* inR, float* outL, float* outR, int n, const Controls& c, const Host& h, bool offline)
{
    const double pass = length > 0 && ! c.live ? (double) length : std::max (sr * 0.25, (c.beats > 0 ? c.beats * 60.0 / juce::jlimit (20.0, 400.0, h.bpm) : c.seconds) * sr);
    const Blend blend = walk (c.live ? livePasses : passes, c.takes, c.live ? 0 : 1, c.pace, c.end, c.splice);
    heard = blend.centre();
    for (int i = 0; i < 4; ++i) { liveTake[(size_t) i] = blend.take[(size_t) i]; livePower[(size_t) i] = i < blend.count ? blend.power[(size_t) i] : 0.0f; }
    liveCount = blend.count;
    if (offline) catchUp();

    // Keep in step with the song
    if (const double beats = tapeBeats.load(); state.load() == State::playing && beats > 0 && h.playing && h.hasPpq && rolling.load() && ! c.hold && std::abs (h.bpm - tapeBpm.load()) < 0.01 && length > 0)
    {
        double should = std::fmod (h.ppq - startPpq, beats); if (should < 0) should += beats;
        should *= (double) length / beats; double off = std::abs (should - pos); off = std::min (off, (double) length - off);
        if (off > 96) { pos = should; for (auto& v : voices) if (v.tape == tapeId.load()) v.tape = -1; }
    }
    if (! c.live || liveAmount < 1) aimVoices (blend);

    const bool wantLive = c.live; const float fadeStep = 1.0f / (0.02f * (float) sr), speedStep = 1.0f / (0.45f * (float) sr);
    const float dry = std::min (1.0f, 2 * (1 - c.mix)), wetGain = std::min (1.0f, 2 * c.mix), gain = juce::Decibels::decibelsToGain (c.levelDb);
    const bool goes = rolling.load() && ! c.hold;
    float peakIn = 0, peakOut = 0;

    if (liveAmount > 0 || wantLive)
    {
        int fresh = 0;
        {
            const juce::SpinLock::ScopedTryLockType l (lock);
            // The convolver takes 50 ms to change over, and will not start another change before that is done
            if (l.isLocked() && haveFreshIr && sinceIr > (int) (0.06 * sr)) { sinceIr = 0; expectIr = freshIr.getNumSamples(); fresh = freshIr.getNumSamples(); conv->loadImpulseResponse (std::move (freshIr), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no); haveFreshIr = false; }
        }
        for (int i = 0; i < n; ++i) { const float k = clapAt + (size_t) i < clap.size() ? clap[clapAt + (size_t) i] : 0.0f; wet[0][(size_t) i] = inL[i] + k; wet[1][(size_t) i] = inR[i] + k; }
        float* ch[2] { wet[0].data(), wet[1].data() };
        if (fresh > 0 && offline)   // a bounce must not depend on how quickly another thread got round to it
        {
            juce::dsp::AudioBlock<float> none (ch, 2, (size_t) 0);
            for (int tries = 0; tries < 2000 && conv->getCurrentIRSize() != fresh; ++tries) { conv->process (juce::dsp::ProcessContextReplacing<float> (none)); if (conv->getCurrentIRSize() != fresh) juce::Thread::sleep (1); }
        }
        juce::dsp::AudioBlock<float> block (ch, 2, (size_t) n); if (conv->getCurrentIRSize() == expectIr) sinceIr = std::min (sinceIr + n, 1 << 30);
        conv->process (juce::dsp::ProcessContextReplacing<float> (block));

        const auto& m = machines()[(size_t) c.machine]; const float worn = c.wear * std::min (1.0f, heard.load());
        const float w = m.wowMs * worn * 0.001f * (float) sr * 2, f = m.flutterMs * worn * 0.001f * (float) sr * 2, d = 0.02f + m.drive * worn * 1.2f, hs = m.hissDb > -150 ? std::pow (10.0f, m.hissDb / 20) * worn * 0.7f : 0.0f;
        const size_t mask = flutter[0].size() - 1;
        for (int i = 0; i < n; ++i)
        {
            wobble += 1.0 / sr; if (wobble > 1000) wobble -= 1000;
            const float delay = w * (1 + std::sin ((float) std::fmod (wobble * 0.63, 1.0) * kTwoPi)) + f * (1 + std::sin ((float) std::fmod (wobble * 6.4, 1.0) * kTwoPi));
            for (size_t e = 0; e < 2; ++e)
            {
                auto& line = flutter[e]; line[flutterAt & mask] = wet[e][(size_t) i];
                const size_t j = (size_t) delay; const float q = delay - (float) j;
                float v = line[(flutterAt - j) & mask] * (1 - q) + line[(flutterAt - j - 1) & mask] * q;
                v = std::tanh (v * d) / d;
                const float noise = (float) hiss() / (float) std::minstd_rand::max() * 2 - 1; hissLow[e] += (noise - hissLow[e]) * 0.35f;
                wet[e][(size_t) i] = v + hissLow[e] * hs;
            }
            ++flutterAt;
        }
    }

    for (int i = 0; i < n; ++i)
    {
        const float k = clapAt < clap.size() ? clap[clapAt++] : 0.0f;
        const float l = inL[i] + k, r = inR[i] + k; peakIn = std::max (peakIn, std::max (std::abs (l), std::abs (r)));

        // ---- the recording side
        auto st = state.load (std::memory_order_relaxed);
        if (! c.live)
        {
            if (st == State::listening && std::max (std::abs (l), std::abs (r)) > 0.012f)
            {
                beginRecording (c, h); st = state.load();
                if (st == State::recording) for (size_t j = 0; j < pre[0].size(); ++j) { const size_t q = (preAt + j) % pre[0].size(); tapes[(size_t) tapeIn][0][recorded] = pre[0][q]; tapes[(size_t) tapeIn][1][recorded++] = pre[1][q]; }
            }
            else if (st == State::waiting)
            {
                const double grid = std::min (std::max (1.0, h.barBeats), std::max (0.25, c.beats > 0 ? c.beats : 4.0)), per = h.bpm / 60.0 / sr, now = h.ppq + i * per;
                if (std::floor (now / grid) != std::floor ((now - per) / grid)) { Host here = h; here.ppq = std::floor (now / grid) * grid; beginRecording (c, here); st = state.load(); }
            }
            if (st == State::recording)
            {
                tapes[(size_t) tapeIn][0][recorded] = l; tapes[(size_t) tapeIn][1][recorded] = r;
                if (++recorded >= wanted) { endRecording(); aimVoices (walk (0, c.takes, 1, c.pace, c.end, c.splice)); }
            }
            else if (tailing)
            {
                const size_t j = length + (size_t) (kSeam - extra); tapes[(size_t) tapeIn][0][j] = l; tapes[(size_t) tapeIn][1][j] = r;
                if (--extra <= 0) { tailing = false; pendingLength = (int) length; pendingId = tapeId.load(); pending = tapeIn; }
            }
            pre[0][preAt] = l; pre[1][preAt] = r; if (++preAt >= pre[0].size()) preAt = 0;
        }

        // ---- the playing side
        speed = juce::jlimit (0.0f, 1.0f, speed + (goes || (st == State::recording && state.load (std::memory_order_relaxed) == State::playing) ? speedStep : -speedStep));
        const bool playing = state.load (std::memory_order_relaxed) == State::playing;
        float a = 0, b = 0;
        for (auto& v : voices)
        {
            if (! v.on) continue;
            v.gain = v.gain < v.goal ? std::min (v.goal, v.gain + fadeStep) : std::max (v.goal, v.gain - fadeStep);
            if (v.gain <= 0 && v.goal <= 0) { v.on = false; continue; }
            a += v.gain * readVoice (v, 0); b += v.gain * readVoice (v, 1);
            v.pos += speed; if (v.pos >= (double) v.length) v.pos -= (double) v.length;
        }
        const float roll = std::min (1.0f, speed * 3); a *= roll; b *= roll;
        if (playing && length > 0) { pos += speed; if (pos >= (double) length) pos -= (double) length; passes += speed / (double) length; }
        if (! h.known || h.playing || ! h.hasPpq) livePasses += c.hold ? 0.0 : 1.0 / pass;

        const float through = playing && goes ? dry : 1.0f; thru += juce::jlimit (-fadeStep, fadeStep, through - thru);
        liveAmount = juce::jlimit (0.0f, 1.0f, liveAmount + (wantLive ? fadeStep : -fadeStep));
        gainNow += (gain - gainNow) * 0.002f;
        const float dryTape = std::max (thru, k != 0 ? 0.6f : 0.0f);
        float x = (l * dryTape + a * wetGain) * (1 - liveAmount), y = (r * dryTape + b * wetGain) * (1 - liveAmount);
        if (liveAmount > 0) { x += liveAmount * (l * dry + wet[0][(size_t) i] * wetGain); y += liveAmount * (r * dry + wet[1][(size_t) i] * wetGain); }
        const auto limit = [] (float v) { const float m = std::abs (v); return m <= 0.9f ? v : std::copysign (0.9f + 0.6f * std::tanh ((m - 0.9f) / 0.6f), v); };
        outL[i] = limit (x * gainNow); outR[i] = limit (y * gainNow);
        const float o = std::max (std::abs (outL[i]), std::abs (outR[i])); peakOut = std::max (peakOut, o);
        scopeHold = std::max (scopeHold, o);
        if (++scopeN >= (int) (sr / 90)) { const int q = scopeAt.load(); scope[(size_t) q] = scopeHold; scopeAt = (q + 1) % (int) scope.size(); scopeHold = 0; scopeN = 0; }
    }
    inLevel = std::max (peakIn, inLevel.load() * 0.9f); outLevel = std::max (peakOut, outLevel.load() * 0.9f);
    position = state.load() == State::recording && wanted > 0 ? (float) recorded / (float) wanted : length > 0 && ! c.live ? (float) (pos / (double) length) : (float) std::fmod (livePasses, 1.0);
    reelSpeed = c.live ? (c.hold ? 0.0f : 1.0f) : state.load() == State::recording ? 1.0f : state.load() == State::playing ? speed : 0.0f;
}
} // namespace again
