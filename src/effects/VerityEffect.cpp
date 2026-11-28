#include "effects/VerityEffect.h"
#include "effects/VerityQuiz.h"
#include <numbers>

namespace te {
namespace {
constexpr float windupSeconds = .22F, chaseSeconds = 2.25F, settleSeconds = .55F, followSeconds = 8.F;
constexpr float sparkLifetime = .65F, hitRadius = 20.F, gravity = 1100.F;
constexpr float tau = 2.F * std::numbers::pi_v<float>;
constexpr int body = 15; // Diameter of the ball in art pixels.

float squaredDistance(Vec2 a, Vec2 b) {
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

// The ball is lit from the upper left, like every hero of TFX; the light stays put while it rolls.
struct Ramp { std::uint32_t outline, deep, shade, base, light, shine, cheek; };
constexpr Ramp sunny{0x3a2a12, 0xb5791e, 0xe3a52c, 0xf8d84e, 0xffec8c, 0xfffcef, 0xf29a5c};
constexpr Ramp furious{0x3c1210, 0x8f2620, 0xcc3b2c, 0xf0603e, 0xff9877, 0xffe4da, 0xb52a22};
constexpr std::uint32_t ink = 0x2b1d16, teeth = 0xfffcef, tongue = 0xe2585a;

// Faces are a few dots around the centre of the ball, in art pixels. They turn with the ball,
// so the outline of the ball itself never breaks.
struct Dot { signed char x, y; char key; };
constexpr Dot smileFace[] = {
    {-3, -3, 'K'}, {-3, -2, 'K'}, {3, -3, 'K'}, {3, -2, 'K'}, {-5, 0, 'c'}, {5, 0, 'c'},
    {-3, 1, 'K'}, {-2, 2, 'K'}, {-1, 2, 'K'}, {0, 2, 'K'}, {1, 2, 'K'}, {2, 2, 'K'}, {3, 1, 'K'}};
constexpr Dot blinkFace[] = {
    {-4, -2, 'K'}, {-3, -2, 'K'}, {-2, -2, 'K'}, {2, -2, 'K'}, {3, -2, 'K'}, {4, -2, 'K'}, {-5, 0, 'c'}, {5, 0, 'c'},
    {-3, 1, 'K'}, {-2, 2, 'K'}, {-1, 2, 'K'}, {0, 2, 'K'}, {1, 2, 'K'}, {2, 2, 'K'}, {3, 1, 'K'}};
constexpr Dot grinFace[] = {
    {-4, -2, 'K'}, {-3, -3, 'K'}, {-2, -2, 'K'}, {2, -2, 'K'}, {3, -3, 'K'}, {4, -2, 'K'}, {-5, 0, 'c'}, {5, 0, 'c'},
    {-3, 1, 'K'}, {-2, 1, 'K'}, {-1, 1, 'K'}, {0, 1, 'K'}, {1, 1, 'K'}, {2, 1, 'K'}, {3, 1, 'K'},
    {-3, 2, 'K'}, {-2, 2, 'w'}, {-1, 2, 'w'}, {0, 2, 'w'}, {1, 2, 'w'}, {2, 2, 'w'}, {3, 2, 'K'},
    {-2, 3, 'K'}, {-1, 3, 'r'}, {0, 3, 'r'}, {1, 3, 'r'}, {2, 3, 'K'}, {-1, 4, 'K'}, {0, 4, 'K'}, {1, 4, 'K'}};
constexpr Dot angryFace[] = {
    {-4, -5, 'K'}, {-3, -4, 'K'}, {-2, -4, 'K'}, {4, -5, 'K'}, {3, -4, 'K'}, {2, -4, 'K'},
    {-3, -2, 'K'}, {-3, -1, 'K'}, {3, -2, 'K'}, {3, -1, 'K'},
    {-2, 2, 'K'}, {-1, 2, 'K'}, {0, 2, 'K'}, {1, 2, 'K'}, {2, 2, 'K'},
    {-3, 3, 'K'}, {-2, 3, 'w'}, {-1, 3, 'w'}, {0, 3, 'K'}, {1, 3, 'w'}, {2, 3, 'w'}, {3, 3, 'K'},
    {-2, 4, 'K'}, {-1, 4, 'K'}, {0, 4, 'K'}, {1, 4, 'K'}, {2, 4, 'K'}};
constexpr Dot dizzyFace[] = {
    {-4, -3, 'K'}, {-2, -3, 'K'}, {-3, -2, 'K'}, {-4, -1, 'K'}, {-2, -1, 'K'},
    {2, -3, 'K'}, {4, -3, 'K'}, {3, -2, 'K'}, {2, -1, 'K'}, {4, -1, 'K'},
    {-2, 2, 'K'}, {-1, 1, 'K'}, {0, 2, 'K'}, {1, 1, 'K'}, {2, 2, 'K'}};

constexpr PixelArt askBubble{9, 10,
    ".KKKKKKK."
    "KwwwwwwwK"
    "KwwKKKwwK"
    "KwwwwKwwK"
    "KwwwKKwwK"
    "KwwwKwwwK"
    "KwwwwwwwK"
    "KwwwKwwwK"
    ".KKKKKKK."
    ".KK......"};
constexpr PixelArt cheerBubble{9, 10,
    ".KKKKKKK."
    "KwwwwwwwK"
    "KwwwKwwwK"
    "KwwwKwwwK"
    "KwwwKwwwK"
    "KwwwKwwwK"
    "KwwwwwwwK"
    "KwwwKwwwK"
    ".KKKKKKK."
    ".KK......"};
constexpr PixelArt angerMark{5, 5,
    ".r.r."
    "rR.Rr"
    "....."
    "rR.Rr"
    ".r.r."};
constexpr Tint bubbleInk[] = {{'K', ink}, {'w', 0xfffcef}, {'r', 0xff4a3d}, {'R', 0xb51f1f}};

// Paints the ball row by row: a crisp ellipse with its own outline and shading, then the face.
void drawBall(PixelCanvas& canvas, Vec2 bottom, int width, int height, const Ramp& ramp,
              std::span<const Dot> face, float look, float turn, float alpha) {
    constexpr int most = 24;
    width = std::clamp(width, 1, most);
    height = std::clamp(height, 1, most);
    std::array<std::uint32_t, most * most> colour{};
    std::array<char, most * most> part{}; // 0 outside, 'o' outline, 'i' inside.
    const float a = width * .5F, b = height * .5F, cx = (width - 1) * .5F, cy = (height - 1) * .5F;
    const auto inside = [&](int i, int j) {
        if (i < 0 || j < 0 || i >= width || j >= height) return false;
        const float nx = (i - cx) / a, ny = (j - cy) / b;
        return nx * nx + ny * ny <= 1.02F;
    };
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            if (!inside(i, j)) continue;
            const bool edge = !inside(i - 1, j) || !inside(i + 1, j) || !inside(i, j - 1) || !inside(i, j + 1);
            const std::size_t at = std::size_t(j * most + i);
            part[at] = edge ? 'o' : 'i';
            if (edge) { colour[at] = ramp.outline; continue; }
            const float nx = (i - cx) / a, ny = (j - cy) / b;
            const float nz = std::sqrt(std::max(0.F, 1.F - nx * nx - ny * ny));
            const float light = -.45F * nx - .6F * ny + .66F * nz;
            const float spot = std::hypot(nx + .56F, ny + .56F); // A small round gleam.
            colour[at] = spot < .15F ? ramp.shine : spot < .32F ? ramp.light : light > .02F ? ramp.base
                : light > -.38F ? ramp.shade : ramp.deep;
        }
    }
    if (width >= 9 && height >= 9) {
        constexpr float step = std::numbers::pi_v<float> / 4.F;
        const float frame = std::round(turn / step) * step;
        const float sx = a / 7.5F, sy = b / 7.5F, cosine = std::cos(frame), sine = std::sin(frame);
        for (const auto& dot : face) {
            // Turning the face sideways moves features over the curve of the ball.
            const float theta = look + float(dot.x) / 7.F;
            if (std::cos(theta) < .25F) continue;
            const float px = 7.F * std::sin(theta) * sx, py = float(dot.y) * sy;
            const int i = int(std::lround(cx + px * cosine - py * sine));
            const int j = int(std::lround(cy + px * sine + py * cosine));
            if (i < 0 || j < 0 || i >= width || j >= height || part[std::size_t(j * most + i)] != 'i') continue;
            colour[std::size_t(j * most + i)] = dot.key == 'c' ? ramp.cheek : dot.key == 'w' ? teeth : dot.key == 'r' ? tongue : ink;
        }
    }
    const float left = bottom.x - width * PixelCanvas::pixel * .5F, top = bottom.y - height * PixelCanvas::pixel;
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width;) {
            const std::size_t at = std::size_t(j * most + i);
            if (!part[at]) { ++i; continue; }
            int end = i + 1;
            while (end < width && part[std::size_t(j * most + end)] && colour[std::size_t(j * most + end)] == colour[at]) ++end;
            canvas.rect(left + i * PixelCanvas::pixel, top + j * PixelCanvas::pixel, (end - i) * PixelCanvas::pixel,
                        PixelCanvas::pixel, colour[at], alpha);
            i = end;
        }
    }
}
}

