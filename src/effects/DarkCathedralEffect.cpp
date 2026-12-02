#include "effects/DarkCathedralEffect.h"
#include "effects/DarkCathedralArt.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string_view>

namespace te {
namespace {
constexpr float px = PixelCanvas::pixel;
constexpr float pi = std::numbers::pi_v<float>;
// The church in moonlight: the picture's four tones as greys, and the light on its edges.
constexpr std::array<std::uint32_t, 4> stone{0x0d0d10, 0x34343a, 0x66666e, 0xa9a9b1};
constexpr std::uint32_t moonlight = 0xeeeef4;
// The moon: a pale disc with grey seas and craters, its rim bright towards the top right.
constexpr std::uint32_t moonFace = 0xdedee4, moonRim = 0xf6f6fa, moonShade = 0xbdbdc5, sea = 0xb0b0b9,
    deepSea = 0x95959f, crater = 0x8b8b95, halo = 0xd2d2de;
// Small clouds lit by the moon, as on the reference: pale tops, grey bodies, darker bellies.
constexpr std::uint32_t cloudLit = 0xc4c4ce, cloudBody = 0x7a7a84, cloudShade = 0x55555e;
// Eyes.
constexpr std::uint32_t lid = 0x0a0a0d, lidLine = 0xb7b7c2, sclera = 0xe9e7e0, scleraShade = 0xb8b6af,
    iris = 0x56565f, pupil = 0x030304, shine = 0xffffff;
constexpr std::uint32_t ashColour = 0x8c8c96;

// Letters from TFXPixel, the brand's pixel font, on its 8×8 grid: one byte per row, the high bit on
// the left. Only those the phrases need.
struct Glyph { char key; std::array<std::uint8_t, 8> rows; };
constexpr Glyph glyphs[] = {
    {'I', {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00}}, {'s', {0x00, 0x00, 0x7C, 0xC0, 0x7C, 0x06, 0xFC, 0x00}},
    {'e', {0x00, 0x00, 0x7C, 0xC6, 0xFE, 0xC0, 0x7C, 0x00}}, {'y', {0x00, 0x00, 0xC6, 0xC6, 0xC6, 0x7E, 0x06, 0x7C}},
    {'o', {0x00, 0x00, 0x7C, 0xC6, 0xC6, 0xC6, 0x7C, 0x00}}, {'u', {0x00, 0x00, 0xC6, 0xC6, 0xC6, 0xC6, 0x7E, 0x00}},
    {'c', {0x00, 0x00, 0x7E, 0xC0, 0xC0, 0xC0, 0x7E, 0x00}}, {'a', {0x00, 0x00, 0x7C, 0x06, 0x7E, 0xC6, 0x7E, 0x00}},
    {'r', {0x00, 0x00, 0x6E, 0x70, 0x60, 0x60, 0x60, 0x00}}, {'d', {0x06, 0x06, 0x7E, 0xC6, 0xC6, 0xC6, 0x7E, 0x00}},
    {'p', {0x00, 0x00, 0xFC, 0xC6, 0xC6, 0xFC, 0xC0, 0xC0}}, {'?', {0x7C, 0xFE, 0xC6, 0x0C, 0x38, 0x00, 0x38, 0x00}}};
const Glyph* glyphFor(char key) {
    const auto found = std::ranges::find(glyphs, key, &Glyph::key);
    return found == std::end(glyphs) ? nullptr : found;
}
// One phrase per wave, in turn, typed in the middle of the window while the eyes look.
constexpr std::array<std::string_view, 3> phrases{"I see you", "are u scared?", "pray"};
// Font pixels across a phrase: letters advance by eight, spaces by four.
int columns(std::string_view text) {
    int total = 0;
    for (const char c : text) total += c == ' ' ? 4 : 8;
    return std::max(0, total - 1);
}
constexpr float phraseStart = .55F, phraseTyping = .45F, phraseFade = .45F;
constexpr std::uint32_t ink = 0xf4f2ec;

// How much of the art cell [cell, cell + 1) lies between from and to.
float overlap(int cell, float from, float to) {
    return std::max(0.F, std::min(float(cell + 1), to) - std::max(float(cell), from));
}
// One row of art pixels from first to last, neighbours of the same opacity drawn as one quad.
template <class Alpha>
void glowRow(PixelCanvas& canvas, float left, float top, int first, int last, std::uint32_t rgb, Alpha alpha) {
    for (int i = first; i < last;) {
        const float a = alpha(i);
        int end = i + 1;
        while (end < last && alpha(end) == a) ++end;
        if (a > 0) canvas.rect(left + float(i) * px, top, float(end - i) * px, px, rgb, a);
        i = end;
    }
}
}

DarkCathedralEffect::DarkCathedralEffect(unsigned seed) : rng_(seed), seed_(seed) { clear(); }
float DarkCathedralEffect::random(float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng_); }

