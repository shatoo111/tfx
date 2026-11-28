#pragma once

#include "effects/IEffect.h"
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace te::foliagePixels {
struct Sprite { PixelArt art; std::span<const Tint> palette; };

// Shared bark colours tie the autumn bough to the two corner branches.
inline constexpr std::array bark{
    Tint{'K', 0x39283a}, Tint{'b', 0x604139}, Tint{'m', 0x85564b}, Tint{'h', 0xb68060}
};
inline constexpr std::array mapleColors{
    Tint{'d', 0x843337}, Tint{'v', 0xa94038}, Tint{'b', 0xdc5543}, Tint{'l', 0xf46e51}, Tint{'h', 0xff9d65}
};
inline constexpr std::array planeColors{
    Tint{'d', 0x903d2d}, Tint{'v', 0xbd502a}, Tint{'b', 0xef762b}, Tint{'l', 0xff9638}, Tint{'h', 0xffc061}
};
inline constexpr std::array birchColors{
    Tint{'d', 0x9b5d2e}, Tint{'v', 0xc48530}, Tint{'b', 0xe9ac39}, Tint{'l', 0xffc64f}, Tint{'h', 0xffe489}
};
inline constexpr std::array beechColors{
    Tint{'d', 0x94472d}, Tint{'v', 0xb76332}, Tint{'b', 0xe8883e}, Tint{'l', 0xf9ac58}, Tint{'h', 0xffcc7f}
};
// The bark matrices retain the original profiles and twig endpoints in local artwork space.

inline constexpr PixelArt bough{28, 65,
    "..........................Kb"
    "..........................Kb"
    ".........................KbK"
    ".........................Kb."
    ".........................bK."
    "........................KhK."
    "........................KhK."
    "........................bh.."
    "........................hh.."
    "........................hh.."
    "........................hh.."
    ".......................Khm.."
    "...............b.......bhm.."
    "................b.....bbhm.."
    "...........bbbbbb...bb.Khm.."
    ".........bbbb.bbbbbbb..Kh..."
    "........b..b...........Kh..."
    "...........b..........KKm..."
    "..........b...........Kb...."
    "......................Km...."
    ".....................Kbb...."
    "....................KKK....."
    "....................KK......"
    "...................KKK......"
    "...................Kb......."
    "..................KKKb......"
    "..................KKKbb....."
    ".........b........KK..b..b.."
    "......b..b........KK..bbbb.."
    "......bbbb........KK...b...."
    ".........bb.......KK...b...."
    "...........b......KK...b...."
    "............b....bbb...bb..."
    ".............bbbbbKb....b..."
    "............b.....Kb....bb.."
    "...........b.....KbK.....bb."
    "..........b......Kb.......b."
    ".................Kh........."
    "................Kbb........."
    "................Kb.........."
    "...bbbb........KKb.........."
    ".......bb......KKK.........."
    ".........b.....KK..........."
    "........bbbbbbbKK..........."
    ".......bb.....KK............"
    "..............KK............"
    ".............KK............."
    ".............KK............."
    ".............KK............."
    ".............KK.b..........."
    ".............Kbb............"
    "............KKbb............"
    "............KK..b..........."
    ".......bbbbbK...bb.........."
    ".....bb....KK...bb.........."
    "...........K.....b.........."
    "..........KK.....b.........."
    "..........K......b.........."
    "..........b......bb........."
    ".........Kb................."
    "..........b................."
    "..........b................."
    "............................"
    "............................"
    "............................"};

inline constexpr PixelArt leftBranch{60, 43,
    "KK.........................................................."
    "KKK........................................................."
    "..KbK......................................................."
    "...Kbb......................bb.............................."
    ".....bhb..................bb.bb............................."
    "......Khhmb.............bbbmbb.............................."
    "........Kmhbbbbbbbbbbbbbbbbb................................"
    "...........Kbhm....bb......................................."
    ".............Kbh.....bb....................................."
    "...............Kbm....bb...................................."
    "................KKb.....bbb............bb..................."
    "..................KK..................bb...................."
    "...................Kb................bb....................."
    "....................bKK..............b......................"
    "....................bKKK.............b............bb........"
    "....................bb.KKK..........bb......bbbbbbb........."
    "....................bb..KKKbbbbbbbbbbbbbbbbbbbbbbb.........."
    "....................bb....KKKKK...bbbbbbbbb.....bb.........."
    "....................b.......KKbbb.........bb......bbbb......"
    "....................b..........Kbb.........bb..............."
    "....................b............Kbb........b..............."
    "...................bb.............bmb......................."
    "...................bb.............bbKKK..............bbbbb.."
    "...................b...............b.KKK...........bbb......"
    "..................bb...............b...KKK......bbbb.b......"
    "..................b................b....KKK.bbbbb....b......"
    ".................bbbb..............b......KKb.........b....."
    "..............bbbbb.bb.............b.......KKK.............."
    "..............b.bb....b......bbbbbbb.........KKK............"
    "................bb.....b.........bb...........bKK..........."
    "................bb.....b.........bb...........b..KKbbbb....."
    "................bb...............b............b...bK........"
    ".................b..............bbbb..........b.....K......."
    ".................b..............bb..bb........b......K......"
    "................................b.....b......b.............."
    "................................b......b...................."
    "...............................bb..........................."
    "............................................................"
    "............................................................"
    "............................................................"
    "............................................................"
    "............................................................"
    "............................................................"};

inline constexpr PixelArt rightBranch{60, 43,
    "KK.........................................................."
    ".KKK........................................................"
    "..KbbK...............bbbbbbbbb.............................."
    "....KhhK..........bbbbbbbbbbb..............................."
    "......bhhm.......bb.bb......................................"
    ".........mhmb...bb....bbbbb................................."
    "...........Kbhmbb..........................................."
    ".............bbbb.......................b..................."
    "..............bbbb......................b.........b........."
    ".................KK.....................b.......bbb........."
    "..................KK....................bbbbbbbbb..........."
    "...................KKK.................bbbbbbbb............."
    ".....................KKK..............bb.....b.............."
    ".......................KKbK..........bb.......bbb..........."
    ".........................bKKbb.......b......................"
    ".........................b..Kbbb.....b......................"
    ".........................b....Kbb....b......................"
    ".........................bb.....KKb.bb......................"
    ".........................bb.......KKb......................."
    "..........................bb.......KKK......................"
    ".........................bbbb........KKK...................."
    ".......................bb..bbb.........KKK............b....."
    "....................bbb.....bb...........KKK.........b......"
    ".............................bb............bKK......b......."
    ".............................bb.............bbK....b........"
    ".............................bb..............bbK...b........"
    ".............................bb................bbKb........."
    ".............................bb..................bb........."
    ".............................bb..................bbbbbbbb..."
    ".............................bb..bbb............b..b........"
    ".............................bbbbbbbbb.........b...bb......."
    ".............................bb................b....bbb....."
    "..............................b............................."
    "..............................bb............................"
    "...............................bb..........................."
    "...............................bbb.........................."
    "..............................b..bb........................."
    ".............................bb...bb........................"
    "............................bb.............................."
    "............................................................"
    "............................................................"
    "............................................................"
    "............................................................"};

inline constexpr PixelArt maple{11, 14,
    "..........."
    ".....d....."
    ".....dddd.."
    "...d.dbd..."
    "...ddvbd..."
    "...dlvbvd.."
    ".dddhvvbd.."
    ".dhhvdbbbd."
    "..dlhvbvbd."
    ".dvvvdvbd.."
    "..dddvdd..."
    ".....d....."
    ".....d....."
    "..........."};

inline constexpr PixelArt plane{11, 14,
    "..........."
    ".....d....."
    "....dvd...."
    "...ddvbd..."
    "..dhvvbbd.."
    "..dvldbvd.."
    ".dlhvdvbbdd"
    ".dvvvdbbvd."
    "dhlvvdvvd.."
    "..hhhdbd..."
    "..dddvd...."
    ".....d....."
    ".....d....."
    "..........."};

inline constexpr PixelArt birch{11, 14,
    "..........."
    ".....d....."
    "....dvd...."
    "...dhvbd..."
    "..dhhdbd..."
    "..dlvvvbd.."
    "..dvhdbbd.."
    ".dhvvvvvbd."
    ".dlvvdbvbd."
    "..dhvvvbd.."
    "..ddbdbd..."
    "....ddd...."
    ".....d....."
    "..........."};

inline constexpr PixelArt beech{11, 14,
    "..........."
    "......d...."
    ".....dvd..."
    "...ddbvd..."
    "..dhhvvd..."
    "..dlvdvbd.."
    ".dlhhvbvd.."
    "..dvvdvbd.."
    "..dlhvbv..."
    "...vvdvd..."
    "...dddd...."
    ".....d....."
    ".....d....."
    "..........."};

inline constexpr PixelArt bloom{11, 11,
    ".....mm...."
    "....mplm..."
    "..mmplllm.."
    ".mplmlml.m."
    ".mllmdgmlpm"
    "..mmdgdmllm"
    "...mgdmllm."
    "..mplmmpm.."
    "..mllmllm.."
    "...mmmlm..."
    "......m...."};

inline constexpr PixelArt rose{11, 11,
    ".....mm...."
    "....mlpm..."
    "..mmlll...."
    ".mlpmm..mm."
    ".mllmdgmlpm"
    "..mmdgdmllm"
    "...mgdmllm."
    "..mlmmlmm.."
    ".mllmllpm.."
    "..mm.mlm..."
    "......m...."};

inline constexpr PixelArt bud{7, 9,
    "....m.."
    "...mld."
    ".dmlld."
    ".dmlmd."
    ".dmlmd."
    ".ddmdd."
    "..ddd.."
    "...d..."
    "......."};

inline const Sprite* spriteFor(Artwork art) {
    static constexpr Sprite sprites[] = {
        {bough, bark}, {maple, mapleColors}, {plane, planeColors}, {birch, birchColors}, {beech, beechColors},
        {leftBranch, bark}, {rightBranch, bark}, {bloom, {}}, {rose, {}}, {bud, {}} // Blossoms take the chosen colour.
    };
    switch (art) {
    case Artwork::Bough: return &sprites[0];
    case Artwork::Maple: return &sprites[1];
    case Artwork::Plane: return &sprites[2];
    case Artwork::Birch: return &sprites[3];
    case Artwork::Beech: return &sprites[4];
    case Artwork::SakuraLeft: return &sprites[5];
    case Artwork::SakuraRight: return &sprites[6];
    case Artwork::CherryBloom: return &sprites[7];
    case Artwork::CherryRose: return &sprites[8];
    case Artwork::CherryBud: return &sprites[9];
    default: return nullptr;
    }
}
} // namespace te::foliagePixels