void VerityEffect::configure(EffectConfig config) {
    config.normalize();
    if (config.verityIdleSeconds != config_.verityIdleSeconds) resetCursor();
    if (config.verityQuestionSeconds != config_.verityQuestionSeconds) quizAge_ = 0;
    config_ = config;
    if (!config_.enabled) clear();
    else if (!config_.interaction) {
        resetCursor();
        if (mode_ == Mode::Windup || mode_ == Mode::Chase || mode_ == Mode::Follow || mode_ == Mode::Angry)
            enter(Mode::Return);
        dropQuestion();
    }
    if (!config_.verityQuiz) dropQuestion();
}

void VerityEffect::resize(float width, float height) {
    const bool first = width_ <= 0 || height_ <= 0;
    width_ = std::max(width, 0.F);
    height_ = std::max(height, 0.F);
    if (first) x_ = width_ * .35F;
    roll(0);
    lift_ = std::clamp(lift_, 0.F, std::max(0.F, ground() - radius));
    resetCursor();
    draw();
}

void VerityEffect::resetCursor() {
    tracking_ = idleUsed_ = hoverUsed_ = false;
    idle_ = hover_ = 0;
}

void VerityEffect::clear() {
    resetCursor();
    dressing_.clear();
    enter(Mode::Calm);
    time_ = cooldown_ = lift_ = sparkWait_ = 0;
    vx_ = vy_ = turn_ = spin_ = look_ = lookGoal_ = lookTime_ = 0;
    squash_ = squashSpeed_ = squashGoal_ = dizzy_ = 0;
    hopWait_ = 1.F;
    scale_ = 1.F;
    pullWait_ = 0;
    quizAge_ = responseAge_ = glow_ = 0;
    question_ = -1;
    direction_ = 1;
    x_ = width_ * .35F;
    nextSpark_ = 0;
    sparks_ = {};
    frame_.overlay.clear();
}

