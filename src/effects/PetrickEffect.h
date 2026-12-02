#pragma once
#include "effects/PetWeather.h"
#include <random>

namespace te {
// Petrick, one pixel hare on the bottom edge. He hops about and chases a rolling cabbage; once he
// catches it he eats it whole, and a new one turns up five seconds later. A click on him lets
// a few bunnies run off to the sides of the window, once in twenty seconds.
class PetrickEffect final : public IEffect {
public:
    enum class Mode { Sit, Hop, Chase, Eat };
    static constexpr float regrowSeconds = 5, litterSeconds = 20, eatSeconds = 3.2F;
    static constexpr int maxBunnies = 3;
    explicit PetrickEffect(unsigned seed = std::random_device{}());
    void configure(EffectConfig config) override;
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float) override {}
    void setWeather(std::optional<EffectKind> kind, Vec2 hole, float range = .5F, float strength = 1.F) override {
        weather_.set(kind, hole, range, strength);
    }
    std::optional<Vec2> petFeet() const override;
    void setFright(float fear) override { weather_.setFright(fear); }
    void setSnowFooting(float depth) override { snowFooting_ = depth; }
    void greetPet(float side) override;
    void batNearbyCabbage(Vec2 catFeet);
    bool pressable() const override { return config_.enabled && config_.interaction && !weather_.carried() && cooldown_ <= 0 && width_ > 0 && height_ > 0; }
    bool pressed(Vec2 position) override;
    void resetCursor() override { tracked_ = false; }
    void clear() override;
    bool needsAnimation() const override { return config_.enabled && width_ > 0 && height_ > 0; }
    const EffectFrame& frame() const override { return frame_; }
    Mode mode() const { return mode_; }
    float x() const { return x_; }
    float ground() const { return height_ - 1; }
    Vec2 harePoint() const { return {x_, ground() - snowFooting_ - 14.F}; } // Somewhere on his body.
    bool hasCabbage() const { return cabbage_.present; }
    float cabbageX() const { return cabbage_.x; }
    std::size_t bunnyCount() const { return bunnies_.size(); }
    float cooldown() const { return cooldown_; }
private:
    struct Cabbage { bool present = false; float x = 0, lift = 0, vx = 0, vy = 0, turn = 0, age = 0; };
    struct Bunny { float x, vx, phase; };
    struct Crumb { Vec2 point, velocity; float age; bool light; };
    struct Heart { Vec2 point; float age, drift; };
    void setMode(Mode mode);
    void spawnCabbage();
    void moveCabbage(float dt, CursorSample cursor, Vec2 velocity);
    void think(float dt);
    void draw();
    float range(float lo, float hi);
    float low() const;
    float high() const;
    EffectConfig config_;
    PetWeather weather_;
    float snowFooting_ = 0;
    EffectFrame frame_;
    Cabbage cabbage_;
    std::vector<Bunny> bunnies_;
    std::vector<Crumb> crumbs_;
    std::vector<Heart> hearts_;
    Mode mode_ = Mode::Sit;
    float width_ = 0, height_ = 0, time_ = 0;
    float x_ = 0, target_ = 0, facing_ = -1, hop_ = 0, lift_ = 0, modeAge_ = 0, rest_ = 3;
    float blink_ = 0, nextBlink_ = 2, regrow_ = 1.5F, cooldown_ = 0, startle_ = 0, crumbWait_ = 0;
    Vec2 previous_{};
    bool tracked_ = false;
    std::mt19937 rng_;
};
}
