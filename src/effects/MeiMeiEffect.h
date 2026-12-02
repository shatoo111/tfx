#pragma once
#include "effects/PetWeather.h"
#include <random>
#include <utility>

namespace te {
// MeiMei, a snow leopard standing on its hind legs. It strolls along the bottom edge, waves to
// the other pets, and dances to its own 8-bit tune when clicked: it sways, raises a paw to its cheek and sings.
class MeiMeiEffect final : public IEffect {
public:
    enum class Mode { Idle, Walk, Dance };
    static constexpr float danceTime = 4.8F; // Four rounds of the sway, then a bow with paws up.
    explicit MeiMeiEffect(unsigned seed = std::random_device{}());
    void configure(EffectConfig config) override;
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float) override {}
    void clear() override;
    void resetCursor() override {}
    bool needsAnimation() const override { return config_.enabled && width_ > 0 && height_ > 0; }
    bool pressable() const override { return needsAnimation() && config_.interaction && !weather_.carried(); }
    bool pressed(Vec2 point) override;
    const EffectFrame& frame() const override { return frame_; }
    PetSound takeSound() override { return std::exchange(music_, false) ? PetSound::Dance : PetSound::None; }
    std::optional<Vec2> petFeet() const override;
    void setFright(float fear) override { weather_.setFright(fear); }
    void setSnowFooting(float depth) override { footing_ = depth; }
    void setWeather(std::optional<EffectKind> kind, Vec2 hole, float range, float strength) override { weather_.set(kind, hole, range, strength); }
    void greetPet(float side) override;
    Mode mode() const { return mode_; }
    float x() const { return x_; }
private:
    float random(float low, float high);
    float floor() const { return height_ - 1.F - footing_; }
    void rest();
    void draw();
    std::mt19937 rng_;
    EffectConfig config_;
    PetWeather weather_;
    EffectFrame frame_;
    Mode mode_ = Mode::Idle;
    float width_ = 0, height_ = 0, x_ = 0, target_ = 0, footing_ = 0;
    float wait_ = 0, time_ = 0, dance_ = 0, wave_ = 0, waveSide_ = 1, facing_ = 1;
    bool music_ = false;
};
}