bool VerityEffect::needsAnimation() const {
    return config_.enabled && width_ > 0 && height_ > 0;
}

void VerityEffect::enter(Mode mode) {
    mode_ = mode;
    phase_ = 0;
}

void VerityEffect::trackCursor(float dt, CursorSample cursor) {
    if (!cursor.inside) {
        resetCursor();
        return;
    }
    if (!tracking_ || squaredDistance(cursor.position, anchor_) > 4.F) {
        tracking_ = true;
        anchor_ = cursor.position;
        idle_ = 0;
        idleUsed_ = false;
    } else {
        idle_ += dt;
    }
    if (squaredDistance(cursor.position, faceCenter()) <= hitRadius * hitRadius) {
        hover_ += dt;
    } else {
        hover_ = 0;
        hoverUsed_ = false;
    }
    if (mode_ == Mode::Windup || mode_ == Mode::Chase) target_ = cursor.position.x;
    if (mode_ == Mode::Calm && question_ < 0 && cooldown_ <= 0 &&
        ((!hoverUsed_ && hover_ >= hoverSeconds) || (!idleUsed_ && idle_ >= float(config_.verityIdleSeconds)))) {
        target_ = cursor.position.x;
        if (std::abs(target_ - x_) > 2.F) direction_ = target_ > x_ ? 1.F : -1.F;
        idleUsed_ = true;
        hoverUsed_ = hover_ > 0;
        hover_ = 0;
        enter(Mode::Windup);
    }
}

