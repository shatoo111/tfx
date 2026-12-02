#pragma once
#include "effects/PixelCanvas.h"

namespace te::meowlArt {
// Meowl, the internet's cat-owl: a round tabby cat face on a little owl. Drawn like the other
// pets (two points per art pixel, dark outline, flat colours, eyes of four pixels) and as small
// as the cat. The picker icon shares this pose.
inline constexpr Tint coat[] = {
    {'K', 0x362b29}, {'b', 0xa8927a}, {'t', 0x6b5543}, {'w', 0xf6efe2}, {'W', 0xffffff}, {'E', 0x231f24},
    {'p', 0xf0a0a8}, {'n', 0xe07f8c}, {'o', 0x9a7550}, {'O', 0x6e5038}, {'f', 0xc39f6e}, {'h', 0xe6cfa3},
    {'y', 0xe0a34a}};
inline constexpr PixelArt body{13, 15,
    "..K.......K.."
    ".KbK.....KbK."
    ".KpbKKKKKbpK."
    "KbbtbtbtbtbbK"
    "KbbbbbbbbbbbK"
    "KbWEbbbbbWEbK"
    "KbEEbbbbbEEbK"
    "KpbbwwnwwbbpK"
    ".KbbwwwwwbbK."
    "..KoOwwwOoK.."
    ".KoOfhfhfOoK."
    ".KOofOfOfoOK."
    ".KoOhfhfhOoK."
    "..KoOfffOoK.."
    "...KyK.KyK..."};
// The left wing in three poses; the right wing is the same art flipped.
// Each pose is placed by its bottom centre relative to the body's bottom centre, in points.
inline constexpr PixelArt wing{4, 5,
    ".KoO"
    "KoOf"
    "KOof"
    "KoOK"
    ".KK."};
inline constexpr PixelArt wingOut{7, 4,
    "..KKKoh"
    ".KoOoOo"
    "KoOfoOK"
    ".KfKfK."};
inline constexpr PixelArt wingUp{5, 6,
    "KK..."
    "KoK.."
    "KOoK."
    ".KoOK"
    ".KoOo"
    "..KKf"};
struct WingPose { const PixelArt& art; float dx, dy; };
inline constexpr WingPose wingPoses[] = {{wing, -12, -4}, {wingOut, -18, -10}, {wingUp, -15, -12}};
// The eyes shut, laid over rows 5–6 of the body.
inline constexpr PixelArt closedFace{13, 2,
    "KbbbbbbbbbbbK"
    "KbKKbbbbbKKbK"};
inline constexpr PixelArt feather{4, 4,
    "..of"
    ".ofO"
    "ofO."
    "O..."};
static_assert(body.rows.size() == body.width * body.height);
static_assert(wing.rows.size() == wing.width * wing.height);
static_assert(wingOut.rows.size() == wingOut.width * wingOut.height);
static_assert(wingUp.rows.size() == wingUp.width * wingUp.height);
static_assert(closedFace.rows.size() == closedFace.width * closedFace.height);
static_assert(feather.rows.size() == feather.width * feather.height);
}
