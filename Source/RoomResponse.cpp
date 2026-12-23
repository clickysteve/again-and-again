#include "RoomResponse.h"
#include <random>

namespace again
{
static constexpr float kPi = juce::MathConstants<float>::pi;

juce::dsp::FFT& Fourier::get (int o)
{
    auto& f = ffts[(size_t) o];
    if (! f) f = std::make_unique<juce::dsp::FFT> (o);
    return *f;
}
void Fourier::forward (const float* x, size_t n, int order, Spectrum& out)
{
    const size_t size = (size_t) 1 << order;
    work.resize (size * 2);
    n = std::min (n, size);
    std::copy_n (x, n, work.begin()); std::fill (work.begin() + (std::ptrdiff_t) n, work.end(), 0.0f);
    get (order).performRealOnlyForwardTransform (work.data(), true);
    out.resize (size / 2 + 1);
    std::memcpy (out.data(), work.data(), out.size() * sizeof (Cplx));
}
void Fourier::inverse (const Spectrum& in, int order, std::vector<float>& out)
{
    const size_t size = (size_t) 1 << order;
    work.assign (size * 2, 0.0f);
    std::memcpy (work.data(), in.data(), std::min (in.size(), size / 2 + 1) * sizeof (Cplx));
    for (size_t i = 1; i < size / 2; ++i) { work[2 * (size - i)] = work[2 * i]; work[2 * (size - i) + 1] = -work[2 * i + 1]; }
    get (order).performRealOnlyInverseTransform (work.data());
    out.assign (work.begin(), work.begin() + (std::ptrdiff_t) size);
}

// ---- tables read between their points
template <size_t N> static float onOctaves (const std::array<float, N>& t, float hz, float first)
{
    const float at = juce::jlimit (0.0f, (float) N - 1.001f, std::log2 (std::max (1.0f, hz) / first));
    const size_t i = (size_t) at; return t[i] + (t[i + 1] - t[i]) * (at - (float) i);
}
static float gearDb (const std::array<float, 10>& t, float hz)
{
    // beyond the ends of the table, carry on falling
    const float off = hz < 31.25f ? -12.0f * std::log2 (31.25f / std::max (1.0f, hz)) : 0.0f;
    return onOctaves (t, hz, 31.25f) + off;
}

float Responses::ringTime (const RoomSpec& r, float hz)
{
    const auto& p = placeOf (r.place);
    const auto shape = [] (float w, float d, float h) { return w * d * h / (2 * (w * d + w * h + d * h)); };   // Sabine: volume over surface
    const float t = onOctaves (p.ring, hz, 62.5f) * shape (r.w, r.d, r.h) / shape (p.w, p.d, p.h) * std::pow (5.0f, 0.3f - r.furniture);
    return juce::jlimit (0.035f, 4.5f, t);
}
RoomSpec Responses::tuned (RoomSpec r, const Sound& s)
{
    r.w = tunedWall (r.w, s.key, s.chord); r.d = tunedWall (r.d, s.key, s.chord); r.h = tunedWall (r.h, s.key, s.chord);
    return r;
}

void Responses::prepare (double rate)
{
    if (rate == sr && n != 0) return;
    sr = rate;
    order = Fourier::orderFor ((size_t) (sr * 5.0)); n = (size_t) 1 << order;
    for (auto& c : cached) c.spread = -1;
    haveSound = false; made.clear();
}

// A bare shoebox room. Low down, every standing wave is worked out on its own: this is exact, and it is what the piece is about.
// Higher up there are thousands per hertz, so the walls' first reflections are placed and the rest is noise that dies away at the right rate.
void Responses::build (const RoomSpec& r, float spread, Stereo& out)
{
    const float c = kSpeedOfSound, V = r.w * r.d * r.h, S = 2 * (r.w * r.d + r.w * r.h + r.d * r.h);
    const size_t half = n / 2; const float df = (float) (sr / (double) n);
    const auto in = [] (float v) { return juce::jlimit (0.03f, 0.97f, v); };
    const std::array<float, 3> dim { r.w, r.d, r.h }, src { in (r.sx) * r.w, in (r.sy) * r.d, 0.37f * r.h };
    std::array<std::array<float, 3>, 2> ear;
    const float gap = std::min (0.45f * r.w, 0.8f) * spread;
    ear[0] = { juce::jlimit (0.02f * r.w, 0.98f * r.w, in (r.mx) * r.w - gap * 0.5f), in (r.my) * r.d, 0.62f * r.h };
    ear[1] = ear[0]; ear[1][0] = juce::jlimit (0.02f * r.w, 0.98f * r.w, in (r.mx) * r.w + gap * 0.5f);
    std::array<float, 2> direct;
    for (size_t e = 0; e < 2; ++e) direct[e] = std::max (0.05f, std::sqrt (juce::square (ear[e][0] - src[0]) + juce::square (ear[e][1] - src[1]) + juce::square (ear[e][2] - src[2])));

    // As far up as about 600 standing waves
    const auto count = [&] (float f) { const float k = f / c; return 4 * kPi / 3 * V * k * k * k + kPi / 4 * S * k * k + (r.w + r.d + r.h) / 2 * k; };
    float cross = 60; while (cross < 1800 && count (cross) < 600) cross *= 1.03f;

    const auto lowShare = [&] (float f) { const float x = juce::jlimit (0.0f, 1.0f, (std::log2 (f / cross) + 0.25f) * 2); return std::cos (x * kPi * 0.5f); };
    const size_t lowBins = std::min (half, (size_t) (cross * 1.2f / df) + 1);
    std::vector<float> w (lowBins), w2 (lowBins); std::array<std::vector<float>, 2> re, im;
    for (size_t i = 0; i < lowBins; ++i) { w[i] = 2 * kPi * df * (float) i; w2[i] = w[i] * w[i]; }
    for (size_t e = 0; e < 2; ++e) { re[e].assign (lowBins, 0); im[e].assign (lowBins, 0); }
    const float top = cross * 1.35f, scale = 4 * kPi * c * c / V;
    for (int a = 0; (float) a * c / (2 * r.w) < top; ++a)
        for (int b = 0; (float) b * c / (2 * r.d) < top; ++b)
            for (int d = 0; (float) d * c / (2 * r.h) < top; ++d)
            {
                const float fx = (float) a * c / (2 * r.w), fy = (float) b * c / (2 * r.d), fz = (float) d * c / (2 * r.h), f = std::sqrt (fx * fx + fy * fy + fz * fz);
                if (f <= 0 || f >= top) continue;
                const int walls = (a > 0) + (b > 0) + (d > 0);
                const float damp = 6.91f / ringTime (r, f) * (walls == 1 ? 0.72f : walls == 2 ? 1.0f : 1.2f);   // waves between just two walls last longest
                const auto shape = [&] (const std::array<float, 3>& p) { return std::cos ((float) a * kPi * p[0] / dim[0]) * std::cos ((float) b * kPi * p[1] / dim[1]) * std::cos ((float) d * kPi * p[2] / dim[2]); };
                const float g = scale * (float) (1 << walls) * shape (src), gl = g * shape (ear[0]), gr = g * shape (ear[1]);
                const float w0 = juce::square (2 * kPi * f) + damp * damp, dd = 2 * damp;
                float *rl = re[0].data(), *il = im[0].data(), *rr = re[1].data(), *ir = im[1].data(); const float *ww = w.data(), *ws = w2.data();
                for (size_t i = 0; i < lowBins; ++i)
                {
                    const float x = w0 - ws[i], y = dd * ww[i], q = 1.0f / (x * x + y * y);
                    rl[i] += gl * q * x; il[i] -= gl * q * y; rr[i] += gr * q * x; ir[i] -= gr * q * y;
                }
            }

    const float mid = ringTime (r, 1000), soak = juce::jlimit (0.01f, 0.9f, 0.161f * V / (S * mid)), bounce = std::sqrt (1 - soak);
    const float meanGap = 4 * V / S / c, early = juce::jlimit (0.004f, 0.12f, meanGap * 5);
    // Four fixed patterns of noise per ear, blended by where things are, so that moving something changes the room smoothly.
    const float turn1 = 9 * (r.sx + 0.7f * r.my) + 3 * std::log2 (r.w * r.h), turn2 = 9 * (r.sy - 0.6f * r.mx) + 3 * std::log2 (r.d);
    const std::array<float, 4> blend { std::cos (turn1) * std::cos (turn2), std::cos (turn1) * std::sin (turn2), std::sin (turn1) * std::cos (turn2), std::sin (turn1) * std::sin (turn2) };
    Spectrum noise, band; std::vector<float> x, sum, burst (n);
    std::array<Spectrum, 2> high;
    for (size_t e = 0; e < 2; ++e)
    {
        std::fill (burst.begin(), burst.end(), 0.0f);
        std::minstd_rand rng ((unsigned) (101 + r.place * 7 + (int) e * 1000)); 
        const size_t used = std::min (n, (size_t) (sr * 4.9));
        for (size_t i = 0; i < used; ++i)
            for (float b : blend) { const float u = (float) rng() / (float) std::minstd_rand::max() + (float) rng() / (float) std::minstd_rand::max() - 1.0f; burst[i] += b * u * 2.449f; }
        fourier.forward (burst.data(), n, order, noise);
        sum.assign (n, 0.0f);
        for (int b = 0; b < 8; ++b)
        {
            const float centre = 62.5f * (float) (1 << b);
            if (centre * 2 < cross) continue;
            band.assign (half + 1, {});
            const size_t from = b == 0 ? 1 : (size_t) (centre / 2 / df), to = b == 7 ? half : std::min (half, (size_t) (centre * 2 / df));
            for (size_t i = from; i <= to; ++i)
            {
                const float o = std::log2 ((float) i * df / centre);   // neighbours cross over an octave apart
                band[i] = noise[i] * ((b == 0 && o < 0) || (b == 7 && o > 0) ? 1.0f : std::cos (juce::jlimit (-1.0f, 1.0f, o) * kPi * 0.5f));
            }
            fourier.inverse (band, order, x);
            const float ring = ringTime (r, centre), level = std::sqrt (16 * kPi * ring / (0.161f * V) * 13.8f / (ring * (float) sr));
            const float step = std::exp (-6.91f / (ring * (float) sr)); float g = level;
            const size_t end = std::min (used, (size_t) (ring * 1.25f * (float) sr) + 64), grow = (size_t) (early * (float) sr);
            for (size_t i = 0; i < end; ++i, g *= step) sum[i] += x[i] * g * (i < grow ? (float) i / (float) grow : 1.0f);
        }
        // The first reflections, each a copy of the speaker in a mirror
        const float far = (early + 0.004f) * c + direct[e];
        const auto most = [&] (float size) { return juce::jlimit (1, 7, (int) std::ceil (far / (2 * size))); };
        for (int a = -most (r.w); a <= most (r.w); ++a) for (int b = -most (r.d); b <= most (r.d); ++b) for (int d = -most (r.h); d <= most (r.h); ++d)
            for (int m = 0; m < 8; ++m)
            {
                const int mx = m & 1, my = (m >> 1) & 1, mz = m >> 2;
                const float X = 2 * (float) a * r.w + (mx ? -src[0] : src[0]) - ear[e][0], Y = 2 * (float) b * r.d + (my ? -src[1] : src[1]) - ear[e][1], Z = 2 * (float) d * r.h + (mz ? -src[2] : src[2]) - ear[e][2];
                const float dist = std::max (0.05f, std::sqrt (X * X + Y * Y + Z * Z)); if (dist > far) continue;
                const int hits = std::abs (2 * a - mx) + std::abs (2 * b - my) + std::abs (2 * d - mz);
                const float at = std::max (0.0f, (dist - direct[e]) / c * (float) sr), fade = juce::jlimit (0.0f, 1.0f, (far - dist) / (0.6f * far));
                const size_t i = (size_t) at; const float frac = at - (float) i, g = std::pow (bounce, (float) hits) / dist * (hits == 0 ? 1.0f : std::sqrt (fade));
                if (i + 1 < n) { sum[i] += g * (1 - frac); sum[i + 1] += g * frac; }
            }
        fourier.forward (sum.data(), n, order, high[e]);
        const float lead = direct[e] / c;   // the wait before the first sound arrives is cut off the tape
        for (size_t i = 0; i <= half; ++i)
        {
            const float f = std::max (df, (float) i * df), lo = i < lowBins ? lowShare (f) : 0.0f;
            high[e][i] *= std::sqrt (std::max (0.0f, 1 - lo * lo));
            if (i < lowBins) high[e][i] += lo * Cplx (re[e][i], im[e][i]) * std::polar (1.0f, w[i] * lead);
        }
        high[e][0] = 0;
        fourier.inverse (high[e], order, out[e]);
    }
}

const Stereo& Responses::room (int which, const Sound& s)
{
    auto& k = cached[(size_t) which];
    const auto spec = tuned (s.room[(size_t) which], s);
    if (! (k.spec == spec) || k.spread != s.spread) { build (spec, s.spread, k.ir); k.spec = spec; k.spread = s.spread; }
    return k.ir;
}

// The quickest-starting filter with this loudness at each frequency.
void Responses::minimumPhase (std::vector<float>& logMag, Spectrum& out)
{
    const size_t half = n / 2;
    float top = -1.0e9f; for (float v : logMag) top = std::max (top, v);
    out.resize (half + 1);
    for (size_t i = 0; i <= half; ++i) out[i] = std::max (logMag[i], top - 13.0f);
    std::vector<float> cep; fourier.inverse (out, order, cep);
    for (size_t i = 1; i < half; ++i) cep[i] *= 2;
    std::fill (cep.begin() + (std::ptrdiff_t) half + 1, cep.end(), 0.0f);
    fourier.forward (cep.data(), n, order, out);
    for (auto& v : out) v = std::polar (std::exp (v.real()), v.imag());
}

std::shared_ptr<const Stereo> Responses::forTake (const Sound& s, int take)
{
    if (! haveSound || ! (lastSound == s)) { made.clear(); lastSound = s; haveSound = true; }
    const float share = roomTwoShare (s.route, take, s.routeTakes);
    const bool same = s.creep == 0 && s.wander == 0;
    const int key = same ? juce::roundToInt (share * 10000) : take;
    if (const auto it = made.find (key); it != made.end()) return it->second;

    const size_t half = n / 2; const float df = (float) (sr / (double) n);
    auto result = std::make_shared<Stereo>();
    // A coarse scale of notes, a quarter of a semitone apart, for everything that is a matter of tone
    static constexpr int steps = 48, octaves = 11; static constexpr float base = 11.0f;
    const auto noteAt = [] (float f) { return juce::jlimit (0.0f, (float) (steps * octaves) - 1.01f, std::log2 (std::max (base, f) / base) * steps); };
    std::vector<float> ripple (steps * octaves, 0.0f);
    if (s.wander > 0)   // somebody nudged the microphone: some notes are caught better, others worse
    {
        std::minstd_rand rng ((unsigned) (7919 + take * 104729)); rng.discard (4);
        for (size_t i = 0; i < ripple.size(); i += 4)
        {
            const float v = ((float) rng() / (float) std::minstd_rand::max() * 2 - 1) * 9.0f * s.wander;
            for (size_t j = i; j < std::min (i + 4, ripple.size()); ++j) ripple[j] = v;
        }
        for (int pass = 0; pass < 2; ++pass) for (size_t i = 1; i < ripple.size(); ++i) ripple[i] = 0.5f * (ripple[i] + ripple[i - 1]);
    }

    for (size_t e = 0; e < 2; ++e)
    {
        std::vector<float> h (n, 0.0f);
        for (int which = 0; which < 2; ++which)
        {
            const float g = which == 0 ? 1 - share : share;
            if (g <= 0) continue;
            const auto& r = room (which, s);
            double energy = 0; for (float v : r[0]) energy += v * v; for (float v : r[1]) energy += v * v;
            const float gg = g / (float) std::sqrt (std::max (1.0e-12, energy * 0.5));
            const double speed = std::pow (1.0 - 0.01 * s.creep, -(double) (take - 1));   // walls that close in: everything happens sooner, so higher
            if (s.creep == 0) for (size_t i = 0; i < n; ++i) h[i] += gg * r[e][i];
            else for (size_t i = 0; i < n; ++i)
            {
                const double at = (double) i * speed; const size_t j = (size_t) at; if (j + 2 >= n) break;
                const float f = (float) (at - (double) j); h[i] += gg * (float) std::sqrt (speed) * (r[e][j] + f * (r[e][j + 1] - r[e][j]));
            }
        }
        Spectrum H; fourier.forward (h.data(), n, order, H);

        const auto& spk = speakers()[(size_t) s.speaker].tone; const auto& mic = microphones()[(size_t) s.mic].tone; const auto& mac = machines()[(size_t) s.machine].tone;
        std::vector<double> power (half + 2, 0.0);
        for (size_t i = 0; i <= half; ++i) power[i + 1] = power[i] + std::norm (H[i]);
        std::vector<float> tone (steps * octaves);
        for (size_t i = 0; i < tone.size(); ++i)
        {
            const float f = base * std::pow (2.0f, (float) i / steps);
            const float gear = gearDb (spk, f) + gearDb (mic, f) + gearDb (mac, f);
            const size_t lo = juce::jlimit<size_t> (1, half, (size_t) (f * 0.64f / df)), hi = juce::jlimit<size_t> (lo + 1, half + 1, (size_t) (f * 1.56f / df) + 1);
            const float roomDb = 10 * std::log10 ((float) std::max (1.0e-12, (power[hi] - power[lo]) / (double) (hi - lo)));
            // The engineer evens things up between takes, but will only turn a knob so far
            const float evened = juce::jlimit (-24.0f, 18.0f, -(gear + roomDb) * 0.92f * s.balance);
            float db = gear + evened + ripple[i];
            if (f < 30) db -= 18 * std::log2 (30 / f);
            if (f > 15000) db -= 12 * std::log2 (f / 15000);
            tone[i] = db;
        }
        std::vector<float> logMag (half + 1);
        constexpr float toLog = 0.1151293f;
        for (size_t i = 0; i <= half; ++i)
        {
            const float f = std::max (1.0f, (float) i * df), at = noteAt (f); const size_t j = (size_t) at;
            float db = tone[j] + (tone[j + 1] - tone[j]) * (at - (float) j);
            if (s.key > 0)
            {
                const float m = hzToMidi (f), off = f < 38 ? 1.0f : std::abs (nearestChordNote (m, s.key, s.chord) - m);
                db -= 5.0f * (1 - std::exp (-juce::square (off / 0.33f)));
            }
            logMag[i] = db * toLog + (s.keepTime ? 0.5f * std::log (std::norm (H[i]) + 1.0e-14f) : 0.0f);
        }
        Spectrum M; minimumPhase (logMag, M);
        if (s.keepTime) H = std::move (M); else for (size_t i = 0; i <= half; ++i) H[i] *= M[i];
        H[0] = 0; H[half] = 0;
        fourier.inverse (H, order, (*result)[e]);
    }

    // Cut off the part nobody will hear
    double total = 0; for (const auto& ch : *result) for (float v : ch) total += (double) v * v;
    size_t end = n; double tail = 0;
    while (end > 64) { const double v = juce::square ((double) (*result)[0][end - 1]) + juce::square ((double) (*result)[1][end - 1]); if (tail + v > total * 1.0e-7) break; tail += v; --end; }
    const size_t fade = std::min<size_t> (end / 10, 4800);
    const float norm = 1.0f / (float) std::sqrt (std::max (1.0e-20, total * 0.5));
    for (auto& ch : *result)
    {
        ch.resize (end); ch.shrink_to_fit();
        for (size_t i = 0; i < end; ++i) ch[i] *= norm * (i + fade > end ? (float) (end - i) / (float) fade : 1.0f);
    }
    if (made.size() > 40) made.clear();
    made[key] = result;
    return result;
}
} // namespace again