// Moves along the edge and bounces off the sides of the window; returns the distance travelled.
float VerityEffect::roll(float delta) {
    const float margin = std::min(radius + 4.F, width_ * .5F);
    const float right = std::max(margin, width_ - margin);
    const float before = x_;
    const float next = x_ + delta;
    if (next < margin || next > right) {
        direction_ = next < margin ? 1.F : -1.F;
        vx_ = direction_ * std::abs(vx_) * .5F;
    }
    x_ = std::clamp(next, margin, right);
    return x_ - before;
}

void VerityEffect::emitSpark(Vec2 point, Vec2 velocity, bool bright) {
    sparks_[nextSpark_] = {point, velocity, 0.F, bright};
    nextSpark_ = (nextSpark_ + 1) % sparks_.size();
}

std::optional<Vec2> VerityEffect::petFeet() const {
    if (lift_ > 3.F || mode_ == Mode::Pull || mode_ == Mode::Fall) return {};
    return Vec2{x_, ground() + radius};
}

void VerityEffect::greetPet(float side) {
    if (mode_ != Mode::Calm || question_ >= 0 || !grounded()) return;
    direction_ = side;
    lookGoal_ = side * .7F;
    lookTime_ = 1.F;
    glow_ = .8F;
    vy_ = 150.F;
    squashSpeed_ -= 5.F;
    burst(faceCenter(), false);
}

void VerityEffect::setWeather(std::optional<EffectKind> weather, Vec2 hole, float range, float strength) {
    range_ = range;
    strength_ = strength;
    dressing_.set(weather, hole);
    if (weather_ != weather) {
        pullWait_ = 0;
        if (mode_ == Mode::Pull || mode_ == Mode::Fall) {
            scale_ = 1.F;
            enter(Mode::Return);
        }
    }
    weather_ = weather;
    hole_ = hole;
}

void VerityEffect::updateQuiz(float dt) {
    if (question_ >= 0) {
        // The clock runs only while the question can be seen, that is while Telegram is in front.
        if (quizAvailable_) responseAge_ += dt;
        if (responseAge_ >= answerSeconds) answer(-1);
    } else if (quizAvailable_ && config_.interaction && config_.verityQuiz && mode_ == Mode::Calm) {
        quizAge_ += dt;
        if (quizAge_ >= float(config_.verityQuestionSeconds)) {
            constexpr int count = int(std::size(verityQuestions));
            const int step = std::uniform_int_distribution<int>(1, count - 1)(rng_);
            lastQuestion_ = question_ = (lastQuestion_ + step + count) % count;
            responseAge_ = 0;
        }
    }
}

void VerityEffect::dropQuestion() {
    question_ = -1;
    quizAge_ = responseAge_ = 0;
}