void DarkCathedralEffect::configure(EffectConfig config) {
    config.normalize();
    const bool resized = config.intensity != config_.intensity;
    config_ = config;
    if (!config.enabled) clear();
    if (resized && width_ > 0) resize(width_, height_);
}

void DarkCathedralEffect::clear() {
    time_ = 0;
    wave_ = -1;
    phrase_ = -1;
    nextWave_ = random(5, 7); // The first look comes soon, so the preview shows it too.
    frame_.overlay.clear();
}

float DarkCathedralEffect::fright() const {
    if (wave_ < 0) return 0;
    const float total = waveSweep + eyeLife;
    return std::clamp(std::min(wave_ / .3F, (total - wave_) / .45F), 0.F, 1.F);
}

bool DarkCathedralEffect::inChurchArea(Vec2 point, float slack) const {
    const float rx = churchWidth * width_ + slack, ry = churchHeight * height_ + slack;
    if (rx <= 0 || ry <= 0 || point.x > width_ + slack || point.y > height_ + slack) return false;
    const float a = std::max(0.F, width_ - point.x) / rx, b = std::max(0.F, height_ - point.y) / ry;
    return a * a + b * b <= 1.0001F;
}

bool DarkCathedralEffect::inMoonArea(Vec2 point, float slack) const {
    const float rx = moonWidth * width_ + slack, ry = moonHeight * height_ + slack;
    if (rx <= 0 || ry <= 0 || point.x > width_ + slack || point.y < -slack) return false;
    const float a = std::max(0.F, width_ - point.x) / rx, b = std::max(0.F, point.y) / ry;
    return a * a + b * b <= 1.0001F;
}

float DarkCathedralEffect::moonFade(float left, float top) const {
    const float rx = moonWidth * width_, ry = moonHeight * height_;
    if (rx <= 0 || ry <= 0 || top < 0 || left + px > width_ + .01F) return 0;
    // The pixel's bottom left corner is the one farthest from the window's top right corner.
    const float a = (width_ - left) / rx, b = (top + px) / ry;
    return std::clamp((1.F - std::hypot(a, b)) / .18F, 0.F, 1.F);
}

void DarkCathedralEffect::resize(float width, float height) {
    width_ = width;
    height_ = height;
    build();
    placeEyes();
    std::uniform_real_distribution<float> unit(0, 1);
    const std::size_t count = std::size_t(std::array{14, 26, 42}[std::size_t(std::clamp(config_.intensity, 0, 2))]);
    ash_.assign(count, {});
    for (auto& flake : ash_) flake = {unit(rng_) * width, unit(rng_) * std::max(1.F, height), 9 + unit(rng_) * 12, unit(rng_) * 6};
    draw();
}

void DarkCathedralEffect::build() {
    frame_.detail.clear();
    frame_.underlay.clear();
    church_.clear();
    rows_.clear();
    rim_.clear();
    glints_.clear();
    clouds_.clear();
    scale_ = 0;
    churchCols_ = churchRows_ = moonRadius_ = glowReach_ = 0;
    if (width_ > 0 && height_ > 0) {
        PixelCanvas canvas(frame_.detail), glow(frame_.underlay);
        buildMoon(canvas, glow);
        buildChurch(canvas);
    }
    ++frame_.textureVersion;
}

