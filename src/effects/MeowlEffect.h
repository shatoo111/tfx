#pragma once
#include "effects/PetWeather.h"
#include <random>
#include <utility>

namespace te {
class MeowlEffect final : public IEffect {
public:
    explicit MeowlEffect(unsigned seed = std::random_device{}());
    void configure(EffectConfig config) override;
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float) override {}
    void clear() override;
    void resetCursor() override {}
    bool needsAnimation() const override { return config_.enabled && width_ > 0 && height_ > 0; }
    bool pressable() const override { return needsAnimation() && config_.interaction && !weather_.carried(); }
    bool pressed(Vec2 point) override;
    PetSound takeSound() override { return std::exchange(chirp_, false) ? PetSound::Chirp : PetSound::None; }
    const EffectFrame& frame() const override { return frame_; }
    std::optional<Vec2> petFeet() const override;
    void setFright(float fear) override { weather_.setFright(fear); }
    void setSnowFooting(float depth) override { footing_ = depth; }
    void setWeather(std::optional<EffectKind> kind, Vec2 hole, float range, float strength) override { weather_.set(kind, hole, range, strength); }
    void meet(EffectKind companion, float side);
private:
    float random(float low, float high);
    float floor() const { return height_ - 1.F - footing_; }
    void rest();
    void draw();
    std::mt19937 rng_;
    EffectConfig config_;
    PetWeather weather_;
    EffectFrame frame_;
    float width_ = 0, height_ = 0, x_ = 0, lift_ = 0, footing_ = 0;
    float wait_ = 0, flight_ = 0, from_ = 0, to_ = 0, time_ = 0;
    float blush_ = 0, feather_ = 0, fan_ = 0, facing_ = 1;
    Vec2 featherStart_{};
    double idleSeconds_ = 0;
    float dreamTime_ = 0, bounce_ = 0;
    bool sleeping_ = false;
    bool chirp_ = false;
};
}