void VerityEffect::answer(int choice) {
    if (question_ < 0) return;
    const auto& question = verityQuestions[question_];
    question_ = -1;
    quizAge_ = 0;
    const bool wrong = choice != question.correct;
    burst(faceCenter(), wrong);
    glow_ = wrong ? 1.25F : 1.F;
    if (wrong) {
        angerDuration_ = float(std::uniform_int_distribution<int>(15, 30)(rng_));
        pursuit_ = faceCenter();
        enter(Mode::Angry);
    } else if (grounded()) {
        vy_ = 230.F; // A happy hop.
        squashSpeed_ -= 7.F;
    }
    draw();
}

void VerityEffect::burst(Vec2 center, bool hot) {
    for (int i = 0; i < 12; ++i) {
        const float angle = float(i) * std::numbers::pi_v<float> / 6.F;
        const float speed = i % 2 ? 40.F : 80.F;
        emitSpark(center, {std::cos(angle) * speed, std::sin(angle) * speed}, true);
    }
    if (hot) sparkWait_ = 0;
}

// Gravity, bounces that squash the ball, friction and rolling on the ground.
void VerityEffect::bounce(float dt, float friction) {
    vy_ -= gravity * dt;
    lift_ += vy_ * dt;
    if (lift_ <= 0.F) {
        lift_ = 0.F;
        if (vy_ < 0.F) {
            const float impact = -vy_;
            squashSpeed_ += impact * .022F;
            vy_ = impact > 140.F ? impact * .42F : 0.F;
        }
    }
    const float moved = roll(vx_ * dt);
    if (grounded()) {
        vx_ *= std::exp(-friction * dt);
        turn_ += moved / radius;
        spin_ = vx_ / radius;
    } else {
        turn_ += spin_ * dt;
    }
}

// A springy flight to a point: it overshoots a little and leans into the motion.
void VerityEffect::fly(Vec2 goal, float stiffness, float topSpeed, float dt) {
    const float damping = 2.F * std::sqrt(stiffness) * .85F;
    const float goalLift = ground() - goal.y;
    vx_ += ((goal.x - x_) * stiffness - vx_ * damping) * dt;
    vy_ += ((goalLift - lift_) * stiffness - vy_ * damping) * dt;
    const float speed = std::hypot(vx_, vy_);
    if (speed > topSpeed) { vx_ *= topSpeed / speed; vy_ *= topSpeed / speed; }
    roll(vx_ * dt);
    lift_ = std::clamp(lift_ + vy_ * dt, 0.F, std::max(0.F, ground() - radius));
    turn_ = std::remainder(turn_, tau);
    turn_ += (std::clamp(vx_ / 900.F, -.3F, .3F) - turn_) * std::min(1.F, dt * 10.F);
    spin_ = 0;
    lookGoal_ = std::clamp(vx_ / 400.F, -.5F, .5F);
    squashGoal_ = std::clamp((std::abs(vx_) - std::abs(vy_)) / 1100.F, -.55F, .55F);
}

// Rolls a little until the face looks at the viewer again.
void VerityEffect::faceFront(float dt) {
    turn_ = std::remainder(turn_, tau);
    const float gap = -turn_ * radius;
    const float moved = roll(std::clamp(gap, -36.F * dt, 36.F * dt));
    turn_ += moved / radius;
}