void DarkCathedralEffect::buildChurch(PixelCanvas& canvas) {
    namespace art = cathedralArt;
    const float rx = churchWidth * width_, ry = churchHeight * height_;
    if (rx < 24 || ry < 36) return;
    const auto key = [](int x, int y) { return art::rows[std::size_t(y * art::width + x)]; };
    // The largest size, up to the picture's own, at which the far corner of every pixel stays in
    // the corner: the church stands at the bottom right, so the far corner is the top left one.
    float scale = 1;
    const auto fit = [&](float x, float y) {
        const float a = (float(art::width) - x) * px / rx, b = (float(art::height) - y) * px / ry;
        if (a > 0 || b > 0) scale = std::min(scale, 1.F / std::hypot(a, b));
    };
    for (int y = 0; y < art::height; ++y)
        for (int x = 0; x < art::width; ++x)
            if (key(x, y) != '.') fit(float(x), float(y));
    for (const auto& c : art::crosses) fit(float(c.column - 2), float(c.top));
    const int cols = int(std::floor(float(art::width) * scale + 1e-3F)), rows = int(std::floor(float(art::height) * scale + 1e-3F));
    if (cols < 12 || rows < 18) return;
    const float sx = float(cols) / float(art::width), sy = float(rows) / float(art::height);
    scale_ = std::min(sx, sy);
    churchCols_ = cols;
    churchRows_ = rows;
    churchOrigin_ = {std::ceil(width_ - float(cols) * px), std::ceil(height_ - float(rows) * px)};
    church_.assign(std::size_t(cols * rows), -1);
    const auto at = [&](int x, int y) -> signed char& { return church_[std::size_t(y * cols + x)]; };
    // Scale the picture by area: stone where stone covers most of the pixel, in its mean tone.
    for (int ty = 0; ty < rows; ++ty)
        for (int tx = 0; tx < cols; ++tx) {
            const float x0 = float(tx) / sx, x1 = float(tx + 1) / sx, y0 = float(ty) / sy, y1 = float(ty + 1) / sy;
            float cover = 0, tone = 0;
            for (int y = int(y0); y < std::min(art::height, int(std::ceil(y1))); ++y)
                for (int x = int(x0); x < std::min(art::width, int(std::ceil(x1))); ++x) {
                    const char k = key(x, y);
                    if (k == '.') continue;
                    const float weight = overlap(x, x0, x1) * overlap(y, y0, y1);
                    cover += weight;
                    tone += weight * float(k - '0');
                }
            if (cover >= .45F * (x1 - x0) * (y1 - y0))
                at(tx, ty) = static_cast<signed char>(std::clamp(int(std::lround(tone / cover)), 0, 3));
        }
    // Orthodox crosses over the domes, drawn at the new size so they stay crisp: a short bar on
    // top, the long one under it, and the slanted footrest with its left end raised.
    const auto put = [&](int x, int y, int tone) {
        if (x >= 0 && y >= 0 && x < cols && y < rows) at(x, y) = static_cast<signed char>(tone);
    };
    for (const auto& c : art::crosses) {
        const int cx = std::clamp(int((float(c.column) + .5F) * sx), 2, cols - 3);
        const int top = int(std::lround(float(c.top) * sy)), base = std::max(top + 3, int(std::lround(float(c.base) * sy)));
        const int length = base - top;
        for (int y = top; y < base; ++y) put(cx, y, y < top + length * 2 / 3 ? 3 : 2);
        for (int k = -1; k <= 1; ++k) put(cx + k, top + 1, 3);
        if (length >= 7) {
            for (int k = -2; k <= 2; ++k) put(cx + k, top + 3, 3);
            const int foot = length >= 10 ? top + 6 : top + 5;
            put(cx - 1, foot, 3);
            put(cx + 1, foot + 1, 3);
        }
        glints_.push_back({churchOrigin_.x + (float(cx) + .5F) * px, churchOrigin_.y + (float(top) + .5F) * px});
    }
    // Rounding may leave a pixel just over the border: nothing leaves the corner.
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
            if (at(x, y) >= 0 && !inChurchArea({churchOrigin_.x + float(x) * px, churchOrigin_.y + float(y) * px})) at(x, y) = -1;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols;) {
            const int tone = at(x, y);
            int end = x + 1;
            while (end < cols && at(end, y) == tone) ++end;
            if (tone >= 0)
                canvas.rect(churchOrigin_.x + float(x) * px, churchOrigin_.y + float(y) * px, float(end - x) * px, px, stone[std::size_t(tone)]);
            x = end;
        }
    // Stone row by row, for the falling light, and the edges facing the moon: open above or to the
    // right. The window's edge counts as stone, as the church goes on behind it.
    const auto open = [&](int x, int y) { return y < 0 || (x < cols && y < rows && at(x, y) < 0); };
    for (int y = 0; y < rows; ++y) {
        const auto stoneAt = [&](int x) { return at(x, y) >= 0; };
        const auto lit = [&](int x) { return stoneAt(x) && (open(x, y - 1) || open(x + 1, y)); };
        for (const bool rim : {false, true})
            for (int x = 0; x < cols;) {
                const bool on = rim ? lit(x) : stoneAt(x);
                if (!on) { ++x; continue; }
                int end = x + 1;
                while (end < cols && (rim ? lit(end) : stoneAt(end))) ++end;
                (rim ? rim_ : rows_).push_back({x, y, end - x});
                x = end;
            }
    }
}

