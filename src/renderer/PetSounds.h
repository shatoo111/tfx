#pragma once
#include "effects/IEffect.h"
#include <QObject>
#include <array>

class QSoundEffect;

namespace te {
// The short sounds pets make when clicked: Meowl's trill and MeiMei's meow. One shared player,
// so the overlay and the settings preview both follow the volume chosen in the settings.
class PetSounds final : public QObject {
    Q_OBJECT
public:
    static PetSounds& shared();
    void play(PetSound sound);
    // 0 is silent, 1 is full. The slider is linear to the ear, so it is mapped to amplitude here.
    void setVolume(float level);
    float volume() const { return level_; }
private:
    explicit PetSounds(QObject* parent);
    QSoundEffect* effect(PetSound sound);
    std::array<QSoundEffect*, 3> effects_{};
    float level_ = .6F;
};
}
