/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HELLSEHER) */
/* A crystal ball: fog that stirs with the sound, in it the spectrum and the line of what the equalizer does right now. */
#include "FxCanvas.h"
using juce::Colour;

namespace
{
struct Pic : FxDisplay {
    float g[40] = {}, l[40] = {}, moves = 0, shown = -1, stir = 0, t = 0; int still = 0;
    bool advance(const fx::View &v) override
    {
        float s = 0, e = 0;
        for (int i = 0; i < 40; i++) { g[i] += (v.meter(i) - g[i]) * 0.3f; const float w = v.meter(i + 40); l[i] += (w - l[i]) * (w > l[i] ? 0.55f : 0.16f); s += g[i] * (float)(i + 1) * 0.2f + l[i] * 9; e += l[i]; }
        moves += (v.meter(80) - moves) * 0.08f; stir += (juce::jmin(1.0f, e / 14) - stir) * 0.1f; t += v.dt * stir;
        still = std::abs(s - shown) < 0.02f && stir < 0.02f ? still + 1 : 0; shown = s; return still < 3;
    }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        layer([](fx::Canvas &c) { juce::ColourGradient b(c.a.withMultipliedBrightness(0.30f), 50, 58, Colour(0xff020507), 50, 112, true); b.addColour(0.5, c.a.withMultipliedBrightness(0.13f)); c.g.setGradientFill(b); c.g.fillAll(); }, 0);
        layer([this](fx::Canvas &c) {
            for (int i = 0; i < 16; i++) { const float p = (float)i * 2.4f, r = 14 + 6 * std::sin(p * 1.7f), o = 10 + 2.2f * (float)i, a = p + t * (0.5f - 0.02f * (float)i), x = 50 + o * std::cos(a), y = 46 + o * 0.8f * std::sin(a);
                c.g.setGradientFill({c.a.withAlpha(0.10f + 0.10f * stir), x, y, c.a.withAlpha(0.0f), x + r, y, true}); c.g.fillEllipse(x - r, y - r, 2 * r, 2 * r); }
        }, 0);
        const auto X = [](float i) { return 13 + 74 * i / 39; };
        layer([&](fx::Canvas &c) { for (int i = 0; i < 40; i++) { const float x = X((float)i), q = (x - 50) / 43, k = std::sqrt(std::sqrt(juce::jmax(0.0f, 1 - q * q))); c.rect(x - 0.55f, 84 - 40 * l[i] * k, 1.1f, 40 * l[i] * k, c.a.interpolatedWith(juce::Colours::white, 0.2f).withAlpha(0.6f)); } }, 0.45f);
        const auto Y = [this](int i) { return 58 - 2.6f * juce::jlimit(-9.0f, 9.0f, g[i]); };
        layer([&](fx::Canvas &c) { juce::Path p; p.startNewSubPath(X(0), Y(0)); for (int i = 1; i < 40; i++) { const float x0 = X((float)i - 1), x1 = X((float)i), m = (x0 + x1) / 2; p.cubicTo(m, Y(i - 1), m, Y(i), x1, Y(i)); } c.stroke(p, 1.3f, c.hi); }, 1.3f);
        layer([&](fx::Canvas &c) { for (int k = 0; k < 4; k++) { int b = 2 + k * 9; for (int i = b; i < b + 9 && i < 39; i++) if (std::abs(g[i]) > std::abs(g[b])) b = i; c.dot(X((float)b), Y(b), 1.8f, juce::Colours::white); } }, 1.0f);
        layer([this](fx::Canvas &c) { c.text(stir > 0.03f ? "LISTENING" : "SILENCE", 50, 26, 6.6f, c.hi, 0.5f); c.text(juce::String(juce::roundToInt(moves)) + " MOVES / SEC", 50, 93, 4.8f, c.hi.withAlpha(0.85f), 0.5f); }, 0.6f);
        layer([](fx::Canvas &c) { c.g.saveState(); c.g.addTransform(juce::AffineTransform::scale(1, 0.42f).rotated(-0.6f).translated(31, 19)); for (int i = 0; i < 6; i++) { const float r = 15 - 1.6f * (float)i; c.g.setGradientFill({juce::Colours::white.withAlpha(0.10f), 0, -r, juce::Colours::transparentWhite, 0, r, false}); c.g.fillEllipse(-r, -r, 2 * r, 2 * r); } c.g.restoreState(); }, 0);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