void DarkCathedralEffect::buildMoon(PixelCanvas& canvas, PixelCanvas& glow) {
    const float rx = moonWidth * width_, ry = moonHeight * height_;
    const int radius = std::min(20, int(std::lround(.27F * std::min(rx, ry) / px)));
    if (radius < 5) return;
    moonRadius_ = radius;
    moon_ = {std::round((width_ - rx * .5F) / px) * px, std::round(ry * .47F / px) * px};
    const float r = float(radius);
    // A soft round glow around it, behind everything else; light needs no border.
    const int reach = radius + int(std::lround(r * 1.6F));
    glowReach_ = reach;
    for (int j = -reach; j < reach; ++j) {
        const float top = moon_.y + float(j) * px;
        if (top < 0) continue;
        glowRow(glow, moon_.x, top, -reach, reach, halo, [&](int i) {
            const float d = std::hypot(float(i) + .5F, float(j) + .5F);
            if (d <= r || d > float(reach) || moon_.x + float(i + 1) * px > width_ + .01F) return 0.F;
            return pixelOpacity(.36F * std::pow(1.F - (d - r) / float(reach - radius), 1.8F), 32);
        });
    }
    // Seas and craters, fixed for the seed.
    struct Spot { float x, y, r; };
    std::array<Spot, 4> seas{}, craters{};
    const int salt = int(seed_ % 997);
    for (int k = 0; k < 4; ++k) {
        const float a = hash01(k, 1, salt) * 2 * pi, d = hash01(k, 2, salt) * .55F * r;
        seas[std::size_t(k)] = {std::cos(a) * d, std::sin(a) * d, r * (.22F + .2F * hash01(k, 3, salt))};
        const float ca = hash01(k, 4, salt) * 2 * pi, cd = (.25F + .5F * hash01(k, 5, salt)) * r;
        craters[std::size_t(k)] = {std::cos(ca) * cd, std::sin(ca) * cd, k == 0 ? 1.6F : 1.F};
    }
    const auto face = [&](int i, int j) -> std::uint32_t {
        const float x = float(i) + .5F, y = float(j) + .5F, d = std::hypot(x, y);
        if (d > r || moonFade(moon_.x + float(i) * px, moon_.y + float(j) * px) <= 0) return 0;
        if (d > r - 1.F) return x - y > 0 ? moonRim : moonShade;
        for (const auto& c : craters) {
            const float cd = std::hypot(x - c.x, y - c.y);
            if (cd <= c.r) return crater;
            if (cd <= c.r + 1.F && x > c.x && y > c.y) return moonRim;
        }
        float depth = 0;
        for (const auto& s : seas) depth = std::max(depth, 1.F - std::hypot(x - s.x, y - s.y) / (s.r * (.85F + .3F * hash01(i, j, 7))));
        return depth > .45F ? deepSea : depth > 0 ? sea : moonFace;
    };
    for (int j = -radius; j < radius; ++j)
        for (int i = -radius; i < radius;) {
            const auto c = face(i, j);
            int end = i + 1;
            while (end < radius && face(end, j) == c) ++end;
            if (c != 0) canvas.rect(moon_.x + float(i) * px, moon_.y + float(j) * px, float(end - i) * px, px, c);
            i = end;
        }
    // Two small clouds drift across the moon, their tops lit by it. The small one only beside a big moon.
    constexpr PixelArt shapes[] = {
        {22, 7,
         ".........lll.........."
         "....lll.lbbbl........."
         "...lbbblbbbbbl..lll..."
         "..lbbbbbbbbbbbllbbbl.."
         ".lbbbbbbbbbbbbbbbbbbl."
         "lbbbbbbbbbbbbbbbbbbbbl"
         ".ssssssssssssssssssss."},
        {15, 5,
         "....lll........"
         "..llbbbll.lll.."
         ".lbbbbbbblbbbl."
         "lbbbbbbbbbbbbbl"
         ".sssssssssssss."}};
    for (int k = 0; k < (radius >= 10 ? 2 : 1); ++k) {
        const auto& shape = shapes[k];
        Cloud cloud{0, 0, 0, shape.width, shape.height, std::vector<char>(shape.rows.begin(), shape.rows.end())};
        cloud.x = moon_.x + (k == 0 ? -1.6F : .3F) * r * px;
        cloud.y = moon_.y + (k == 0 ? .2F : -.85F) * r * px;
        cloud.speed = k == 0 ? 2.6F : 3.8F;
        clouds_.push_back(std::move(cloud));
    }
}

