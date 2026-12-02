#pragma once
#include "effects/PetWeather.h"
#include <array>
#include <optional>
#include <random>

namespace te {
// Verity: a round pixel smiley who hops along the bottom edge. It is a ball, so it obeys a ball's
// physics: gravity, bounces that squash it, rolling that turns its face, and a springy flight
// after the cursor when clicked.
class VerityEffect final : public IEffect {
public:
    enum class Mode { Calm, Windup, Chase, Settle, Follow, Return, Angry, Pull, Fall };
    explicit VerityEffect(unsigned seed = std::random_device{}()) : rng_(seed) {}
    static constexpr float hoverSeconds = 1.F;
    static constexpr float radius = 15.F; // Half of the 15-pixel body, in points.
    static constexpr float answerSeconds = 20.F; // Silence counts as a wrong answer after this.

    void configure(EffectConfig config) override;
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float) override {}
    bool pressable() const override {
        return needsAnimation() && config_.interaction && question_ < 0 && mode_ != Mode::Angry && mode_ != Mode::Pull && mode_ != Mode::Fall;
    }
    void setWeather(std::optional<EffectKind> weather, Vec2 hole, float range = .5F, float strength = 1.F) override;
    std::optional<Vec2> petFeet() const override;
    void setFright(float fear) override { dressing_.setFright(fear); }
    void setSnowFooting(float depth) override { snowFooting_ = depth; }
    void greetPet(float side) override;
    void setQuizAvailable(bool available) { quizAvailable_ = available; }
    int question() const { return question_; }
    float answerLeft() const { return question_ < 0 ? 0.F : std::max(0.F, answerSeconds - responseAge_); }
    // A wrong answer, or none at all (a negative choice), makes Verity angry.
    void answer(int choice);
    void dropQuestion(); // Takes the question back without a reaction.
    bool pressed(Vec2 position) override;
    void resetCursor() override;
    void clear() override;
    bool needsAnimation() const override;
    const EffectFrame& frame() const override { return frame_; }
    Mode mode() const { return mode_; }
    Vec2 faceCenter() const { return {x_, ground() - lift_}; }
    bool grounded() const { return lift_ <= 0.F; }
    float squash() const { return squash_; }
private:
    struct Spark { Vec2 point, velocity; float age = 1.F; bool bright = false; };
    void trackCursor(float dt, CursorSample cursor);
    void enter(Mode mode);
    float roll(float delta);
    void emitSpark(Vec2 point, Vec2 velocity, bool bright);
    void draw();
    void burst(Vec2 center, bool hot);
    void fly(Vec2 goal, float stiffness, float topSpeed, float dt);
    void bounce(float dt, float friction);
    void calm(float dt);
    void faceFront(float dt);
    void updateQuiz(float dt);
    float ground() const { return std::max(height_ - radius - 1.F - snowFooting_, height_ * .25F); }
    EffectConfig config_;
    PetWeather dressing_;
    EffectFrame frame_;
    std::array<Spark, 26> sparks_{};
    std::size_t nextSpark_ = 0;
    Mode mode_ = Mode::Calm;
    float width_ = 0, height_ = 0, x_ = 0, lift_ = 0, direction_ = 1;
    float vx_ = 0, vy_ = 0;            // Points per second; vy_ is upward.
    float turn_ = 0, spin_ = 0;        // In-plane rotation of the face and its speed in the air.
    float look_ = 0, lookGoal_ = 0, lookTime_ = 0; // The face turning left or right.
    float squash_ = 0, squashSpeed_ = 0, squashGoal_ = 0, dizzy_ = 0;
    float time_ = 0, phase_ = 0, cooldown_ = 0, sparkWait_ = 0, hopWait_ = 1.F;
    float idle_ = 0, hover_ = 0, target_ = 0;
    Vec2 anchor_{}, hole_{}, pursuit_{};
    std::optional<EffectKind> weather_;
    float range_ = .5F, strength_ = 1.F, snowFooting_ = 0.F;
    float pullWait_ = 0.F, scale_ = 1.F, angerDuration_ = 0.F;
    float quizAge_ = 0.F, responseAge_ = 0.F, glow_ = 0.F;
    int question_ = -1, lastQuestion_ = -1;
    bool quizAvailable_ = false;
    std::mt19937 rng_;
    bool tracking_ = false, idleUsed_ = false, hoverUsed_ = false;
};
}