namespace te {
// A petal turned and tilted on its own pixel grid: the picture stays the same while it falls.
struct PetalStamp {
    struct Run { std::int8_t x, y, length, tone; }; // 0 edge, 1 body, 2 glint, 3 near light, 4 far light
    std::vector<Run> runs;
};
inline const PetalStamp& petalStamp(int size, int turn, int tilt) {
    constexpr int sizes = 3, turns = 16, tilts = 3;
    static const auto stamps = [] {
        constexpr std::array<Vec2, 14> outline{{
            {0,-.5F},{.3F,-1},{.62F,-.9F},{.78F,-.5F},{.72F,-.05F},
            {.5F,.38F},{.24F,.8F},{0,1},{-.24F,.8F},{-.5F,.38F},
            {-.72F,-.05F},{-.78F,-.5F},{-.62F,-.9F},{-.3F,-1}
        }};
        constexpr int reach = 7, span = 2 * reach;
        std::vector<PetalStamp> made(std::size_t(sizes * turns * tilts));
        for (int s = 0; s < sizes; ++s) for (int t = 0; t < turns; ++t) for (int w = 0; w < tilts; ++w) {
            const float radius = 2.35F + .45F * float(s), across = radius * (w == 0 ? .7F : w == 1 ? .88F : 1.05F);
            const float angle = float(t) * 6.2831853F / float(turns), c = std::cos(angle), n = std::sin(angle);
            std::array<std::array<int, span>, span> cell;
            for (auto& row : cell) row.fill(-1);
            for (int y = 0; y < span; ++y) for (int x = 0; x < span; ++x) {
                const float px = float(x - reach) + .5F, py = float(y - reach) + .5F;
                const Vec2 local{(px * c + py * n) / across, (py * c - px * n) / radius};
                bool inside = false;
                for (std::size_t i = 0, j = outline.size() - 1; i < outline.size(); j = i++)
                    if ((outline[i].y > local.y) != (outline[j].y > local.y)
                        && local.x < (outline[j].x - outline[i].x) * (local.y - outline[i].y) / (outline[j].y - outline[i].y) + outline[i].x)
                        inside = !inside;
                // Light falls from the upper left whatever way the petal turns.
                if (inside) cell[std::size_t(y)][std::size_t(x)] = px + py < -.68F * radius ? 2 : px + py > .7F * radius ? 0 : 1;
            }
            const auto filled = [&](int x, int y, int limit) {
                return x >= 0 && y >= 0 && x < span && y < span && cell[std::size_t(y)][std::size_t(x)] >= 0 && cell[std::size_t(y)][std::size_t(x)] <= limit;
            };
            for (int ring = 3; ring <= 4; ++ring) {
                auto next = cell;
                for (int y = 0; y < span; ++y) for (int x = 0; x < span; ++x)
                    if (cell[std::size_t(y)][std::size_t(x)] < 0
                        && (filled(x - 1, y, ring - 1) || filled(x + 1, y, ring - 1) || filled(x, y - 1, ring - 1) || filled(x, y + 1, ring - 1)))
                        next[std::size_t(y)][std::size_t(x)] = ring;
                cell = next;
            }
            auto& stamp = made[std::size_t((s * turns + t) * tilts + w)];
            for (int y = 0; y < span; ++y) for (int x = 0; x < span;) {
                const int tone = cell[std::size_t(y)][std::size_t(x)];
                int end = x + 1;
                while (end < span && cell[std::size_t(y)][std::size_t(end)] == tone) ++end;
                if (tone >= 0) stamp.runs.push_back({std::int8_t(x - reach), std::int8_t(y - reach), std::int8_t(end - x), std::int8_t(tone)});
                x = end;
            }
        }
        return made;
    }();
    return stamps[std::size_t((std::clamp(size, 0, sizes - 1) * turns + ((turn % turns) + turns) % turns) * tilts + std::clamp(tilt, 0, tilts - 1))];
}
inline void drawSakuraPetal(PixelCanvas& canvas, const PetalVisual& petal, const SakuraPalette& palette) {
    const float alpha = pixelOpacity(petal.opacity);
    if (alpha <= 0 || petal.radius <= 0 || !std::isfinite(petal.angle)) return;
    constexpr float turns = 16.F / 6.2831853F;
    const auto& stamp = petalStamp(petal.radius < 4.3F ? 0 : petal.radius < 5.2F ? 1 : 2,
                                   int(std::lround(std::fmod(petal.angle, 6.2831853F) * turns)),
                                   petal.flutter < .7F ? 0 : petal.flutter < .87F ? 1 : 2);
    const auto shade = std::size_t(std::clamp(int(petal.shade * float(palette.petal.size())), 0, int(palette.petal.size()) - 1));
    const float inner = pixelOpacity(.34F * petal.glow * alpha, 48.F), outer = pixelOpacity(.15F * petal.glow * alpha, 48.F);
    constexpr float cell = PixelCanvas::pixel;
    const float left = std::round(petal.position.x), top = std::round(petal.position.y);
    for (const auto& run : stamp.runs) {
        const float strength = run.tone == 3 ? inner : run.tone == 4 ? outer : alpha;
        if (strength <= 0) continue;
        const std::uint32_t rgb = run.tone >= 3 ? palette.glow : run.tone == 2 ? palette.glint : run.tone == 0 ? palette.edge : palette.petal[shade];
        canvas.rect(left + float(run.x) * cell, top + float(run.y) * cell, float(run.length) * cell, cell, rgb, strength);
    }
}
// Two steps of light around a blossom, on the same grid as the petals.
inline void drawSakuraHalo(PixelCanvas& canvas, const HaloVisual& halo, const SakuraPalette& palette) {
    if (halo.radius <= 0 || halo.opacity <= 0) return;
    constexpr float cell = PixelCanvas::pixel;
    const float left = std::round(halo.center.x), top = std::round(halo.center.y);
    for (const auto& [extra, strength] : {std::pair{5.5F, .13F}, std::pair{2.5F, .2F}}) {
        const int reach = std::max(1, int(std::lround((halo.radius + extra) / cell)));
        const float alpha = pixelOpacity(strength * halo.opacity, 48.F);
        for (int y = -reach; y < reach; ++y) {
            const float dy = float(y) + .5F;
            const int half = int(std::lround(std::sqrt(std::max(0.F, float(reach * reach) - dy * dy))));
            if (half > 0) canvas.rect(left - float(half) * cell, top + float(y) * cell, float(2 * half) * cell, cell, palette.glow, alpha);
        }
    }
}
} // namespace te