void DarkCathedralEffect::placeEyes() {
    eyes_.clear();
    if (width_ <= 0 || height_ <= 0) return;
    // A jittered grid over the whole window, coarse enough to stay near forty eyes, keeping off the
    // church and the moon.
    const float cell = std::max(118.F, std::sqrt(width_ * height_ / 40.F));
    std::uniform_real_distribution<float> unit(0, 1);
    for (float y = cell * .5F; y < height_ - 8; y += cell)
        for (float x = cell * .5F; x < width_; x += cell) {
            const float pick = unit(rng_);
            const int w = pick < .45F ? 15 : pick < .8F ? 21 : 29, h = w == 15 ? 7 : w == 21 ? 9 : 13;
            Eye eye{x + (unit(rng_) - .5F) * cell * .6F, y + (unit(rng_) - .5F) * cell * .6F, w, h, 0, unit(rng_) * 100};
            const float halfWidth = float(w) * px * .5F + 4, halfHeight = float(h) * px * .5F + 6;
            const auto widest = *std::ranges::max_element(phrases, {}, columns);
            const Vec2 text = phraseOrigin(widest);
            const float textWidth = float(columns(widest)) * float(textScale()) * px, textHeight = 8.F * float(textScale()) * px;
            bool clear = eye.x + halfWidth < text.x - 10 || eye.x - halfWidth > text.x + textWidth + 10 ||
                         eye.y + halfHeight < text.y - 10 || eye.y - halfHeight > text.y + textHeight + 10;
            for (const float dx : {-halfWidth, halfWidth})
                for (const float dy : {-halfHeight, halfHeight}) {
                    const Vec2 corner{eye.x + dx, eye.y + dy};
                    clear = clear && !inChurchArea(corner) && !inMoonArea(corner);
                }
            if (!clear) continue;
            // The wave runs diagonally, from the top left to the bottom right.
            eye.delay = waveSweep * (.65F * eye.x / width_ + .35F * eye.y / height_);
            eyes_.push_back(eye);
        }
}