void VerityEffect::calm(float dt) {
    if (question_ >= 0) {
        // Waits for the answer, hopping in place with impatience.
        lookGoal_ = 0;
        hopWait_ -= dt;
        if (grounded() && hopWait_ <= 0) {
            vy_ = 120.F;
            vx_ = 0;
            squashSpeed_ -= 5.F;
            hopWait_ = std::max(.45F, 1.3F - responseAge_ / VerityEffect::answerSeconds); // Faster as time runs out.
        }
        bounce(dt, 30.F);
        if (grounded()) faceFront(dt);
        return;
    }
    const float pace = weather_ == EffectKind::Rain ? 1.3F : weather_ == EffectKind::Snow ? .8F : 1.F;
    const auto range = [this](float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng_); };
    hopWait_ -= dt;
    lookTime_ -= dt;
    if (lookTime_ <= 0) lookGoal_ = 0;
    if (grounded() && hopWait_ <= 0) {
        const float pick = range(0.F, 1.F);
        if (pick < .2F) {
            lookGoal_ = (pick < .1F ? -1.F : 1.F) * .75F; // Looks around.
            lookTime_ = .9F;
            hopWait_ = range(1.1F, 1.8F);
        } else {
            if (x_ < radius + 60.F) direction_ = 1;
            else if (x_ > width_ - radius - 60.F) direction_ = -1;
            else if (pick > .9F) direction_ = -direction_;
            vy_ = range(200.F, 260.F);
            vx_ = direction_ * range(55.F, 90.F) * pace;
            squashSpeed_ -= 7.F; // Stretches on take-off.
            hopWait_ = range(.9F, 2.2F) / pace;
            lookGoal_ = direction_ * .3F;
            lookTime_ = .6F;
        }
    }
    const bool airborne = !grounded();
    bounce(dt, 9.F);
    if (airborne && grounded()) vx_ = 0; // Lands softly instead of sliding on.
    if (grounded() && std::abs(vx_) < 10.F) faceFront(dt);
}

bool VerityEffect::pressed(Vec2 position) {
    if (!pressable() || !(squaredDistance(position, faceCenter()) <= hitRadius * hitRadius)) return false;
    burst(faceCenter(), false);
    idleUsed_ = hoverUsed_ = true;
    sparkWait_ = 0;
    squashSpeed_ -= 6.F;
    enter(Mode::Follow);
    draw();
    return true;
}

