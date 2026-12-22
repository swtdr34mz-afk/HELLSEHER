#include "fxtest.h"
enum { RECOVER, TAME, BRIGHTEN, BIAS, SPEED, RANGE, MIX, LEVEL };
static Take tones(double peakDb, double sec) { Take t; std::mt19937 g(2); std::uniform_real_distribution<float> u(-1, 1); double a = 0, b = 0, c = 0; for (int i = 0; i < (int)(48000 * sec); i++) { const double w = u(g); a = 0.997 * a + 0.029 * w; b = 0.985 * b + 0.03 * w; c = 0.95 * c + 0.05 * w; t.L.push_back((float)(0.12 * (a + b + c + 0.05 * w) + std::pow(10, peakDb / 20) * std::sin(6.283185307 * 1000 * i / 48000.0))); } t.R = t.L; return t; }
void pluginTests()
{
    auto v = values(); v[RECOVER] = v[TAME] = 0; auto in = drums(48000, 2); auto e = fxMakeEngine(); e->prepare(48000, 256); auto o = run(v, in, 48000, 256, e.get()); double d = 0; for (size_t i = 6000; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i - (size_t)e->latency()])); std::printf("  all at zero: differs by %.6f\n", d); CHECK(d < 1e-3, "not transparent");
    /* a tone that sticks out: its band goes down against the others; the loudness stays */
    v = values(); v[TAME] = 1; v[RECOVER] = 0; auto t = tones(-6, 6); auto k = fxMakeEngine(); k->prepare(48000, 256); o = run(v, t, 48000, 256, k.get()); float lo = 99, hi = -99; for (int b = 0; b < 40; b++) { lo = std::min(lo, k->m[(size_t)b].load()); hi = std::max(hi, k->m[(size_t)b].load()); }
    const double l = rms(o.L, 144000) - rms(t.L, 144000); std::printf("  TAME: the tone %.1f dB against the rest, loudness %+.1f dB\n", (double)(lo - hi), l); CHECK(lo - hi < -4 && std::fabs(l) < 1.5, "TAME");
    v[TAME] = 0; v[RECOVER] = 1; { fx::Biquad n[2]; for (auto &b : n) b.peak(900, 1.2, -14, 48000); Take h = tones(-90, 6); for (size_t i = 0; i < h.L.size(); i++) h.L[i] = h.R[i] = n[1](n[0](h.L[i])); auto q = fxMakeEngine(); q->prepare(48000, 256); run(v, h, 48000, 256, q.get()); const float in = q->m[21], out = q->m[10]; std::printf("  RECOVER: a hole at 900 Hz %+.1f dB against 200 Hz\n", (double)(in - out)); CHECK(in - out > 2.5f, "RECOVER"); }
    CHECK(rms(run(v, sine(48000, 3, 1000, -100), 48000).L, 48000) < -98, "lifts silence");
}