void DarkCathedralEffect::advance(float seconds, CursorSample cursor) {
    if (!needsAnimation()) return;
    const float dt = std::isfinite(seconds) ? std::clamp(seconds, 0.F, .1F) : 0.F;
    time_ = std::fmod(time_ + dt, 560.F);
    cursor_ = config_.interaction ? cursor : CursorSample{};
    if (wave_ < 0) {
        nextWave_ -= dt;
        if (nextWave_ <= 0) {
            wave_ = 0;
            phrase_ = nextPhrase_;
            nextPhrase_ = (nextPhrase_ + 1) % int(phrases.size());
        }
    } else if ((wave_ += dt) > waveSweep + eyeLife) {
        wave_ = -1;
        phrase_ = -1;
        nextWave_ = random(10, 20);
    }
    for (auto& flake : ash_) {
        flake.y += flake.speed * dt;
        flake.x += (config_.wind * 14.F + std::sin(time_ * 1.3F + flake.sway) * 5.F) * dt;
        if (flake.y > height_ || flake.x < -4 || flake.x > width_ + 4) {
            flake.y = 0;
            flake.x = random(0, width_);
        }
    }
    // The clouds drift past the moon and come back from the left of its corner.
    for (auto& cloud : clouds_) {
        cloud.x += cloud.speed * dt;
        if (cloud.x > width_) cloud.x = moon_.x - float(glowReach_ + cloud.width) * px;
    }
    draw();
}

void DarkCathedralEffect::drawMoonlight(PixelCanvas& canvas, float pulse) {
    if (moonRadius_ > 0) {
        // The glow breathes in three soft rings.
        const int radius = moonRadius_, ring = std::max(1, radius / 4), reach = radius + 3 * ring;
        constexpr std::array strength{.13F, .08F, .04F};
        for (int j = -reach; j < reach; ++j) {
            const float top = moon_.y + float(j) * px;
            glowRow(canvas, moon_.x, top, -reach, reach, halo, [&](int i) {
                const float d = std::hypot(float(i) + .5F, float(j) + .5F) - float(radius);
                if (d <= 0) return 0.F;
                const int k = int(d / float(ring));
                if (k > 2 || top < 0 || moon_.x + float(i + 1) * px > width_ + .01F) return 0.F;
                return pixelOpacity(strength[std::size_t(k)] * pulse, 32);
            });
        }
        for (const auto& cloud : clouds_) {
            const float left = std::round(cloud.x), top = std::round(cloud.y);
            for (int y = 0; y < cloud.height; ++y) {
                const float rowTop = top + float(y) * px;
                const auto look = [&](int x) -> std::pair<char, float> {
                    const char c = cloud.cells[std::size_t(y * cloud.width + x)];
                    if (c == '.') return {c, 0.F};
                    // Seen only in the moon's light: they fade out with distance from it.
                    const float cx = left + (float(x) + .5F) * px, cy = rowTop + px * .5F;
                    const float d = std::hypot(cx - moon_.x, cy - moon_.y) / px;
                    const float lit = std::clamp((float(glowReach_) - d) / (float(moonRadius_) * .7F), 0.F, 1.F);
                    if (rowTop < 0 || cx + px * .5F > width_) return {c, 0.F};
                    return {c, pixelOpacity(.85F * lit, 16)};
                };
                for (int x = 0; x < cloud.width;) {
                    const auto here = look(x);
                    int end = x + 1;
                    while (end < cloud.width && look(end) == here) ++end;
                    if (here.second > 0)
                        canvas.rect(left + float(x) * px, rowTop, float(end - x) * px, px,
                                    here.first == 'l' ? cloudLit : here.first == 's' ? cloudShade : cloudBody, here.second);
                    x = end;
                }
            }
        }
    }
    if (churchRows_ <= 0) return;
    // Moonlight on the church: the edges facing the moon glow, brighter high up, and every eight
    // seconds a soft band of light slides down from the crosses to the ground.
    const float slide = std::fmod(time_ + 3.F, 8.F) / 3.2F;
    const float centre = (slide * 1.4F - .2F) * float(churchRows_), spread = float(churchRows_) * .13F;
    const auto band = [&](int y) {
        if (slide > 1) return 0.F;
        const float u = (float(y) - centre) / spread;
        return std::exp(-u * u);
    };
    for (const auto& run : rows_) {
        const float a = pixelOpacity(.11F * band(run.y), 32);
        if (a > 0) canvas.rect(churchOrigin_.x + float(run.x) * px, churchOrigin_.y + float(run.y) * px, float(run.length) * px, px, moonlight, a);
    }
    for (const auto& run : rim_) {
        const float height = float(run.y) / float(churchRows_);
        const float a = pixelOpacity((.26F + .14F * pulse) * (1.F - .6F * height) + .35F * band(run.y), 32);
        canvas.rect(churchOrigin_.x + float(run.x) * px, churchOrigin_.y + float(run.y) * px, float(run.length) * px, px, moonlight, a);
    }
    // Now and then a cross catches the light.
    for (std::size_t k = 0; k < glints_.size(); ++k) {
        const float u = std::fmod(time_ + float(k) * 2.3F, 7.F);
        if (u > .8F) continue;
        const float shine = std::sin(u / .8F * pi);
        const Vec2 g = glints_[k];
        const auto spark = [&](float dx, float dy, float alpha) {
            const float left = g.x - px * .5F + dx * px, top = g.y - px * .5F + dy * px;
            if (alpha > 0 && inChurchArea({left, top})) canvas.dot(left, top, 0xffffff, pixelOpacity(alpha, 16));
        };
        spark(0, 0, shine);
        for (const float d : {1.F, 2.F}) {
            const float a = shine * (d < 1.5F ? .7F : .35F);
            spark(-d, 0, a);
            spark(d, 0, a);
            spark(0, -d, a);
            spark(0, d, a);
        }
    }
}

