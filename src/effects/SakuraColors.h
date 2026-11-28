#pragma once
#include "effects/PixelCanvas.h"
#include <array>

// Colours of the sakura: ready shades and any colour of the RGB palette. One base colour gives
// the whole ramp, from the dark edge of a blossom to the glint of a petal.
namespace te {
inline constexpr std::array<std::uint32_t, 10> sakuraPresets{
    0xf48ab0, // pink
    0xc598e6, // lilac
    0x9d6bf2, // violet
    0x6f86ff, // blue
    0x74c8ff, // sky
    0x6fe3b4, // mint
    0xb2e85c, // lime
    0xffcf5a, // gold
    0xff8f7a, // coral
    0xf1ecf7, // white
};
inline constexpr int sakuraCustomIndex = int(sakuraPresets.size());
inline constexpr std::uint32_t sakuraDefaultCustom = 0xb07cff;

struct SakuraPalette {
    std::array<std::uint32_t, 4> petal{};
    std::uint32_t glint = 0, edge = 0, glow = 0;
    std::array<Tint, 5> blossom{}, rose{};
};
namespace sakuraColors {
struct Hsl { float h, s, l; };
inline Hsl toHsl(std::uint32_t rgb) {
    const float r = float((rgb >> 16) & 255U) / 255.F, g = float((rgb >> 8) & 255U) / 255.F, b = float(rgb & 255U) / 255.F;
    const float high = std::max({r, g, b}), low = std::min({r, g, b}), span = high - low, l = (high + low) / 2;
    if (span <= 0) return {0, 0, l};
    const float s = span / (1 - std::abs(2 * l - 1));
    const float h = high == r ? std::fmod((g - b) / span + 6.F, 6.F) : high == g ? (b - r) / span + 2 : (r - g) / span + 4;
    return {h, std::min(s, 1.F), l};
}
inline std::uint32_t toRgb(Hsl c) {
    const float chroma = (1 - std::abs(2 * c.l - 1)) * c.s, x = chroma * (1 - std::abs(std::fmod(c.h, 2.F) - 1)), m = c.l - chroma / 2;
    const int sector = std::clamp(int(c.h), 0, 5);
    const float r = sector == 0 || sector == 5 ? chroma : sector == 1 || sector == 4 ? x : 0;
    const float g = sector == 1 || sector == 2 ? chroma : sector == 0 || sector == 3 ? x : 0;
    const float b = sector == 3 || sector == 4 ? chroma : sector == 2 || sector == 5 ? x : 0;
    const auto channel = [m](float v) { return std::uint32_t(std::clamp(std::lround((v + m) * 255.F), 0L, 255L)); };
    return channel(r) << 16 | channel(g) << 8 | channel(b);
}
}
inline SakuraPalette sakuraPalette(std::uint32_t rgb) {
    using namespace sakuraColors;
    auto base = toHsl(rgb & 0xffffffU);
    // Near-black and near-white bases keep room for their own shades.
    base.l = std::clamp(base.l, .2F, .9F);
    const auto shade = [&](float lightness, float saturation = 1.F) {
        return toRgb({base.h, base.s * saturation, std::clamp(base.l + lightness, .06F, .97F)});
    };
    SakuraPalette p;
    p.petal = {shade(-.07F, .92F), shade(-.03F), shade(.01F), shade(.05F)};
    p.glint = shade(.13F);
    p.edge = shade(-.17F, .72F);
    p.glow = toRgb({base.h, base.s, std::clamp(base.l, .58F, .84F)});
    p.blossom = {Tint{'d', shade(-.3F, .62F)}, Tint{'m', shade(-.15F, .72F)}, Tint{'l', shade(-.02F, .9F)}, Tint{'p', shade(.13F)}, Tint{'g', 0xffe396}};
    p.rose = {Tint{'d', shade(-.34F, .64F)}, Tint{'m', shade(-.2F, .72F)}, Tint{'l', shade(-.08F, .9F)}, Tint{'p', shade(.06F)}, Tint{'g', 0xffd492}};
    return p;
}
}