void VerityEffect::advance(float seconds, CursorSample cursor) {
    if (!needsAnimation()) return;
    const float dt = std::isfinite(seconds) ? std::clamp(seconds, 0.F, .1F) : 0.F;
    cursor.inside = cursor.inside && config_.interaction &&
        std::isfinite(cursor.position.x) && std::isfinite(cursor.position.y);
    if (dt > 0) trackCursor(dt, cursor);
    updateQuiz(dt);
    glow_ = std::max(0.F, glow_ - dt);
    dizzy_ = std::max(0.F, dizzy_ - dt);
    if (weather_ == EffectKind::BlackHole && mode_ == Mode::Calm && question_ < 0) {
        pullWait_ -= dt;
        if (width_ >= 120.F && x_ >= width_ * (1.F - range_) && pullWait_ <= 0) enter(Mode::Pull);
    }
    phase_ += dt;
    time_ = std::fmod(time_ + dt, 42.F);
    cooldown_ = std::max(0.F, cooldown_ - dt);
    sparkWait_ -= dt;
    for (auto& spark : sparks_) spark.age = std::min(spark.age + dt, sparkLifetime);
    squashGoal_ = 0;

    const auto before = faceCenter();
    switch (mode_) {
    case Mode::Calm:
        calm(dt);
        break;
    case Mode::Windup:
        squashGoal_ = .7F; // Crouches before the dash.
        lookGoal_ = direction_ * .5F;
        bounce(dt, 10.F);
        if (phase_ >= windupSeconds) {
            enter(Mode::Chase);
            sparkWait_ = 0;
            vx_ = direction_ * 120.F;
            vy_ = 150.F;
            squashSpeed_ -= 9.F;
            hopWait_ = .3F;
        }
        break;
    case Mode::Chase: {
        const float distance = target_ - x_;
        if (cursor.inside && std::abs(distance) > 24.F) direction_ = distance > 0 ? 1.F : -1.F;
        const float speed = cursor.inside && std::abs(distance) < 20.F ? 30.F : 260.F;
        hopWait_ -= dt;
        if (grounded()) {
            vx_ += std::clamp(direction_ * speed - vx_, -900.F * dt, 900.F * dt);
            if (hopWait_ <= 0) { vy_ = 110.F; hopWait_ = .32F; }
        }
        lookGoal_ = 0; // Rolling turns the whole face.
        bounce(dt, 0.F);
        if (phase_ >= chaseSeconds) enter(Mode::Settle);
        break;
    }
    case Mode::Settle:
        bounce(dt, 7.F);
        if (grounded() && std::abs(vx_) < 12.F) faceFront(dt);
        if (phase_ >= settleSeconds && grounded()) {
            enter(Mode::Calm);
            cooldown_ = 5.F;
            hopWait_ = 1.2F;
        }
        break;
    case Mode::Follow: {
        if (!cursor.inside || phase_ >= followSeconds) { enter(Mode::Return); break; }
        const float top = std::min(radius + 8.F, ground());
        fly({cursor.position.x, std::clamp(cursor.position.y - 22.F, top, ground())}, 38.F, 620.F, dt);
        break;
    }
    case Mode::Angry: {
        if (phase_ >= angerDuration_) { enter(Mode::Return); break; }
        const float top = std::min(radius + 8.F, ground());
        if (cursor.inside) pursuit_ = {cursor.position.x, std::clamp(cursor.position.y - 17.F, top, ground())};
        const float dash = std::max(0.F, std::sin(phase_ * 9.F)); // Lunges in bursts.
        fly(pursuit_, 60.F + 90.F * dash, 780.F + 500.F * dash, dt);
        break;
    }
    case Mode::Pull: {
        const Vec2 goal{hole_.x, std::min(hole_.y, ground())};
        const float dx = goal.x - x_, dy = goal.y - faceCenter().y;
        const float span = std::max(1.F, std::hypot(dx, dy));
        const float step = std::min(1.F, dt * (255.F + phase_ * 300.F) * strength_ / span);
        roll(dx * step);
        lift_ -= dy * step;
        vx_ = vy_ = 0;
        turn_ += dt * (5.F + phase_ * 6.F); // Spins into the hole.
        scale_ = std::clamp(std::sqrt(squaredDistance(faceCenter(), hole_)) / 115.F, .18F, 1.F);
        if (squaredDistance(faceCenter(), hole_) < 28.F * 28.F || phase_ > 12.F / strength_) {
            burst(faceCenter(), false);
            enter(Mode::Fall);
            x_ = std::min(50.F, width_ * .35F);
            roll(0);
            lift_ = std::max(0.F, ground() - 25.F);
            vx_ = 40.F;
            vy_ = 0;
        }
        break;
    }
    case Mode::Fall:
        if (phase_ < .42F) break;
        scale_ = 1.F;
        bounce(dt, 2.F);
        if (grounded() && vy_ == 0) {
            burst(faceCenter(), false);
            pullWait_ = std::uniform_real_distribution<float>(12.F, 18.F)(rng_);
            dizzy_ = 1.6F;
            enter(Mode::Settle);
        }
        break;
    case Mode::Return:
        bounce(dt, 1.5F);
        if (grounded() && vy_ == 0) enter(Mode::Settle);
        break;
    }
    look_ += (lookGoal_ - look_) * std::min(1.F, dt * 9.F);
    squashSpeed_ += ((squashGoal_ - squash_) * 320.F - squashSpeed_ * 15.F) * dt;
    squash_ = std::clamp(squash_ + squashSpeed_ * dt, -1.F, 1.F);
    turn_ = std::remainder(turn_, tau);
    const auto now = faceCenter();
    dressing_.advance(dt, now, width_, height_, std::abs(now.x - before.x) > dt * 14.F ||
                      std::abs(now.y - before.y) > dt * 34.F, false);
    if (squaredDistance(now, before) > .05F && sparkWait_ <= 0) {
        const bool bright = mode_ == Mode::Chase || mode_ == Mode::Follow || mode_ == Mode::Angry;
        const float backward = now.x > before.x ? -1.F : 1.F;
        emitSpark({now.x + backward * 11.F, now.y + 11.F}, {backward * 25.F, 6.F}, bright);
        sparkWait_ = bright ? .075F : .62F;
    }
    draw();
}

