#pragma once
#include "effects/IEffect.h"
#include <array>
#include <optional>

namespace te {
class PetWeather {
public:
    struct Pose { Vec2 point; float opacity; };
    void set(std::optional<EffectKind> kind, Vec2 hole, float range = .5F, float strength = 1.F);
    // Fear in the Dark Cathedral, 0 to 1: the pet trembles harder and sweats.
    void setFright(float fear) { fright_ = fear; }
    void clear();
    std::optional<float> advance(float dt, Vec2 center, float width, float floor, bool moving, bool useVortex = true);
    Pose pose(Vec2 center) const;
    bool carried() const { return motion_ != Motion::Normal; }
    float snow() const { return snow_; }
    void drawFlakes(PixelCanvas& canvas) const;
    void drawAccessory(PixelCanvas& canvas, Vec2 head, Vec2 center, float facing, float radius) const;
private:
    enum class Motion { Normal, Pull, Hidden, Drop };
    struct Flake { Vec2 point, velocity; float age = 1.F; };
    void shed(Vec2 center);
    std::optional<EffectKind> kind_;
    Vec2 hole_{}, carried_{};
    Motion motion_ = Motion::Normal;
    float time_ = 0, phase_ = 0, cooldown_ = 0, fallSpeed_ = 0;
    float snow_ = 0, settled_ = 0;
    float range_ = .5F, strength_ = 1.F, fright_ = 0;
    std::array<Flake, 18> flakes_{};
    std::size_t nextFlake_ = 0;
};
}
