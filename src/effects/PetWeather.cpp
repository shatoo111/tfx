#include "effects/PetWeather.h"
#include <numbers>

namespace te {
namespace {
constexpr float flakeLife = .85F;
// Keepsakes from the weather: snow, rain, stardust and the aquarium leave a trace on the pets.
// Sakura, autumn leaves, the parade and the 8-bit theme leave them as they are. Each keepsake
// sits on the top of the head, so it never covers the eyes.
constexpr PixelArt capSmall{5, 2,
    ".WW.."
    "wwwws"};
constexpr PixelArt capMiddle{7, 3,
    "..WW..."
    ".WWwww."
    "wwwwwws"};
constexpr PixelArt capFull{9, 4,
    "...WW...."
    ".WWWwww.."
    "WWwwwwwws"
    "swwwwwwss"};
constexpr Tint snowTints[] = {{'W', 0xffffff}, {'w', 0xe0f5ff}, {'s', 0x9bd0e9}};
constexpr PixelArt twinkle{5, 5,
    "..y.."
    ".yWy."
    "yWWWy"
    ".yWy."
    "..y.."};
constexpr Tint starTints[] = {{'y', 0xb8bfff}, {'W', 0xffffff}};
constexpr PixelArt fish{6, 3,
    "c.ccc."
    "ccCCEc"
    "c.ccc."};
constexpr Tint fishTints[] = {{'c', 0xf3a953}, {'C', 0xe88248}, {'E', 0x2b1d16}};
constexpr PixelArt bubbleRing{3, 3,
    ".b."
    "b.b"
    ".b."};
constexpr Tint bubbleTints[] = {{'b', 0xa2e9fc}};
// A drop of cold sweat beside the head in the Dark Cathedral.
constexpr PixelArt sweat{3, 4,
    ".b."
    "bWb"
    "bbb"
    ".b."};
constexpr Tint sweatTints[] = {{'b', 0x8fd3ff}, {'W', 0xffffff}};
}

void PetWeather::clear() {
    time_ = phase_ = cooldown_ = fallSpeed_ = settled_ = 0;
    motion_ = Motion::Normal;
    snow_ = kind_ == EffectKind::Snow ? .85F : 0.F;
    flakes_ = {};
    nextFlake_ = 0;
}

void PetWeather::set(std::optional<EffectKind> kind, Vec2 hole, float range, float strength) {
    if (kind != kind_) {
        kind_ = kind;
        clear();
    }
    hole_ = hole;
    range_ = range;
    strength_ = strength;
}

void PetWeather::shed(Vec2 center) {
    for (int i = 0; i < 14; ++i) {
        const float spread = hash01(i, int(time_ * 60.F));
        const float angle = float(i) * std::numbers::pi_v<float> / 7.F;
        flakes_[nextFlake_] = {{center.x + (spread - .5F) * 24.F, center.y - 13.F},
                              {std::cos(angle) * (30.F + spread * 65.F), -20.F - spread * 75.F}, 0};
        nextFlake_ = (nextFlake_ + 1) % flakes_.size();
    }
}

std::optional<float> PetWeather::advance(float dt, Vec2 center, float width, float floor, bool moving, bool useVortex) {
    if (dt <= 0 || !kind_) return {};
    time_ = std::fmod(time_ + dt, 60.F);
    for (auto& flake : flakes_) {
        if (flake.age >= flakeLife) continue;
        flake.age += dt;
        flake.velocity.y += dt * 390.F;
        flake.point.x += flake.velocity.x * dt;
        flake.point.y = std::min(floor - 2.F, flake.point.y + flake.velocity.y * dt);
    }
    if (kind_ == EffectKind::Snow) {
        if (moving) {
            if (settled_ > .32F && snow_ > .24F) shed(center);
            settled_ = 0;
            snow_ = std::max(0.F, snow_ - dt * 3.4F);
        } else {
            settled_ += dt;
            if (settled_ > .42F) snow_ = std::min(1.F, snow_ + dt * .55F);
        }
    }
    if (kind_ != EffectKind::BlackHole || !useVortex) return {};
    cooldown_ = std::max(0.F, cooldown_ - dt);
    phase_ += dt;
    switch (motion_) {
    case Motion::Normal:
        if (width >= 120.F && center.x >= width * (1.F - range_) && cooldown_ <= 0) {
            motion_ = Motion::Pull;
            carried_ = center;
            phase_ = 0;
        }
        break;
    case Motion::Pull: {
        const float dx = hole_.x - carried_.x, dy = hole_.y - carried_.y;
        const float distance = std::hypot(dx, dy);
        if (distance <= 19.F) {
            motion_ = Motion::Hidden;
            phase_ = 0;
        } else {
            const float step = std::min(1.F, (255.F + 285.F * phase_) * strength_ * dt / distance);
            carried_.x += dx * step;
            carried_.y += dy * step;
        }
        break;
    }
    case Motion::Hidden:
        if (phase_ >= .35F) {
            carried_ = {std::min(55.F, width * .3F), 26.F};
            motion_ = Motion::Drop;
            phase_ = fallSpeed_ = 0;
        }
        break;
    case Motion::Drop:
        fallSpeed_ += dt * 600.F;
        carried_.y += fallSpeed_ * dt;
        if (carried_.y >= floor - 15.F) {
            motion_ = Motion::Normal;
            cooldown_ = 14.F;
            phase_ = 0;
            return carried_.x;
        }
        break;
    }
    return {};
}

PetWeather::Pose PetWeather::pose(Vec2 center) const {
    switch (motion_) {
    case Motion::Normal: {
        const bool shiver = kind_ == EffectKind::Snow && settled_ > .6F && std::fmod(time_, 5.4F) > 4.9F;
        if (shiver) center.x += std::round(std::sin(time_ * 60.F) * 1.6F);
        if (kind_ == EffectKind::DarkCathedral) {
            // A nervous tremble now and then; a hard one while the eyes look.
            const float amount = fright_ > .05F ? 2.F : std::fmod(time_, 2.6F) > 2.25F ? 1.F : 0.F;
            center.x += std::round(std::sin(time_ * 70.F) * amount);
        }
        return {center, 1.F};
    }
    case Motion::Pull: {
        const float distance = std::hypot(hole_.x - carried_.x, hole_.y - carried_.y);
        return {carried_, std::clamp(distance / 48.F, .1F, 1.F)};
    }
    case Motion::Hidden: return {carried_, 0.F};
    case Motion::Drop: return {carried_, 1.F};
    }
    return {center, 1.F};
}

void PetWeather::drawFlakes(PixelCanvas& canvas) const {
    for (const auto& flake : flakes_) {
        if (flake.age >= flakeLife) continue;
        const auto alpha = pixelOpacity(1.F - flake.age / flakeLife);
        canvas.dot(flake.point.x, flake.point.y, 0xe9f8ff, alpha);
    }
}

void PetWeather::drawAccessory(PixelCanvas& canvas, Vec2 h, Vec2 p, float facing, float radius) const {
    if (!kind_ || carried()) return;
    const float bob = std::round(std::sin(time_ * 3.F)) * 2.F;
    switch (*kind_) {
    case EffectKind::Snow:
        if (snow_ > .05F) canvas.sprite(snow_ > .7F ? capFull : snow_ > .35F ? capMiddle : capSmall, snowTints, h.x, h.y);
        break;
    case EffectKind::Rain:
        // Drops land on the head and splash off it.
        for (int i = 0; i < 2; ++i) {
            const float age = std::fmod(time_ * 1.4F + float(i) * .5F, 1.F);
            const float x = h.x + (i ? 1.F : -1.F) * std::min(6.F, radius * .4F);
            if (age < .7F) canvas.rect(x, h.y - 16.F + age * 20.F, 2.F, 4.F, i ? 0x7abce9 : 0x96d7f8);
            else {
                const float spread = (age - .7F) * 20.F;
                canvas.dot(x - spread, h.y - 2.F - spread * .5F, 0x96d7f8);
                canvas.dot(x + spread, h.y - 2.F - spread * .5F, 0x96d7f8);
            }
        }
        break;
    case EffectKind::Stardust:
        canvas.sprite(twinkle, starTints, h.x + facing * 8.F, h.y - 8.F + bob, false, pixelOpacity(.75F + .25F * std::sin(time_ * 5.F)));
        break;
    case EffectKind::Aquarium: {
        for (int i = 0; i < 3; ++i) {
            const float age = std::fmod(time_ * .56F + float(i) / 3.F, 1.F);
            canvas.sprite(bubbleRing, bubbleTints, p.x + facing * (radius * .6F + age * 10.F), p.y - age * 24.F, false,
                          pixelOpacity(.9F * (1.F - age)));
        }
        const float angle = time_ * 2.7F;
        const float fx = p.x + std::cos(angle) * (radius + 12.F), fy = p.y + 2.F + 6.F * std::sin(angle);
        canvas.sprite(fish, fishTints, fx, fy, std::sin(angle) > 0);
        break;
    }
    case EffectKind::DarkCathedral: {
        // Cold sweat runs down beside the head, faster while the eyes look; gloom lines on the brow.
        const float speed = fright_ > .05F ? 2.2F : .8F;
        const float slide = std::round(std::fmod(time_ * speed, 1.F) * 3.F) * 2.F;
        const float side = radius * .9F + 2.F, drop = h.y + radius * .55F;
        canvas.sprite(sweat, sweatTints, h.x + side, drop + slide);
        if (fright_ > .3F) {
            canvas.sprite(sweat, sweatTints, h.x - side, drop + 2.F - slide * .5F);
            const float alpha = pixelOpacity(.85F * fright_);
            for (int i = -1; i <= 1; ++i)
                canvas.rect(h.x + float(i) * 4.F - 1.F, h.y + 2.F, 2.F, i ? 6.F : 8.F, 0x7a88c4, alpha);
        }
        break;
    }
    default: break;
    }
}
}
