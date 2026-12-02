#include "renderer/PetSounds.h"
#include <QAudio>
#include <QCoreApplication>
#include <QPointer>
#include <QSoundEffect>
#include <QUrl>

namespace te {
namespace {
QString source(PetSound sound) {
    switch (sound) {
    case PetSound::Chirp: return QStringLiteral("qrc:/assets/meowl-chirp.wav");
    case PetSound::Dance: return QStringLiteral("qrc:/assets/meimei-dance.wav");
    case PetSound::None: break;
    }
    return {};
}
}

PetSounds& PetSounds::shared() {
    // Owned by the application, so the sounds are released before Qt Multimedia shuts down.
    static QPointer<PetSounds> instance;
    if (!instance) instance = new PetSounds(QCoreApplication::instance());
    return *instance;
}

PetSounds::PetSounds(QObject* parent) : QObject(parent) {
    // Load every sound up front: a sound still loading on the first click would stay silent.
    for (auto sound : {PetSound::Chirp, PetSound::Dance}) effect(sound);
}

QSoundEffect* PetSounds::effect(PetSound sound) {
    const auto index = std::size_t(sound);
    if (sound == PetSound::None || index >= effects_.size()) return nullptr;
    if (!effects_[index]) {
        auto* player = new QSoundEffect(this);
        player->setSource(QUrl(source(sound)));
        player->setVolume(QAudio::convertVolume(level_, QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
        effects_[index] = player;
    }
    return effects_[index];
}

void PetSounds::play(PetSound sound) {
    auto* player = effect(sound);
    if (!player || level_ <= 0) return;
    if (player->status() == QSoundEffect::Ready) {
        player->play();
        return;
    }
    // Still loading: play once, as soon as it is ready.
    auto* waiting = new QObject(player);
    connect(player, &QSoundEffect::statusChanged, waiting, [player, waiting] {
        if (player->status() == QSoundEffect::Loading) return;
        if (player->status() == QSoundEffect::Ready) player->play();
        waiting->deleteLater();
    });
}

void PetSounds::setVolume(float level) {
    level_ = std::clamp(level, 0.F, 1.F);
    const float amplitude = QAudio::convertVolume(level_, QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale);
    for (auto* player : effects_) if (player) player->setVolume(amplitude);
}
}
