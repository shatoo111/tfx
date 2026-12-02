#include "effects/PetrickEffect.h"
#include "effects/SceneSprites.h"
#include <cmath>

namespace te {
namespace {
constexpr float hopSpeed = 44, runSpeed = 150, bunnySpeed = 165, margin = 20, cabbageRadius = 11;
constexpr float reach = 28;                       // From his middle to the middle of the cabbage he eats.
constexpr float rear = 14;                        // From his middle back to his tail; every pose keeps it still.
constexpr float maxLift = edgeStrip - 22;         // The cabbage never bounces out of the strip.
constexpr std::array<Tint, 12> coat{{{'K', 0x2b1d16}, {'t', 0x1c1512}, {'m', 0x5a3f28}, {'d', 0x7a5636}, {'s', 0x94693f}, {'b', 0xb48654},
    {'B', 0xd2a774}, {'l', 0xf1e6d2}, {'e', 0xd9a99a}, {'E', 0xf0a830}, {'P', 0x1c1512}, {'n', 0xe98a96}}};
constexpr std::array<Tint, 7> leaves{{{'K', 0x1e3418}, {'g', 0x2f6b2a}, {'G', 0x4f9a3a}, {'L', 0x8fd05a}, {'y', 0xd7f0a0},
    {'c', 0xc9e08a}, {'C', 0xa8c46a}}};
constexpr std::array<Tint, 3> hearts{{{'K', 0x5b1830}, {'h', 0xf4476f}, {'H', 0xffb3c4}}};
constexpr std::array<const PixelArt*, 4> stages{&art::cabbage0, &art::cabbage1, &art::cabbage2, &art::cabbage3};
float fraction(float v) { return v - std::floor(v); }
}
PetrickEffect::PetrickEffect(unsigned seed) : rng_(seed) { clear(); }
float PetrickEffect::range(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }
float PetrickEffect::low() const { return std::min(margin, width_ * .5F); }
float PetrickEffect::high() const { return std::max(width_ - margin, width_ * .5F); }
void PetrickEffect::configure(EffectConfig config) {
    config.normalize();
    config_ = config;
    if (!config_.enabled) clear();
}
void PetrickEffect::resize(float w, float h) {
    if (w == width_ && h == height_) return;
    const bool first = width_ <= 0 || height_ <= 0;
    if (!first && w > 0) {
        const float k = w / width_;
        x_ *= k; target_ *= k; cabbage_.x *= k;
        for (auto& b : bunnies_) b.x *= k;
    }
    width_ = w; height_ = h;
    if (first) x_ = target_ = w * .78F;
    x_ = std::clamp(x_, low(), high());
    target_ = std::clamp(target_, low(), high());
    cabbage_.x = std::clamp(cabbage_.x, std::min(cabbageRadius, w * .5F), std::max(w - cabbageRadius, w * .5F));
}
void PetrickEffect::clear() {
    weather_.clear();
    frame_.overlay.clear();
    bunnies_.clear(); crumbs_.clear(); hearts_.clear();
    cabbage_ = {};
    mode_ = Mode::Sit;
    time_ = hop_ = lift_ = modeAge_ = blink_ = cooldown_ = startle_ = crumbWait_ = 0;
    rest_ = 3; nextBlink_ = 2; regrow_ = 1.5F;
    tracked_ = false;
}
void PetrickEffect::setMode(Mode mode) {
    if (mode == mode_) return;
    mode_ = mode;
    modeAge_ = 0;
    if (mode == Mode::Sit) { rest_ = range(3, 8); hop_ = lift_ = 0; }
    if (mode == Mode::Hop)
        for (int i = 0; i < 6; ++i) { target_ = range(low(), high()); if (std::abs(target_ - x_) > 70) break; }
}
void PetrickEffect::spawnCabbage() {
    const float lo = std::min(cabbageRadius + 30, width_ * .5F), hi = std::max(width_ - cabbageRadius - 30, width_ * .5F);
    float x = range(lo, hi);
    for (int i = 0; i < 8 && std::abs(x - x_) < std::min(220.F, width_ * .35F); ++i) x = range(lo, hi);
    // It drops in and rolls away from him, so there is something to chase.
    cabbage_ = {true, x, maxLift, (x >= x_ ? 1.F : -1.F) * range(90, 190), 0, 0, 0};
    for (int i = 0; i < 8; ++i)
        crumbs_.push_back({{x + range(-9, 9), ground() - maxLift - range(4, 14)}, {range(-60, 60), range(-60, -10)}, 0, i % 2 == 0});
}
void PetrickEffect::moveCabbage(float dt, CursorSample cursor, Vec2 velocity) {
    auto& c = cabbage_;
    if (!c.present || mode_ == Mode::Eat) return;
    c.age += dt;
    if (cursor.inside && std::hypot(velocity.x, velocity.y) > 60) { // A flick of the cursor rolls it, like the cat's yarn.
        const float dx = c.x - cursor.position.x, dy = ground() - c.lift - cabbageRadius - cursor.position.y;
        if (dx * dx + dy * dy < 22 * 22) {
            c.vx = std::clamp(c.vx + velocity.x * .4F, -380.F, 380.F);
            c.vy = std::max(c.vy, std::min(150.F, 60 + std::abs(velocity.y) * .2F));
        }
    }
    c.vy -= 760 * dt;
    c.lift += c.vy * dt;
    if (c.lift <= 0) {
        c.lift = 0;
        c.vy = c.vy < -60 ? -c.vy * .38F : 0;
        c.vx *= std::exp(-dt * .9F);
        if (std::abs(c.vx) < 4) c.vx = 0;
    }
    if (c.lift > maxLift) { c.lift = maxLift; c.vy = std::min(c.vy, 0.F); }
    c.x += c.vx * dt;
    const float left = std::min(cabbageRadius, width_ * .5F), right = std::max(width_ - cabbageRadius, width_ * .5F);
    if (c.x < left) { c.x = left; c.vx = std::abs(c.vx) * .6F; }
    if (c.x > right) { c.x = right; c.vx = -std::abs(c.vx) * .6F; }
    c.turn += c.vx * dt / cabbageRadius;
}
void PetrickEffect::think(float dt) {
    modeAge_ += dt;
    nextBlink_ -= dt;
    if (nextBlink_ <= 0) { blink_ = .16F; nextBlink_ = range(2, 5); }
    blink_ = std::max(0.F, blink_ - dt);
    startle_ = std::max(0.F, startle_ - dt);
    if (cabbage_.present && cabbage_.age > .4F && mode_ != Mode::Chase && mode_ != Mode::Eat) setMode(Mode::Chase);
    const auto travel = [&](float goal, float speed, float height) {
        const float left = goal - x_;
        if (std::abs(left) > 1) facing_ = left > 0 ? 1.F : -1.F;
        hop_ += dt * speed / (speed > 80 ? 46.F : 22.F);
        const float phase = fraction(hop_);
        // Slow on the push-off, fast in the air.
        const float move = speed * dt * (phase < .25F ? .4F : 1.2F);
        x_ = std::clamp(std::abs(left) <= move ? goal : x_ + (left > 0 ? move : -move), low(), high());
        lift_ = phase < .25F ? 0 : std::sin((phase - .25F) / .75F * 3.1416F) * height;
    };
    switch (mode_) {
    case Mode::Sit:
        lift_ = startle_ > 0 ? std::sin(startle_ / .35F * 3.1416F) * 6 : 0;
        if (modeAge_ > rest_) {
            if (range(0, 1) < .3F) { facing_ = -facing_; rest_ = modeAge_ + range(2, 5); } // Looks around.
            else setMode(Mode::Hop);
        }
        break;
    case Mode::Hop:
        travel(target_, hopSpeed, 5);
        if (std::abs(target_ - x_) < 1) setMode(Mode::Sit);
        break;
    case Mode::Chase: {
        if (!cabbage_.present) { setMode(Mode::Sit); break; }
        const float side = cabbage_.x >= x_ ? 1.F : -1.F;
        float goal = cabbage_.x - side * reach;
        if (goal < low() || goal > high()) goal = cabbage_.x + side * reach; // Against a wall he comes from the open side.
        travel(goal, runSpeed, 8);
        if ((std::abs(goal - x_) < 4 || std::abs(cabbage_.x - x_) < reach + 4) && cabbage_.lift < 6) {
            facing_ = cabbage_.x >= x_ ? 1.F : -1.F;
            cabbage_.vx = cabbage_.vy = cabbage_.lift = 0;
            crumbWait_ = .3F;
            setMode(Mode::Eat);
        }
        break;
    }
    case Mode::Eat: {
        lift_ = 0;
        const float mouth = x_ + facing_ * reach, gap = mouth - cabbage_.x;
        cabbage_.x += std::clamp(gap, -60 * dt, 60 * dt); // Pulls it close.
        crumbWait_ -= dt;
        if (crumbWait_ <= 0 && crumbs_.size() < 24) {
            crumbWait_ = range(.08F, .18F);
            crumbs_.push_back({{x_ + facing_ * (reach - 8), ground() - range(8, 14)}, {facing_ * range(-20, 70), range(-90, -30)}, 0, range(0, 1) < .4F});
        }
        if (modeAge_ >= eatSeconds) { // All gone; the next one grows in five seconds.
            cabbage_.present = false;
            regrow_ = regrowSeconds;
            for (int i = 0; i < 2; ++i) hearts_.push_back({{x_ + range(-8, 8), ground() - 30}, -float(i) * .35F, range(-6, 6)});
            setMode(Mode::Sit);
            rest_ = range(3, 6);
        }
        break;
    }
    }
}
bool PetrickEffect::pressed(Vec2 p) {
    if (!pressable()) return false;
    const float middle = x_ + facing_ * 2, top = ground() - snowFooting_ - 42.F - lift_;
    if (std::abs(p.x - middle) > 20 || p.y < top || p.y > ground() - snowFooting_ + 2.F) return false;
    const int count = std::uniform_int_distribution<int>(2, maxBunnies)(rng_);
    const float first = range(0, 1) < .5F ? -1.F : 1.F;
    for (int i = 0; i < count; ++i) {
        // Both ways first; a third one follows one of them at its own pace.
        const float side = i == 0 ? first : i == 1 ? -first : (range(0, 1) < .5F ? -1.F : 1.F);
        bunnies_.push_back({x_ + side * 6, side * bunnySpeed * range(.75F, 1.2F), range(0, 1)});
    }
    cooldown_ = litterSeconds;
    if (mode_ == Mode::Hop) setMode(Mode::Sit);
    if (mode_ == Mode::Sit) startle_ = .35F;
    return true;
}
void PetrickEffect::advance(float seconds, CursorSample cursor) {
    if (!needsAnimation()) { clear(); return; }
    const float dt = std::clamp(std::isfinite(seconds) ? seconds : 0.F, 0.F, .1F);
    if (!config_.interaction || !std::isfinite(cursor.position.x) || !std::isfinite(cursor.position.y)) cursor.inside = false;
    time_ += dt;
    cooldown_ = std::max(0.F, cooldown_ - dt);
    Vec2 velocity{};
    if (cursor.inside && tracked_ && dt > 0)
        velocity = {std::clamp((cursor.position.x - previous_.x) / dt, -2200.F, 2200.F), std::clamp((cursor.position.y - previous_.y) / dt, -2200.F, 2200.F)};
    previous_ = cursor.position;
    tracked_ = cursor.inside;
    if (!cabbage_.present && (regrow_ -= dt) <= 0) spawnCabbage();
    moveCabbage(dt, cursor, velocity);
    const float before = x_;
    if (!weather_.carried()) think(dt);
    if (const auto land = weather_.advance(dt, {x_, ground() - 15.F - lift_}, width_, ground(), std::abs(x_ - before) > dt * 13.F)) {
        x_ = std::clamp(*land, low(), high());
        lift_ = 0;
        setMode(Mode::Sit);
    }
    for (auto& b : bunnies_) { b.x += b.vx * dt; b.phase += dt * 4.5F; }
    std::erase_if(bunnies_, [this](const Bunny& b) { return b.x < -24 || b.x > width_ + 24; }); // Gone behind the edge.
    const float top = ground() - edgeStrip + 4;
    for (auto& c : crumbs_) {
        c.age += dt;
        c.velocity.y += 420 * dt;
        c.point = {c.point.x + c.velocity.x * dt, std::clamp(c.point.y + c.velocity.y * dt, top, ground() - 2)};
        if (c.point.y >= ground() - 2) c.velocity = {}; // Lands and stays put while it fades.
    }
    std::erase_if(crumbs_, [](const Crumb& c) { return c.age > .7F; });
    for (auto& h : hearts_) { h.age += dt; h.point.y = std::max(h.point.y - 13 * dt, ground() - edgeStrip + 14); h.point.x += h.drift * dt; }
    std::erase_if(hearts_, [](const Heart& h) { return h.age > 1.4F; });
    draw();
}
std::optional<Vec2> PetrickEffect::petFeet() const {
    if (weather_.carried() || lift_ > 3.F) return {};
    return Vec2{x_, ground() - snowFooting_};
}
void PetrickEffect::batNearbyCabbage(Vec2 catFeet) {
    if (!cabbage_.present || mode_ == Mode::Eat || std::abs(cabbage_.x - catFeet.x) > 48.F) return;
    cabbage_.vx = cabbage_.x < catFeet.x ? -125.F : 125.F;
    cabbage_.vy = 95.F;
    setMode(Mode::Chase);
}
void PetrickEffect::greetPet(float side) {
    if (mode_ != Mode::Sit) return;
    facing_ = side;
    startle_ = .3F;
}
void PetrickEffect::draw() {
    frame_.overlay.clear();
    PixelCanvas canvas(frame_.overlay);
    const float floor = ground();
    if (cabbage_.present) {
        const bool eating = mode_ == Mode::Eat;
        const auto bites = eating ? std::min<std::size_t>(3, std::size_t(modeAge_ / (eatSeconds / 4))) : 0;
        // Rolling flips it over; while he eats, the bitten side faces him.
        const bool flip = eating ? facing_ > 0 : int(std::floor(cabbage_.turn * .8F)) % 2 != 0;
        canvas.sprite(*stages[bites], leaves, cabbage_.x, floor - std::round(cabbage_.lift), flip);
    }
    const PixelArt* pose = &art::hareSit;
    switch (mode_) {
    case Mode::Sit: pose = blink_ > 0 ? &art::hareBlink : &art::hareSit; break;
    case Mode::Hop:
    case Mode::Chase: pose = fraction(hop_) < .25F ? &art::hareHopA : &art::hareHopB; break;
    case Mode::Eat: pose = int(modeAge_ * 7) % 2 ? &art::hareNibbleB : &art::hareNibbleA; break;
    }
    const auto body = weather_.pose({x_, floor - snowFooting_ - 15.F - std::round(lift_)});
    const float bottom = body.point.y + 15.F;
    const float spriteX = body.point.x + facing_ * (float(pose->width) - rear);
    if (body.opacity > 0)
        canvas.sprite(*pose, coat, spriteX, bottom, facing_ < 0, body.opacity);
    weather_.drawFlakes(canvas);
    const float crown = mode_ == Mode::Sit ? 16.F : 10.F; // The top of the head, below the ears.
    weather_.drawAccessory(canvas, {spriteX + facing_ * 4.F, bottom - 2.F * pose->height + crown},
                           {spriteX, body.point.y}, facing_, float(pose->width));
    for (const auto& c : crumbs_)
        canvas.dot(c.point.x, c.point.y, c.light ? 0xd7f0a0 : 0x4f9a3a, std::min(1.F, (.7F - c.age) * 4));
    for (const auto& b : bunnies_) {
        const float phase = fraction(b.phase);
        canvas.sprite(phase < .5F ? art::bunnyA : art::bunnyB, coat, b.x, floor - std::round(std::abs(std::sin(phase * 3.1416F)) * 5), b.vx < 0);
    }
    for (const auto& h : hearts_)
        if (h.age >= 0) canvas.sprite(art::heart, hearts, h.point.x, h.point.y, false, std::min(1.F, (1.4F - h.age) * 2));
}
}
