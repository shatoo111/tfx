#pragma once
#include "effects/IEffect.h"
#include <array>
#include <memory>

namespace te {
class VerityEffect;
class LayeredEffect final : public IEffect {
public:
    void configure(EffectConfig config) override { configure(config, {}); }
    void configure(EffectConfig config, std::span<const EffectConfig> pets, bool weatherEnabled = true);
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float scale) override;
    bool pressable() const override;
    bool pressed(Vec2 position) override;
    PetSound takeSound() override;
    void resetCursor() override;
    void clear() override;
    void clearSnow();
    void setQuizAvailable(bool available);
    int question() const;
    float answerLeft() const;
    void answer(int choice);
    bool needsAnimation() const override;
    // The weather's own frame, untouched; the pets come on top through foreground().
    const EffectFrame& frame() const override { return weather_.effect ? weather_.effect->frame() : empty_; }
    const std::vector<ShapeVertex>* foreground() const override { return &petLayer_; }
private:
    struct Layer {
        EffectConfig config;
        std::unique_ptr<IEffect> effect;
    };
    struct Greeting {
        Vec2 point;
        float cooldown = 0;
    };
    void updateLayer(Layer& layer, const EffectConfig* config);
    void mergeFrames();
    void updatePets(float seconds, CursorSample cursor);
    VerityEffect* verity() const;

    Layer weather_;
    std::array<Layer, std::size(petKinds)> pets_;
    std::array<Greeting, std::size(petKinds) * (std::size(petKinds) - 1) / 2> greetings_{};
    EffectFrame empty_;
    std::vector<ShapeVertex> petLayer_;
    Vec2 size_{};
    float loadScale_ = 1;
};
}