std::string_view DarkCathedralEffect::phrase() const {
    return phrase_ >= 0 ? phrases[std::size_t(phrase_)] : std::string_view{};
}

int DarkCathedralEffect::textScale() const { return width_ >= 700 ? 2 : 1; }

Vec2 DarkCathedralEffect::phraseOrigin(std::string_view text) const {
    const float cell = float(textScale()) * px;
    const float textWidth = float(columns(text)) * cell, textHeight = 8.F * cell;
    return {std::round((width_ - textWidth) * .5F / px) * px, std::round((height_ * .42F - textHeight * .5F) / px) * px};
}

void DarkCathedralEffect::drawPhrase(PixelCanvas& canvas) const {
    const auto text = phrase();
    if (text.empty() || wave_ < phraseStart) return;
    // Typed letter by letter, the newest one flickering; the letters shiver now and then; at the
    // end the words crumble away pixel by pixel as the eyes close.
    const float total = waveSweep + eyeLife;
    const int count = int(text.size());
    const int shown = std::min(count, int((wave_ - phraseStart) / phraseTyping * float(count)) + 1);
    const float crumble = std::clamp((wave_ - (total - phraseFade)) / phraseFade, 0.F, 1.F);
    const int tick = int(time_ * 12.F);
    const float cell = float(textScale()) * px;
    const Vec2 origin = phraseOrigin(text);
    float pen = origin.x;
    for (int i = 0; i < shown; ++i) {
        const char key = text[std::size_t(i)];
        const float left = pen;
        pen += float(key == ' ' ? 4 : 8) * cell;
        const Glyph* glyph = glyphFor(key);
        if (!glyph || (i == shown - 1 && shown < count && tick % 2)) continue;
        const float shiver = hash01(i, tick, phrase_) < .2F ? (hash01(tick, i, 5) < .5F ? -px : px) : 0.F;
        const float top = origin.y + shiver;
        for (int row = 0; row < 8; ++row) {
            const auto on = [&](int col) {
                return col < 8 && ((glyph->rows[std::size_t(row)] >> (7 - col)) & 1) && hash01(i * 8 + col, row, 31) >= crumble;
            };
            for (int col = 0; col < 8;) {
                if (!on(col)) { ++col; continue; }
                int end = col + 1;
                while (on(end)) ++end;
                const float x = left + float(col) * cell, y = top + float(row) * cell, w = float(end - col) * cell;
                canvas.rect(x + px, y + px, w, cell, 0x000000, .8F);
                canvas.rect(x, y, w, cell, ink);
                col = end;
            }
        }
    }
}

