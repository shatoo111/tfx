#pragma once
#include "effects/PixelCanvas.h"

namespace te::meimeiArt {
// MeiMei, the snow leopard from the TikTok meme, standing on its hind legs. Drawn like the other
// pets and about as small as the cat: a round pale head with a few rosettes and big shiny eyes,
// a little body, and front paws as separate parts so it can sway, raise a paw to its cheek and
// sing with its head thrown back.
inline constexpr Tint coat[] = {{'K', 0x2f2b31}, {'f', 0xf1eee8}, {'g', 0xd3cec6}, {'G', 0xaba69e}, {'w', 0xfdfcf9},
                                {'s', 0x4a454d}, {'E', 0x231f24}, {'h', 0xffffff}, {'n', 0xe07f8c}, {'p', 0xf3b3bb},
                                {'c', 0xe0707e}, {'P', 0x4a454d}};
inline constexpr PixelArt head{13, 9,
    ".KK.......KK."
    "KsfKKKKKKKfsK"
    "KfffsfffsfffK"
    "KffhEfffhEffK"
    "KffEEfffEEffK"
    "KpffwwnwwffpK"
    "KgsfwwwwwfsgK"
    "KGgfwwwwwfgGK"
    ".KGgggwgggGK."};
// Eyes shut, for blinking.
inline constexpr PixelArt headBlink{13, 9,
    ".KK.......KK."
    "KsfKKKKKKKfsK"
    "KfffsfffsfffK"
    "KfffffffffffK"
    "KffKKfffKKffK"
    "KpffwwnwwffpK"
    "KgsfwwwwwfsgK"
    "KGgfwwwwwfgGK"
    ".KGgggwgggGK."};
// Eyes shut and mouth open: singing with the head thrown back.
inline constexpr PixelArt headSing{13, 9,
    ".KK.......KK."
    "KsfKKKKKKKfsK"
    "KfffsfffsfffK"
    "KfffffffffffK"
    "KffKKfffKKffK"
    "KpffwwnwwffpK"
    "KgsfwwKwwfsgK"
    "KGgfwwcwwfgGK"
    ".KGgggwgggGK."};
inline constexpr PixelArt chest{9, 5,
    "KgwwwwwgK"
    "KswwwwwsK"
    "KgwwwwwgK"
    "KsgwwwgsK"
    "KGgwwwgGK"};
inline constexpr PixelArt legs{11, 3,
    "KgsgwKwgsgK"
    ".KgsK.KsgK."
    ".KKKK.KKKK."};
// One foot lifted. The other step is the same art flipped.
inline constexpr PixelArt legsStep{11, 3,
    "KgsgwKwgsgK"
    ".KgsK.KKKK."
    ".KKKK......"};
// Both front paws held together under the chin, pads out, as in the meme.
inline constexpr PixelArt pawsTogether{9, 2,
    ".GwPGPwG."
    "..GG.GG.."};
// One front paw at the chest.
inline constexpr PixelArt paw{3, 2,
    "GwG"
    ".G."};
// A front leg raised to the cheek, pads out.
inline constexpr PixelArt armUp{3, 6,
    ".G."
    "GPG"
    "KfK"
    "KgK"
    "KfK"
    ".K."};
// A thick tail with dark rings curling up beside the hips; two sway frames.
inline constexpr PixelArt tail{4, 9,
    ".KK."
    "KssK"
    "KffK"
    ".KfK"
    ".KsK"
    ".KfK"
    "KfK."
    "KfK."
    ".K.."};
inline constexpr PixelArt tailSway{4, 9,
    "KK.."
    "KsK."
    "KfK."
    ".KfK"
    ".KsK"
    ".KfK"
    "KfK."
    "KfK."
    ".K.."};
inline constexpr PixelArt note{5, 6,
    "..nnn"
    "..n.n"
    "..n.."
    "nnn.."
    "nnn.."
    ".n..."};
inline constexpr Tint noteInk[] = {{'n', 0xb8ff5a}};
inline constexpr Tint noteShadow[] = {{'n', 0x22301a}};
inline constexpr PixelArt sparkle{5, 5,
    "..y.."
    "..y.."
    "yyWyy"
    "..y.."
    "..y.."};
inline constexpr Tint sparkleInk[] = {{'y', 0xffd94f}, {'W', 0xffffff}};

static_assert(head.rows.size() == head.width * head.height);
static_assert(headBlink.rows.size() == headBlink.width * headBlink.height);
static_assert(headSing.rows.size() == headSing.width * headSing.height);
static_assert(chest.rows.size() == chest.width * chest.height);
static_assert(legs.rows.size() == legs.width * legs.height);
static_assert(legsStep.rows.size() == legsStep.width * legsStep.height);
static_assert(pawsTogether.rows.size() == pawsTogether.width * pawsTogether.height);
static_assert(paw.rows.size() == paw.width * paw.height);
static_assert(armUp.rows.size() == armUp.width * armUp.height);
static_assert(tail.rows.size() == tail.width * tail.height);
static_assert(tailSway.rows.size() == tailSway.width * tailSway.height);
static_assert(note.rows.size() == note.width * note.height);
static_assert(sparkle.rows.size() == sparkle.width * sparkle.height);
}
