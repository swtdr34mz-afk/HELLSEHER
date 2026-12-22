/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HELLSEHER) */
/* HELLSEHER: an equalizer that listens. Forty bands are compared with their neighbourhood: what sinks below it is
 * lifted (RECOVER), what sticks out is taken back (TAME), a little and all the time. */
#include "FxStft.h"
using namespace fx;

enum { RECOVER, TAME, BRIGHTEN, BIAS, SPEED, RANGE, MIX, LEVEL };
const Spec &fxSpec()
{
    static const Spec s{
        "HELLSEHER", "HELLSEHER", "hellseher", "LIVE EQ", 0xff2fe0ffu, 5, Lay::L3,
        {{"recover", "Recover", 0, 1, 0.35f}, {"tame", "Tame", 0, 1, 0.35f},
         {"brighten", "Brighten", -1, 1, 0}, {"bias", "Bias", -1, 1, 0},
         {"speed", "Speed", 0, 1, 0.5f}, {"range", "Range", 1, 15, 6, Unit::Db},
         {"mix", "Mix", 0, 1, 1}, {"level", "Level", -12, 12, 0, Unit::Db}},
        -1, "", {RECOVER, TAME, SPEED, MIX}, {RECOVER, TAME, BRIGHTEN, BIAS, SPEED, RANGE, MIX, LEVEL},
        {{"INIT", {}},
         {"CLEAR GLASS", {{RECOVER, 0.5f}, {TAME, 0.3f}, {BRIGHTEN, 0.15f}, {SPEED, 0.45f}}},
         {"CALM THE MIX", {{RECOVER, 0.15f}, {TAME, 0.6f}, {SPEED, 0.6f}, {RANGE, 5}}},
         {"SECOND SIGHT", {{RECOVER, 0.9f}, {TAME, 0.8f}, {SPEED, 0.8f}, {RANGE, 12}, {MIX, 0.7f}}}}};
    return s;
}
namespace
{
constexpr int B = 40;
struct Seer : Engine {
    double sr = 48000; Stft st; Delay dry[2]; Smooth sMix, sLev;
    float lvl[B] = {}, g[B] = {}, match = 0; std::vector<float> pos; int lo[B] = {}, hi[B] = {}; float moves = 0;
    int latency() const override { return st.latency(); }
    void prepare(double r, int) override
    {
        sr = r; st.prepare(sr); for (auto &d : dry) d.prepare(st.latency()); sMix.prepare(sr); sLev.prepare(sr);
        const double f0 = 35, f1 = 17000, k = std::log(f1 / f0);
        for (int b = 0; b < B; b++) { lo[b] = std::max(1, (int)(f0 * std::exp(k * (b - 0.5) / (B - 1)) / sr * st.n)); hi[b] = std::max(lo[b], (int)(f0 * std::exp(k * (b + 0.5) / (B - 1)) / sr * st.n)); }
        pos.resize(st.power.size()); for (size_t i = 0; i < pos.size(); i++) pos[i] = clamp((float)(std::log(std::max(1.0, (double)i / st.n * sr) / f0) / k * (B - 1)), 0, B - 1.001f);
        reset();
    }
    void reset() override { st.reset(); for (auto &d : dry) d.reset(); std::fill(lvl, lvl + B, -100.0f); std::fill(g, g + B, 0.0f); match = 0; moves = 0; sMix.first = sLev.first = true; }
    void think(const float *p)
    {
        const float hopMs = 1000.0f * (float)st.hop / (float)sr;
        const float ms = 700 * std::pow(0.045f, p[SPEED]), kUp = 1 - std::exp(-hopMs / (ms * 0.5f)), kDn = 1 - std::exp(-hopMs / ms);
        float all = 0, wide[B], in = 0, out = 0;
        for (int b = 0; b < B; b++) {
            float s = 0; for (int i = lo[b]; i <= hi[b]; i++) s += st.power[(size_t)i];
            const float dB = 10 * std::log10(s + 1e-10f); lvl[b] += (dB > lvl[b] ? kUp : kDn) * (dB - lvl[b]); all = std::max(all, s);
        }
        /* the neighbourhood: about an octave and a half to each side, the nearest bands weigh most */
        for (int b = 0; b < B; b++) { float s = 0, w = 0; for (int j = std::max(0, b - 7); j <= std::min(B - 1, b + 7); j++) { const float q = 1 - std::fabs((float)(j - b)) / 8; s += q * lvl[j]; w += q; } wide[b] = s / w; }
        float moved = 0; const float kg = 1 - std::exp(-hopMs / (30 + 0.25f * ms));
        const bool sound = 10 * std::log10(all + 1e-12f) > -75;
        for (int b = 0; b < B; b++) {
            const float t = (float)b / (B - 1) * 2 - 1, d = lvl[b] - wide[b] - 1.5f * p[BIAS];
            float want = d > 0 ? -d * 1.6f * p[TAME] : -d * 1.0f * p[RECOVER] * clamp((lvl[b] + 84) / 18, 0, 1);
            want = p[RANGE] * std::tanh(want / p[RANGE]) + 4 * p[BRIGHTEN] * t;
            if (!sound) want = g[b];
            const float step = kg * (want - g[b]); g[b] += step; moved += std::fabs(step) > 0.02f ? 1.0f : 0.0f;
            const float pw = std::pow(10.0f, lvl[b] / 10); in += pw; out += pw * std::pow(10.0f, g[b] / 10);
        }
        /* the same loudness as before, followed slowly (over seconds, never with the beat) */
        if (sound) { const float m1 = clamp(-10 * std::log10((out + 1e-9f) / (in + 1e-9f)), -8, 8); match += (1 - std::exp(-hopMs / 2500)) * (m1 - match); }
        moves += 0.05f * (moved * 1000 / hopMs - moves);
        for (size_t i = 0; i < st.gain.size(); i++) { const int b = (int)pos[i]; const float f = pos[i] - (float)b; st.gain[i] = db2lin(g[b] + f * (g[b + 1] - g[b]) + match); }
        for (int b = 0; b < B; b++) { m[(size_t)b] = g[b] + match; m[(size_t)(b + B)] = clamp((lvl[b] + 4.5f * ((float)b / (B - 1) * 9 - 4.5f) * 0.6f + 78) / 74, 0, 1); }
        m[80] = moves;
    }
    void process(float *L, float *R, int n, const float *p, const Host &) override
    {
        for (int i = 0; i < n; i++) {
            const float dl = dry[0](L[i]), dr = dry[1](R[i]); float l = L[i], r = R[i];
            st(l, r, [&] { think(p); });
            const float w = sMix(p[MIX]), o = db2lin(sLev(p[LEVEL]));
            L[i] = dl + w * (l * o - dl); R[i] = dr + w * (r * o - dr);
        }
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Seer>(); }
