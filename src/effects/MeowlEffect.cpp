#include "effects/MeowlEffect.h"
#include "effects/MeowlArt.h"
#include "effects/SceneSprites.h"
#include <array>
#include <numbers>

namespace te {
namespace {
constexpr float flightTime = 1.45F, bounceTime = .2F;
// Flapping runs through the poses: out, up, out, folded.
constexpr int flapCycle[] = {1, 2, 1, 0};
constexpr Tint hearts[] = {{'K', 0x783747}, {'h', 0xef7995}, {'H', 0xffbed0}};

void drawDreams(PixelCanvas& canvas, float x, float bottom, float time, float side, float alpha) {
    constexpr PixelArt bigZ{5, 5, "zzzzz" "...z." "..z.." ".z..." "zzzzz"};
    constexpr Tint lilac[] = {{'z', 0xdacafa}}, shadow[] = {{'z', 0x675677}};
    for (int i = 0; i < 3; ++i) {
        const float age = time - i;
        if (age < 0) continue;
        const float u = std::fmod(age, 3.F) / 3.F;
        const float opacity = alpha * std::clamp(std::min(u*7, (1-u)*4), 0.F, 1.F);
        const float px = x + side*(9 + u*15 + 2*std::sin(6*u+i));
        const float py = bottom - 30 - 28*u;
        const auto& glyph = i == 1 ? bigZ : art::letterZ;
        canvas.sprite(glyph, shadow, px+1, py+1, false, opacity);
        canvas.sprite(glyph, lilac, px, py, false, opacity);
    }
}
}
MeowlEffect::MeowlEffect(unsigned seed) : rng_(seed) { clear(); }
float MeowlEffect::random(float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng_); }
void MeowlEffect::rest() {
    wait_ = random(15, 25);
    flight_ = lift_ = 0;
}
void MeowlEffect::clear() {
    weather_.clear();
    time_ = blush_ = feather_ = fan_ = footing_ = bounce_ = 0;
    idleSeconds_ = dreamTime_ = 0;
    sleeping_ = chirp_ = false;
    frame_.overlay.clear();
    rest();
}
void MeowlEffect::configure(EffectConfig c) {
    c.normalize();
    config_ = c;
    if (!c.enabled) clear();
}
void MeowlEffect::resize(float width, float height) {
    const float scale = width_ > 0 ? width / width_ : 1;
    x_ = width_ > 0 ? x_ * scale : width * .38F;
    from_ *= scale; to_ *= scale;
    width_ = width; height_ = height;
}
std::optional<Vec2> MeowlEffect::petFeet() const {
    if (!needsAnimation() || flight_ > 0 || weather_.carried()) return {};
    return Vec2{x_, floor()};
}
bool MeowlEffect::pressed(Vec2 point) {
    const auto p = weather_.pose({x_, floor() - lift_ - 15}).point;
    if (!pressable() || std::abs(point.x-p.x) > 15 || std::abs(point.y-p.y) > 16) return false;
    blush_ = 1.65F;
    idleSeconds_ = 0;
    if (sleeping_) {
        sleeping_ = false;
        dreamTime_ = 0;
        feather_ = 1.8F;
        featherStart_ = {x_, floor() - 20};
        rest();
    }
    chirp_ = true;
    draw();
    return true;
}
void MeowlEffect::meet(EffectKind companion, float side) {
    if (sleeping_) return;
    facing_ = side;
    if (companion == EffectKind::Verity) fan_ = 1.1F;
    else if (companion == EffectKind::Cat) blush_ = 1.F;
    else { feather_ = 1.8F; featherStart_ = {x_ + 12 * side, floor() - 25}; }
}
void MeowlEffect::advance(float seconds, CursorSample) {
    if (!needsAnimation()) return;
    const float dt = std::isfinite(seconds) ? std::clamp(seconds, 0.F, .1F) : 0;
    if (!sleeping_ && std::isfinite(seconds)) idleSeconds_ += std::max(0.F, seconds);
    if (!sleeping_ && idleSeconds_ >= 60 * config_.meowlSleepMinutes && flight_ == 0 && !weather_.carried()) {
        sleeping_ = true;
        fan_ = blush_ = 0;
    }
    if (sleeping_) {
        dreamTime_ += dt;
        if (dreamTime_ >= 6.F) dreamTime_ -= 3.F;
    }
    time_ = std::fmod(time_ + dt, 360.F);
    for (auto* timer : {&blush_, &fan_, &feather_, &bounce_}) *timer = std::max(0.F, *timer - dt);
    if (!weather_.carried()) {
        if (flight_ > 0) {
            flight_ = std::max(0.F, flight_ - dt);
            const float u = 1.F - flight_ / flightTime;
            x_ = std::lerp(from_, to_, u*u*(3.F-2.F*u));
            lift_ = std::min(22.F, height_*.2F) * std::sin(u*std::numbers::pi_v<float>);
            if (flight_ == 0) { rest(); bounce_ = bounceTime; }
        } else if (!sleeping_) {
            wait_ -= dt;
            // Crouch for a moment just before springing off.
            if (wait_ <= bounceTime && wait_ + dt > bounceTime) bounce_ = bounceTime;
            if (wait_ <= 0) {
                const float margin = std::min(25.F, width_*.5F);
                const float left = std::max(0.F, x_-margin), right = std::max(0.F, width_-margin-x_);
                facing_ = left < 48 ? 1.F : right < 48 ? -1.F : random(0,1) < .5F ? -1.F : 1.F;
                from_ = x_; to_ = x_ + facing_*std::min(random(65,210), facing_ > 0 ? right : left);
                flight_ = flightTime;
            }
        }
    }
    if (auto landed = weather_.advance(dt,{x_,floor()-15-lift_},width_,floor(),flight_ > 0)) {
        x_ = *landed; rest();
    }
    draw();
}
void MeowlEffect::draw() {
    frame_.overlay.clear();
    PixelCanvas c(frame_.overlay);
    const auto pose = weather_.pose({x_,floor()-15-lift_});
    const float x=pose.point.x, bottom=pose.point.y+15, alpha=pose.opacity;
    // Two points of give when it springs off or lands, on the art's own grid.
    const float sink = bounce_ > 0 && flight_ == 0 ? 2.F : 0.F;
    const float base = bottom + sink;
    const int flap = flight_ > 0 || fan_ > 0 ? flapCycle[int(time_ * 12) % 4] : 0;
    const auto& wing = meowlArt::wingPoses[flap];
    c.sprite(meowlArt::body, meowlArt::coat, x, base, false, alpha);
    for (float side : {-1.F, 1.F})
        c.sprite(wing.art, meowlArt::coat, x - side * wing.dx, base + wing.dy, side > 0, alpha);
    if (sleeping_ || std::fmod(time_, 3.7F) < .12F)
        c.sprite(meowlArt::closedFace, meowlArt::coat, x, base-16, false, alpha);
    if (sleeping_) drawDreams(c, x, base, dreamTime_, x+26 < width_ ? 1.F : -1.F, alpha);
    if (blush_ > 0) {
        // Rosier cheeks: art columns 1–2 and 10–11 of the row under the eyes.
        c.rect(x-11, base-16, 4, 2, 0xf06f86, alpha);
        c.rect(x+7, base-16, 4, 2, 0xf06f86, alpha);
        // Three hearts, one after another, rising apart instead of in a clump.
        for (int i=0;i<3;++i) {
            const float age=1.65F-blush_-i*.3F;
            if (age>=0 && age<1.1F)
                c.sprite(art::heart,hearts,x+(i-1)*13+3*std::sin(age*5+i),base-36-age*16,false,alpha*std::min(1.F,(1.1F-age)*3));
        }
    }
    if (feather_>0) {
        const float u=1-feather_/1.8F;
        c.sprite(meowlArt::feather,meowlArt::coat,featherStart_.x+facing_*18*u+5*std::sin(u*9),
                 featherStart_.y+15*u*u,false,std::min(1.F,feather_*3));
    }
    weather_.drawFlakes(c);
    weather_.drawAccessory(c,{x,bottom-26},{x,pose.point.y},facing_,12);
}
}
