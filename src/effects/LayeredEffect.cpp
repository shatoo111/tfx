#include "effects/LayeredEffect.h"
#include "effects/BlackHoleEffect.h"
#include "effects/DarkCathedralEffect.h"
#include "effects/MeowlEffect.h"
#include "effects/PetrickEffect.h"
#include "effects/EffectFactory.h"
#include "effects/SceneSprites.h"
#include "effects/SnowEffect.h"
#include "effects/VerityEffect.h"

namespace te {
void LayeredEffect::configure(EffectConfig config, std::span<const EffectConfig> pets, bool weatherEnabled) {
    const bool petOnly = isPet(config.kind);
    updateLayer(weather_, config.enabled && weatherEnabled && !petOnly ? &config : nullptr);
    for (std::size_t i = 0; i < pets_.size(); ++i) {
        const auto kind = petKinds[i];
        const auto selected = std::ranges::find(pets, kind, &EffectConfig::kind);
        const auto* options = selected == pets.end() ? (config.kind == kind ? &config : nullptr) : &*selected;
        const bool hadPet = bool(pets_[i].effect);
        updateLayer(pets_[i], config.enabled ? options : nullptr);
        if (hadPet != bool(pets_[i].effect)) greetings_ = {};
    }
    mergeFrames();
}

void LayeredEffect::updateLayer(Layer& layer, const EffectConfig* config) {
    if (!config || !config->enabled) {
        layer.effect.reset();
        return;
    }
    const bool changed = !layer.effect || layer.config.kind != config->kind;
    layer.config = *config;
    if (changed) {
        layer.effect = createEffect(config->kind);
        layer.effect->resize(size_.x, size_.y);
        layer.effect->setLoadScale(loadScale_);
    }
    layer.effect->configure(layer.config);
}

void LayeredEffect::resize(float width, float height) {
    if (width == size_.x && height == size_.y) return;
    size_ = {width, height};
    if (weather_.effect) weather_.effect->resize(width, height);
    for (auto& pet : pets_) if (pet.effect) pet.effect->resize(width, height);
    mergeFrames();
}

void LayeredEffect::advance(float seconds, CursorSample cursor) {
    if (weather_.effect) weather_.effect->advance(seconds, weather_.config.interaction ? cursor : CursorSample{});
    updatePets(seconds, cursor);
    mergeFrames();
}

void LayeredEffect::updatePets(float seconds, CursorSample cursor) {
    const float dt = std::isfinite(seconds) ? std::clamp(seconds, 0.F, .1F) : 0.F;
    const auto kind = weather_.effect ? std::optional{weather_.config.kind} : std::nullopt;
    const auto hole = kind == EffectKind::BlackHole
        ? static_cast<const BlackHoleEffect&>(*weather_.effect).center() : Vec2{};
    auto* snow = kind == EffectKind::Snow ? static_cast<SnowEffect*>(weather_.effect.get()) : nullptr;
    const float fear = kind == EffectKind::DarkCathedral ? static_cast<const DarkCathedralEffect&>(*weather_.effect).fright() : 0.F;
    std::array<std::optional<Vec2>, std::size(petKinds)> feet;
    for (std::size_t i = 0; i < pets_.size(); ++i) {
        auto& pet = pets_[i];
        if (!pet.effect) continue;
        pet.effect->setWeather(kind, hole, float(weather_.config.petPullRange) / 100.F, float(weather_.config.petPullStrength) / 100.F);
        pet.effect->setFright(fear);
        const auto before = pet.effect->petFeet();
        if (before || !snow) pet.effect->setSnowFooting(snow ? snow->depthAt(before->x) : 0.F);
        pet.effect->advance(seconds, pet.config.interaction ? cursor : CursorSample{});
        feet[i] = pet.effect->petFeet();
        if (snow && before && feet[i] && std::abs(feet[i]->x - before->x) > dt * 9.F)
            snow->packFootprint(feet[i]->x, dt);
    }
    std::size_t pair = 0;
    for (std::size_t a = 0; a < pets_.size(); ++a) {
        for (std::size_t b = a + 1; b < pets_.size(); ++b, ++pair) {
            auto& greeting = greetings_[pair];
            greeting.cooldown = std::max(0.F, greeting.cooldown - dt);
            if (dt <= 0 || greeting.cooldown > 0 || !feet[a] || !feet[b]) continue;
            const float gap = feet[b]->x - feet[a]->x;
            if (std::abs(gap) > 43.F || std::abs(feet[a]->y - feet[b]->y) > 16.F) continue;
            const float side = gap >= 0 ? 1.F : -1.F;
            // Meowl answers in its own way, whichever side of the pair it is on.
            if (petKinds[b] == EffectKind::Meowl)
                static_cast<MeowlEffect&>(*pets_[b].effect).meet(petKinds[a], -side);
            if (petKinds[a] == EffectKind::Meowl)
                static_cast<MeowlEffect&>(*pets_[a].effect).meet(petKinds[b], side);
            if (petKinds[a] == EffectKind::Cat && petKinds[b] == EffectKind::Petrick)
                static_cast<PetrickEffect&>(*pets_[b].effect).batNearbyCabbage(*feet[a]);
            pets_[a].effect->greetPet(side);
            pets_[b].effect->greetPet(-side);
            greeting = {{(feet[a]->x + feet[b]->x) * .5F, std::min(feet[a]->y, feet[b]->y) - 34.F}, 6.F};
        }
    }
}

void LayeredEffect::setLoadScale(float scale) {
    loadScale_ = scale;
    if (weather_.effect) weather_.effect->setLoadScale(scale);
    for (auto& pet : pets_) if (pet.effect) pet.effect->setLoadScale(scale);
}

bool LayeredEffect::pressable() const {
    return (weather_.effect && weather_.effect->pressable()) ||
        std::ranges::any_of(pets_, [](const auto& pet) { return pet.effect && pet.effect->pressable(); });
}

bool LayeredEffect::pressed(Vec2 position) {
    bool handled = false;
    // The last pet drawn is visually in front at overlapping positions.
    for (auto pet = pets_.rbegin(); pet != pets_.rend() && !handled; ++pet)
        if (pet->effect) handled = pet->effect->pressed(position);
    if (!handled && weather_.effect) handled = weather_.effect->pressed(position);
    if (handled) mergeFrames();
    return handled;
}

PetSound LayeredEffect::takeSound() {
    // Ask every pet, so no sound is left waiting for the next click.
    PetSound sound = PetSound::None;
    for (auto& pet : pets_) {
        if (!pet.effect) continue;
        if (const auto made = pet.effect->takeSound(); made != PetSound::None && sound == PetSound::None) sound = made;
    }
    return sound;
}

void LayeredEffect::resetCursor() {
    if (weather_.effect) weather_.effect->resetCursor();
    for (auto& pet : pets_) if (pet.effect) pet.effect->resetCursor();
}

void LayeredEffect::clear() {
    if (weather_.effect) weather_.effect->clear();
    for (auto& pet : pets_) if (pet.effect) pet.effect->clear();
    greetings_ = {};
    mergeFrames();
}

void LayeredEffect::clearSnow() {
    if (!weather_.effect || weather_.config.kind != EffectKind::Snow) return;
    weather_.effect->clear();
    mergeFrames();
}

VerityEffect* LayeredEffect::verity() const {
    const auto index = std::ranges::find(petKinds, EffectKind::Verity) - std::begin(petKinds);
    return static_cast<VerityEffect*>(pets_[index].effect.get());
}

void LayeredEffect::setQuizAvailable(bool available) {
    if (auto* character = verity()) character->setQuizAvailable(available);
}

int LayeredEffect::question() const {
    const auto* character = verity();
    return character ? character->question() : -1;
}

float LayeredEffect::answerLeft() const {
    const auto* character = verity();
    return character ? character->answerLeft() : 0.F;
}

void LayeredEffect::answer(int choice) {
    if (auto* character = verity()) {
        character->answer(choice);
        mergeFrames();
    }
}

bool LayeredEffect::needsAnimation() const {
    return (weather_.effect && weather_.effect->needsAnimation()) ||
        std::ranges::any_of(pets_, [](const auto& pet) { return pet.effect && pet.effect->needsAnimation(); });
}

void LayeredEffect::mergeFrames() {
    petLayer_.clear();
    for (auto& pet : pets_) {
        if (!pet.effect) continue;
        const auto& pixels = pet.effect->frame().overlay;
        petLayer_.insert(petLayer_.end(), pixels.begin(), pixels.end());
    }
    PixelCanvas canvas(petLayer_);
    for (const auto& greeting : greetings_) {
        if (greeting.cooldown <= 5.05F) continue;
        const float age = 6.F - greeting.cooldown;
        const auto point = greeting.point;
        const float y = point.y - age * 13.F;
        // The same pixel heart the cat and the hare show.
        constexpr Tint hearts[] = {{'K', 0x5b1830}, {'h', 0xf4476f}, {'H', 0xffb3c4}};
        canvas.sprite(art::heart, hearts, point.x, y, false, pixelOpacity(std::min(1.F, (1.F - age) * 2.F)));
    }
}
}