void DarkCathedralEffect::drawEye(PixelCanvas& canvas, const Eye& eye, float open, float time) const {
    const int w = eye.width, h = eye.height, hh = h / 2;
    const float cx = std::round(eye.x / px) * px, cy = std::round(eye.y / px) * px;
    if (open < .2F) {
        // Shut: a pale lash line with a few lashes.
        canvas.rect(cx - float(w / 2) * px, cy, float(w) * px, px, lidLine, .85F);
        for (int x = -w / 2 + 2; x <= w / 2 - 2; x += 3) canvas.dot(cx + float(x) * px, cy + px, lidLine, .7F);
        return;
    }
    const int visible = std::max(1, int(std::lround(open * float(hh))));
    // The gaze: at the cursor when it is in the window, otherwise darting about.
    Vec2 look{std::sin(eye.gazeSeed + std::floor(time / .45F) * 1.7F), .5F * std::cos(eye.gazeSeed * 1.3F + std::floor(time / .45F))};
    if (cursor_.inside) {
        const float dx = cursor_.position.x - eye.x, dy = cursor_.position.y - eye.y;
        const float d = std::max(1.F, std::hypot(dx, dy));
        look = {dx / d, dy / d};
    }
    const int irisR = std::max(2, int(std::lround(float(hh) * .9F)));
    // The pupil widens as the eye opens.
    const int pupilR = std::max(1, int(std::lround(float(irisR) * std::clamp(.3F + time * 1.4F, .3F, .62F))));
    const int sx = int(std::lround(look.x * float(std::max(0, w / 2 - irisR - 2)) * .55F));
    const int sy = int(std::lround(look.y * float(std::max(0, hh - irisR))));
    for (int r = -visible; r <= visible; ++r) {
        const float rr = float(std::abs(r)) / float(hh + 1);
        const int half = std::max(1, int(std::lround(float(w / 2) * (1.F - std::pow(rr, 1.4F)))));
        const float y = cy + float(r) * px;
        if (std::abs(r) == visible) {
            canvas.rect(cx - float(half) * px, y, float(half * 2 + 1) * px, px, lid);
            continue;
        }
        const auto colour = [&](int xx) -> std::uint32_t {
            if (std::abs(xx) >= half - (std::abs(r) < hh - 1 ? 0 : 1)) return lid;
            const int dx = xx - sx, dy = r - sy, d2 = dx * dx + dy * dy;
            if ((dx == -pupilR && dy == -1) || (dx == -pupilR + 1 && dy == -pupilR)) return shine;
            if (d2 <= pupilR * pupilR) return pupil;
            if (d2 <= irisR * irisR) return d2 >= (irisR - 1) * (irisR - 1) ? lid : iris;
            return r == -visible + 1 ? scleraShade : sclera;
        };
        for (int x = -half; x <= half;) {
            const auto c = colour(x);
            int end = x + 1;
            while (end <= half && colour(end) == c) ++end;
            canvas.rect(cx + float(x) * px, y, float(end - x) * px, px, c);
            x = end;
        }
    }
    // Lashes over the upper lid.
    for (int x = -w / 2 + 3; x <= w / 2 - 3; x += 3) {
        const float rr = std::pow(float(std::abs(x)) / float(w / 2), 1.F / 1.4F);
        const int top = -int(std::lround(float(visible) * std::max(0.F, 1.F - rr * rr)));
        canvas.dot(cx + float(x) * px, cy + float(top - 1) * px, lid);
        canvas.dot(cx + float(x + (x < 0 ? -1 : x > 0 ? 1 : 0)) * px, cy + float(top - 2) * px, lid);
    }
}

void DarkCathedralEffect::draw() {
    frame_.overlay.clear();
    PixelCanvas canvas(frame_.overlay);
    const float fear = fright();
    drawMoonlight(canvas, .5F + .5F * std::sin(time_ * .8F));
    // The whole window dims while the eyes are open.
    if (fear > 0) canvas.rect(0, 0, width_, height_, 0x000000, pixelOpacity(.3F * fear));
    for (const auto& flake : ash_) canvas.dot(flake.x, flake.y, ashColour, .55F);
    if (wave_ < 0) return;
    for (const auto& eye : eyes_) {
        const float u = wave_ - eye.delay;
        if (u < 0 || u > eyeLife) continue;
        // Three steps to open, a stare, and a quick close.
        const float open = u < .18F ? std::ceil(u / .18F * 3.F) / 3.F : u > eyeLife - .15F ? (eyeLife - u) / .15F : 1.F;
        drawEye(canvas, eye, open, u);
    }
    drawPhrase(canvas);
}
}
