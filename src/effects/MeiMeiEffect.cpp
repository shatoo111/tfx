#include "effects/MeiMeiEffect.h"
#include "effects/MeiMeiArt.h"
#include <cmath>
#include <utility>

namespace te {
namespace {
constexpr float px = PixelCanvas::pixel, walkSpeed = 26.F, stepTime = .2F, beatTime = .3F;
constexpr float partyEnd = MeiMeiEffect::danceTime - .8F; // The last 0.8 s are the bow.
}

MeiMeiEffect::MeiMeiEffect(unsigned seed) : rng_(seed) { clear(); }
float MeiMeiEffect::random(float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng_); }
void MeiMeiEffect::rest() {
    mode_ = Mode::Idle;
    wait_ = random(10, 18);
}
void MeiMeiEffect::clear() {
    weather_.clear();
    time_ = dance_ = wave_ = footing_ = 0;
    music_ = false;
    frame_.overlay.clear();
    rest();
}
void MeiMeiEffect::configure(EffectConfig c) {
    c.normalize();
    config_ = c;
    if (!c.enabled) clear();
}
void MeiMeiEffect::resize(float width, float height) {
    const float scale = width_ > 0 ? width / width_ : 1;
    x_ = width_ > 0 ? x_ * scale : width * .62F;
    target_ *= scale;
    width_ = width; height_ = height;
}
std::optional<Vec2> MeiMeiEffect::petFeet() const {
    if (!needsAnimation() || weather_.carried()) return {};
    return Vec2{x_, floor()};
}
bool MeiMeiEffect::pressed(Vec2 point) {
    if (!pressable()) return false;
    const auto p = weather_.pose({x_, floor() - 15}).point;
    if (std::abs(point.x - p.x) > 13 || std::abs(point.y - p.y) > 16) return false;
    // A click during the dance is caught but does not restart it, so the tune and the steps
    // stay together.
    if (mode_ == Mode::Dance) return true;
    mode_ = Mode::Dance;
    dance_ = danceTime;
    wave_ = 0;
    music_ = true;
    draw();
    return true;
}
void MeiMeiEffect::greetPet(float side) {
    if (mode_ != Mode::Idle) return;
    wave_ = 1.2F;
    waveSide_ = side;
}
void MeiMeiEffect::advance(float seconds, CursorSample) {
    if (!needsAnimation()) return;
    const float dt = std::isfinite(seconds) ? std::clamp(seconds, 0.F, .1F) : 0;
    time_ = std::fmod(time_ + dt, 360.F);
    wave_ = std::max(0.F, wave_ - dt);
    if (!weather_.carried()) {
        if (mode_ == Mode::Dance) {
            dance_ = std::max(0.F, dance_ - dt);
            if (dance_ == 0) rest();
        } else if (mode_ == Mode::Walk) {
            const float step = walkSpeed * dt;
            if (std::abs(target_ - x_) <= step) { x_ = target_; rest(); }
            else x_ += facing_ * step;
        } else if (wave_ == 0 && (wait_ -= dt) <= 0) {
            const float margin = std::min(30.F, width_ * .5F);
            const float left = std::max(0.F, x_ - margin), right = std::max(0.F, width_ - margin - x_);
            facing_ = left < 50 ? 1.F : right < 50 ? -1.F : random(0, 1) < .5F ? -1.F : 1.F;
            target_ = x_ + facing_ * std::min(random(60, 190), facing_ > 0 ? right : left);
            mode_ = std::abs(target_ - x_) < 4 ? Mode::Idle : Mode::Walk;
            if (mode_ == Mode::Idle) rest();
        }
    }
    if (auto landed = weather_.advance(dt, {x_, floor() - 15}, width_, floor(), mode_ == Mode::Walk)) {
        x_ = *landed;
        rest();
    }
    draw();
}
void MeiMeiEffect::draw() {
    frame_.overlay.clear();
    PixelCanvas canvas(frame_.overlay);
    const auto pose = weather_.pose({x_, floor() - 15});
    const float x = std::round(pose.point.x / px) * px, base = pose.point.y + 15, alpha = pose.opacity;
    // The pose for this moment, in art pixels.
    enum class Arms { Together, LeftUp, RightUp, BothUp };
    Arms arms = Arms::Together;
    int lean = 0, headX = 0, headY = 0, hop = 0;
    const PixelArt* face = std::fmod(time_, 4.3F) < .13F ? &meimeiArt::headBlink : &meimeiArt::head;
    const PixelArt* legs = &meimeiArt::legs;
    bool flipLegs = false;
    const float tailSide = mode_ == Mode::Walk ? -facing_ : 1.F;
    bool sway = std::fmod(time_, 1.6F) < .8F;
    if (mode_ == Mode::Dance) {
        const float t = danceTime - dance_;
        if (t < partyEnd) {
            // The meme's groove, four beats: sway left with a paw at the cheek, throw the head back
            // and sing, sway right with the other paw up, sing again. The tail keeps time.
            const int beat = int(t / beatTime) % 4;
            if (beat == 0) { arms = Arms::LeftUp; lean = -1; headX = -1; }
            if (beat == 2) { arms = Arms::RightUp; lean = 1; headX = 1; }
            if (beat % 2) { face = &meimeiArt::headSing; headY = -1; hop = beat == 1 ? -1 : 0; }
            sway = beat < 2;
        } else {
            // The bow: both paws up, eyes shut.
            arms = Arms::BothUp;
            face = &meimeiArt::headBlink;
        }
    } else if (mode_ == Mode::Walk) {
        const int step = int(time_ / stepTime) % 4;
        if (step == 1 || step == 3) { legs = &meimeiArt::legsStep; flipLegs = step == 3; hop = 1; }
        sway = step < 2;
    }
    int waveX = 0;
    if (wave_ > 0) {
        arms = waveSide_ < 0 ? Arms::LeftUp : Arms::RightUp;
        waveX = std::fmod(wave_, .4F) < .2F ? 1 : 0;
    }
    const float bx = x + float(lean) * px, by = base + float(hop) * px;
    const float hx = bx + float(headX) * px, hy = by + float(headY) * px;
    // Back to front: the tail, the legs, the chest, the head, the front paws.
    canvas.sprite(sway ? meimeiArt::tailSway : meimeiArt::tail, meimeiArt::coat, bx + tailSide * 6 * px, by - 4, tailSide < 0, alpha);
    // A bounce bends the knees: the feet stay on the ground while the rest dips.
    canvas.sprite(*legs, meimeiArt::coat, bx, hop > 0 ? base : by, flipLegs, alpha);
    canvas.sprite(meimeiArt::chest, meimeiArt::coat, bx, by - 4, false, alpha);
    canvas.sprite(*face, meimeiArt::coat, hx, hy - 12, false, alpha);
    const auto up = [&](float side) {
        canvas.sprite(meimeiArt::armUp, meimeiArt::coat, bx + side * (5.5F + float(side > 0 ? waveX : -waveX)) * px, by - 7, side > 0, alpha);
    };
    switch (arms) {
    case Arms::Together: canvas.sprite(meimeiArt::pawsTogether, meimeiArt::coat, bx, by - 9, false, alpha); break;
    case Arms::LeftUp: up(-1); canvas.sprite(meimeiArt::paw, meimeiArt::coat, bx + 2 * px, by - 9, false, alpha); break;
    case Arms::RightUp: up(1); canvas.sprite(meimeiArt::paw, meimeiArt::coat, bx - 2 * px, by - 9, false, alpha); break;
    case Arms::BothUp: up(-1); up(1); break;
    }
    if (mode_ == Mode::Dance) {
        const float t = danceTime - dance_;
        // Notes rise from the head, one every two beats, left and right in turn.
        for (int k = 0; k < 8; ++k) {
            const float age = t - .3F - .6F * float(k);
            if (age < 0 || age > 1.2F) continue;
            const float side = k % 2 ? 1.F : -1.F;
            const float nx = x + side * (14 + 3 * std::sin(age * 6)), ny = base - 38 - age * 20;
            const float fade = std::min(1.F, (1.2F - age) * 3) * alpha;
            canvas.sprite(meimeiArt::note, meimeiArt::noteShadow, nx + 2, ny + 2, false, fade);
            canvas.sprite(meimeiArt::note, meimeiArt::noteInk, nx, ny, false, fade);
        }
        if (t >= partyEnd) {
            const bool on = std::fmod(t, .3F) < .2F;
            for (const auto& [dx, dy] : {std::pair{-19.F, -30.F}, {19.F, -34.F}, {-22.F, -14.F}, {22.F, -18.F}})
                if (on == (dx < 0)) canvas.sprite(meimeiArt::sparkle, meimeiArt::sparkleInk, x + dx, base + dy, false, alpha);
        }
    }
    weather_.drawFlakes(canvas);
    weather_.drawAccessory(canvas, {hx, hy - 30}, {x, pose.point.y}, facing_, 13);
}
}