void VerityEffect::draw() {
    frame_.overlay.clear();
    if (!needsAnimation()) return;
    PixelCanvas canvas(frame_.overlay);
    const auto center = faceCenter();
    const float feet = ground() + radius;
    const float shadow = std::clamp(1.F - lift_ / 140.F, .3F, 1.F);
    canvas.rect(x_ - 12.F * shadow, feet - 1.F, 24.F * shadow, 2.F, 0x342618, pixelOpacity(.5F * shadow));
    for (const auto& spark : sparks_) {
        if (spark.age >= sparkLifetime) continue;
        const float life = spark.age / sparkLifetime;
        const float x = spark.point.x + spark.velocity.x * spark.age;
        const float y = std::min(height_ - 2.F, spark.point.y + spark.velocity.y * spark.age + 48.F * spark.age * spark.age);
        const float alpha = pixelOpacity((1.F - life) * (spark.bright ? .95F : .45F));
        const auto color = mode_ == Mode::Angry ? 0xfc514b
            : weather_ == EffectKind::Sakura ? 0xf6a5cd
            : weather_ == EffectKind::Stardust ? 0xaabeff
            : weather_ == EffectKind::Rain ? 0x98ddff
            : weather_ == EffectKind::Leaves ? 0xff933d
            : weather_ == EffectKind::UnitedStates ? (spark.velocity.x < 0 ? 0xfa565a : 0x70a8ff)
            : spark.bright ? 0xffc349 : 0xc79244;
        canvas.dot(x, y, color, alpha);
        if (spark.bright && life < .4F) {
            canvas.dot(x + 2.F, y, 0xfff2b9, alpha);
            canvas.dot(x, y + 2.F, 0xfff2b9, alpha);
        }
    }
    dressing_.drawFlakes(canvas);
    if (mode_ == Mode::Fall && phase_ < .42F) return;
    const bool angry = mode_ == Mode::Angry;
    const bool grin = mode_ == Mode::Chase || mode_ == Mode::Follow || mode_ == Mode::Windup;
    const bool blink = mode_ == Mode::Calm && std::fmod(time_, 3.5F) > 3.31F;
    const std::span<const Dot> face = angry ? std::span<const Dot>(angryFace) : dizzy_ > 0 ? std::span<const Dot>(dizzyFace)
        : grin ? std::span<const Dot>(grinFace) : blink ? std::span<const Dot>(blinkFace) : std::span<const Dot>(smileFace);
    auto point = dressing_.pose(center).point;
    if (angry) point.x += std::round(std::sin(time_ * 65.F)) * 2.F;
    const float size = float(body) * scale_;
    const int width = std::max(3, int(std::lround(size * (1.F + .16F * squash_))));
    const int height = std::max(3, int(std::lround(size * (1.F - .16F * squash_))));
    const Vec2 bottom{point.x, point.y + radius * scale_};
    drawBall(canvas, bottom, width, height, angry ? furious : sunny, face, look_, turn_, 1.F);
    const float top = bottom.y - float(height) * PixelCanvas::pixel;
    if (scale_ > .85F) dressing_.drawAccessory(canvas, {point.x, top + 2.F}, point, direction_, radius);
    const float side = point.x > width_ - 40.F ? -1.F : 1.F;
    if (question_ >= 0)
        canvas.sprite(askBubble, bubbleInk, point.x + side * 16.F, top - 2.F, side < 0);
    else if (angry)
        canvas.sprite(angerMark, bubbleInk, point.x + side * 14.F, top + 2.F);
    else if (glow_ > 0)
        canvas.sprite(cheerBubble, bubbleInk, point.x + side * 16.F, top - 2.F, side < 0, pixelOpacity(std::min(1.F, glow_ * 3.F)));
}

}
