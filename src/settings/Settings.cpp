#include "settings/Settings.h"

namespace te {
namespace {
// On disk, 4 is retired, 5 remains stardust, 6 is the United States and 7 is 8-bit;
// later themes continue from 8. UI indices stay contiguous.
constexpr int usaProfile = 6, retroProfile = 7;
int profileId(EffectKind kind) {
    if (kind == EffectKind::UnitedStates) return usaProfile;
    if (kind >= EffectKind::Retro) return retroProfile + int(kind) - int(EffectKind::Retro);
    return int(kind);
}
EffectKind savedKind(int id) {
    if (id == usaProfile) return EffectKind::UnitedStates;
    const int later = id - retroProfile + int(EffectKind::Retro);
    if (id >= retroProfile && later <= int(EffectKind::DarkCathedral)) return static_cast<EffectKind>(later);
    if (id == 4 || id < 0 || id > int(EffectKind::Stardust)) return EffectKind::Snow;
    return static_cast<EffectKind>(id);
}
}
Settings::Settings(const QString& path, QObject* parent) : QObject(parent) {
    if (path.isEmpty()) store_ = std::make_unique<QSettings>();
    else store_ = std::make_unique<QSettings>(path, QSettings::IniFormat);
    store_->remove("themes/4");
    config_.enabled = store_->value("effect/enabled", true).toBool();
    config_.kind = savedKind(store_->value("effect/kind", 0).toInt());
    const bool editingPet = isPet(config_.kind);
    weather_ = savedKind(store_->value("layers/weather", profileId(editingPet ? EffectKind::Snow : config_.kind)).toInt());
    pet_ = savedKind(store_->value("layers/pet", profileId(editingPet ? config_.kind : EffectKind::Petrick)).toInt());

    if (!isPet(pet_)) pet_ = EffectKind::Petrick;
    weatherEnabled_ = store_->value("layers/weatherEnabled", !editingPet).toBool();
    petEnabled_ = store_->value("layers/petEnabled", editingPet).toBool();
    if (isPet(weather_)) {
        // Cat was selectable as weather in older builds.
        if (weatherEnabled_ && (!petEnabled_ || config_.kind == weather_)) {
            pet_ = weather_;
            petEnabled_ = true;
        }
        weather_ = EffectKind::Snow;
        weatherEnabled_ = false;
    }
    petMask_ = store_->value("layers/pets", petEnabled_ ? petBit(pet_) : 0).toInt() & allPetBits;
    if (petEnabled_ && !petMask_) petMask_ = petBit(pet_);
    config_.intensity = store_->value("snow/intensity", 1).toInt();
    config_.wind = store_->value("snow/wind", 0.15).toFloat();
    config_.accumulation = store_->value("snow/accumulation", true).toBool();
    config_.maxDepth = store_->value("snow/maxDepth", 48).toFloat();
    config_.interaction = store_->value("snow/interaction", true).toBool();
    config_.fps = store_->value("render/fps", 60).toInt();
    config_.rainIntensity = store_->value("rain/intensity", 1).toInt();
    config_.grass = store_->value("rain/grass", true).toBool();
    config_.grassHeight = store_->value("rain/grassHeight", 48).toFloat();
    config_.lightning = store_->value("rain/lightning", false).toBool();
    config_.flashInterval = store_->value("rain/flashInterval", 15).toFloat();
    config_.sakuraIntensity = store_->value("sakura/intensity", 1).toInt();
    config_.sakuraAngle = store_->value("sakura/angle", 15).toFloat();
    config_.sakuraBranches = store_->value("sakura/branches", true).toBool();
    config_.sakuraColor = store_->value("sakura/color", 0).toInt();
    config_.sakuraCustom = store_->value("sakura/custom", sakuraDefaultCustom).toUInt();
    config_.sakuraGlow = store_->value("sakura/glow", true).toBool();
    config_.branchSide = store_->value("sakura/side", config_.branchSide).toInt();
    config_.branchWidth = store_->value("sakura/width", 78).toFloat();
    config_.branchOpacity = store_->value("sakura/opacity", 1).toFloat();
    if (config_.branchOpacity == 0.F) {
        // Restore the original decoration for profiles saved with invisible branches.
        config_.branchWidth = EffectConfig{}.branchWidth;
        config_.branchOpacity = EffectConfig{}.branchOpacity;
    }
    config_.economy = store_->value("render/economy", false).toBool();
    soundVolume_ = std::clamp(store_->value("sound/volume", 60).toInt(), 0, 100);
    config_.retroHero = store_->value("retro/hero", 0).toInt();
    config_.catCoat = store_->value("cat/coat", 0).toInt();
    config_.festive = store_->value("snow/festive", true).toBool();
    config_.normalize();
    loadProfile(config_);
    saveTimer_.setSingleShot(true); saveTimer_.setInterval(250);
    connect(&saveTimer_, &QTimer::timeout, this, [this] { flush(); });
}
Settings::~Settings() { flush(); }
QStringList Settings::themeNames() const {
    static const auto names = [] {
        constexpr QStringView labels[] = {u"Снегопад", u"Дождь", u"Сакура", u"Осенние листья",
            u"The United States", u"Звёздная пыль", u"8 бит", u"Чёрная дыра", u"Котик",
            u"Аквариум", u"Petrick", u"Verity", u"Meowl", u"MeiMei", u"Dark Cathedral"};
        static_assert(std::size(labels) == int(EffectKind::DarkCathedral) + 1);
        QStringList result;
        for (auto label : labels) result.append(label.toString());
        return result;
    }();
    return names;
}
QString Settings::effectName() const {
    const auto names = themeNames();
    return names.value(effect(), names.front());
}
QString Settings::activeEffectsName() const {
    const auto names = themeNames();
    QStringList active;
    if (weatherEnabled_) active.append(names.at(weatherEffect()));
    if (petEnabled_) {
        for (auto kind : petKinds)
            if (petMask_ & petBit(kind)) active.append(names.at(int(kind)));
    }
    return active.isEmpty() ? QStringLiteral("Эффекты") : active.join(QStringLiteral(" + "));
}
void Settings::modified() { saveTimer_.start(); emit changed(); }
void Settings::setEnabled(bool value) { if (config_.enabled != value) { config_.enabled = value; modified(); } }
void Settings::setEffect(int value) {
    const auto kind = value >= 0 && value <= int(EffectKind::DarkCathedral) ? EffectKind(value) : EffectKind::Snow;
    const bool pet = isPet(kind);
    auto& selected = pet ? pet_ : weather_;
    auto& active = pet ? petEnabled_ : weatherEnabled_;
    if (config_.kind == kind && selected == kind && active && (!pet || (petMask_ & petBit(kind)))) return;
    if (config_.kind != kind) {
        saveProfile();
        config_.kind = kind;
        loadProfile(config_);
    }
    selected = kind;
    if (pet) petMask_ |= petBit(kind);
    active = true;
    modified();
}
void Settings::setWeatherEnabled(bool enabled) {
    if (weatherEnabled_ != enabled) { weatherEnabled_ = enabled; modified(); }
}
void Settings::setPetEnabled(bool enabled) {
    if (petEnabled_ != enabled) {
        petEnabled_ = enabled;
        if (enabled && !petMask_) petMask_ = petBit(pet_);
        modified();
    }
}
void Settings::togglePet(int theme) {
    const auto kind = EffectKind(theme);
    if (!isPet(kind)) return;
    if (!petEnabled_ || !(petMask_ & petBit(kind))) {
        setEffect(theme);
    } else {
        petMask_ &= ~petBit(kind);
        if (!petMask_) petEnabled_ = false;
        modified();
    }
}
std::vector<EffectConfig> Settings::activePets() const {
    std::vector<EffectConfig> result;
    if (petEnabled_)
        for (auto kind : petKinds)
            if (petMask_ & petBit(kind)) result.push_back(layerConfig(kind));
    return result;
}
void Settings::setPetPullRange(int value) {
    value = std::clamp(value, 10, 90);
    if (config_.petPullRange != value) { config_.petPullRange = value; modified(); }
}
void Settings::setPetPullStrength(int value) {
    value = std::clamp(value, 25, 250);
    if (config_.petPullStrength != value) { config_.petPullStrength = value; modified(); }
}
EffectConfig Settings::layerConfig(EffectKind kind) const {
    auto config = config_;
    if (kind != config.kind) {
        config.kind = kind;
        loadProfile(config);
    }
    return config;
}
void Settings::setIntensity(int value) {
    value = std::clamp(value, 0, 2);
    auto& intensity = config_.kind >= EffectKind::Leaves ? config_.ambientIntensity : config_.kind == EffectKind::Sakura ? config_.sakuraIntensity : config_.kind == EffectKind::Rain ? config_.rainIntensity : config_.intensity;
    if (intensity != value) { intensity = value; modified(); }
}
void Settings::setFlightPause(int seconds) {
    seconds = std::clamp(seconds, 2, 60);
    if (seconds != config_.flightPause) { config_.flightPause = seconds; modified(); }
}
void Settings::setFlightLimit(int limit) {
    limit = std::clamp(limit, 1, maxFlights);
    if (limit != config_.flightLimit) { config_.flightLimit = limit; modified(); }
}
void Settings::setMeowlSleepMinutes(int minutes) {
    minutes = std::clamp(minutes, EffectConfig::minMeowlSleep, EffectConfig::maxMeowlSleep);
    if (config_.meowlSleepMinutes != minutes) { config_.meowlSleepMinutes = minutes; modified(); }
}
void Settings::setVerityIdleSeconds(int seconds) {
    seconds = std::clamp(seconds, EffectConfig::minVerityIdle, EffectConfig::maxVerityIdle);
    if (config_.verityIdleSeconds != seconds) { config_.verityIdleSeconds = seconds; modified(); }
}
void Settings::setVerityQuestionSeconds(int seconds) {
    seconds = std::clamp(seconds, EffectConfig::minVerityQuestion, EffectConfig::maxVerityQuestion);
    if (config_.kind == EffectKind::Verity) {
        if (config_.verityQuestionSeconds != seconds) { config_.verityQuestionSeconds = seconds; modified(); }
        return;
    }
    const auto key = QStringLiteral("themes/%1/questionSeconds").arg(profileId(EffectKind::Verity));
    if (verityQuestionSeconds() != seconds) { store_->setValue(key, seconds); modified(); }
}
void Settings::setVerityQuiz(bool value) {
    if (config_.kind == EffectKind::Verity) {
        if (config_.verityQuiz != value) { config_.verityQuiz = value; modified(); }
        return;
    }
    const auto key = QStringLiteral("themes/%1/quiz").arg(profileId(EffectKind::Verity));
    if (verityQuiz() != value) { store_->setValue(key, value); modified(); }
}
void Settings::setRetroHero(int hero) {
    hero = std::clamp(hero, 0, 2);
    if (hero != config_.retroHero) { config_.retroHero = hero; modified(); }
}
void Settings::setCatCoat(int coat) {
    coat = std::clamp(coat, 0, 3);
    if (coat != config_.catCoat) { config_.catCoat = coat; modified(); }
}
void Settings::setFestive(bool value) {
    if (config_.festive != value) { config_.festive = value; modified(); }
}
void Settings::setWind(double value) {
    const float normalized = std::isfinite(value) ? float(std::clamp(value, -1., 1.)) : 0.F;
    if (config_.wind != normalized) { config_.wind = normalized; modified(); }
}
void Settings::setAccumulation(bool value) {
    if (config_.accumulation != value) { config_.accumulation = value; modified(); }
}
void Settings::setMaxDepth(double value) {
    const float normalized = std::isfinite(value) ? float(std::clamp(value, 0., 160.)) : 48.F;
    if (config_.maxDepth != normalized) { config_.maxDepth = normalized; modified(); }
}
void Settings::setInteraction(bool value) {
    if (config_.interaction != value) { config_.interaction = value; modified(); }
}
void Settings::setFps(int value) {
    value = value == 30 ? 30 : 60;
    if (config_.fps != value) { config_.fps = value; modified(); }
}
void Settings::setGrass(bool value) {
    if (config_.grass != value) { config_.grass = value; modified(); }
}
void Settings::setGrassHeight(double value) {
    const float normalized = std::isfinite(value) ? float(std::clamp(value, 0., 160.)) : 48.F;
    if (config_.grassHeight != normalized) { config_.grassHeight = normalized; modified(); }
}
void Settings::setLightning(bool value) {
    if (config_.lightning != value) { config_.lightning = value; modified(); }
}
void Settings::setFlashInterval(double value) {
    const float normalized = std::isfinite(value) ? float(std::clamp(value, 5., 60.)) : 15.F;
    if (config_.flashInterval != normalized) { config_.flashInterval = normalized; modified(); }
}
void Settings::setSakuraAngle(double value) {
    const float angle = std::isfinite(value) ? float(std::clamp(value, -65., 65.)) : 15.F;
    if (config_.sakuraAngle != angle) { config_.sakuraAngle = angle; modified(); }
}
void Settings::setSakuraBranches(bool value) {
    if (config_.sakuraBranches != value) { config_.sakuraBranches = value; modified(); }
}
void Settings::setSakuraColor(int value) {
    value = value < 0 || value > sakuraCustomIndex ? 0 : value;
    if (config_.sakuraColor != value) { config_.sakuraColor = value; modified(); }
}
void Settings::setSakuraCustom(int rgb) {
    const auto color = std::uint32_t(rgb) & 0xffffffU;
    if (config_.sakuraCustom != color) { config_.sakuraCustom = color; modified(); }
}
void Settings::setSakuraGlow(bool value) {
    if (config_.sakuraGlow != value) { config_.sakuraGlow = value; modified(); }
}
void Settings::saveProfile() {
    const auto key = QStringLiteral("themes/%1/").arg(profileId(config_.kind));
    if (config_.kind == EffectKind::UnitedStates || config_.kind == EffectKind::Stardust || config_.kind == EffectKind::Retro
        || config_.kind == EffectKind::BlackHole) {
        store_->setValue(key + "flightPause", config_.flightPause);
        store_->setValue(key + "flightLimit", config_.flightLimit);
    }
    if (config_.kind == EffectKind::Meowl) store_->setValue(key + "sleepMinutes", config_.meowlSleepMinutes);
    if (config_.kind == EffectKind::Verity) {
        store_->setValue(key + "idleSeconds", config_.verityIdleSeconds);
        store_->setValue(key + "questionSeconds", config_.verityQuestionSeconds);
        store_->setValue(key + "quiz", config_.verityQuiz);
    }
    if (config_.kind == EffectKind::BlackHole) {
        store_->setValue(key + "petPullRange", config_.petPullRange);
        store_->setValue(key + "petPullStrength", config_.petPullStrength);
    }
    store_->setValue(key + "wind", config_.wind);
    store_->setValue(key + "fps", config_.fps);
    store_->setValue(key + "interaction", config_.interaction);
    store_->setValue(key + "intensity", config_.ambientIntensity);
}
void Settings::loadProfile(EffectConfig& config) const {
    const auto key = QStringLiteral("themes/%1/").arg(profileId(config.kind));
    config.wind = store_->value(key + "wind", store_->value("snow/wind", 0.15)).toFloat();
    config.fps = store_->value(key + "fps", store_->value("render/fps", 60)).toInt();
    config.interaction = store_->value(key + "interaction", store_->value("snow/interaction", true)).toBool();
    const bool parade = config.kind == EffectKind::UnitedStates;
    const bool retro = config.kind == EffectKind::Retro;
    config.flightPause = store_->value(key + "flightPause", parade ? 12 : retro ? 6 : config.kind == EffectKind::BlackHole ? 12 : 17).toInt();
    config.flightLimit = store_->value(key + "flightLimit", 2).toInt();
    config.meowlSleepMinutes = store_->value(key + "sleepMinutes", EffectConfig{}.meowlSleepMinutes).toInt();
    config.verityIdleSeconds = store_->value(key + "idleSeconds", EffectConfig::minVerityIdle).toInt();
    config.verityQuestionSeconds = store_->value(key + "questionSeconds", EffectConfig{}.verityQuestionSeconds).toInt();
    config.verityQuiz = store_->value(key + "quiz", true).toBool();
    config.ambientIntensity = store_->value(key + "intensity", 1).toInt();
    config.petPullRange = store_->value(key + "petPullRange", 50).toInt();
    config.petPullStrength = store_->value(key + "petPullStrength", 100).toInt();
    config.normalize();
}
void Settings::setSoundVolume(int percent) {
    percent = std::clamp(percent, 0, 100);
    if (soundVolume_ != percent) { soundVolume_ = percent; modified(); }
}
void Settings::setEconomy(bool value) {
    if (config_.economy != value) { config_.economy = value; modified(); }
}
void Settings::setBranchSide(int value) { config_.branchSide = std::clamp(value, 0, 2); modified(); }
void Settings::setBranchWidth(double value) { config_.branchWidth = float(value); config_.normalize(); modified(); }
void Settings::setBranchOpacity(double value) { config_.branchOpacity = float(value); config_.normalize(); modified(); }
void Settings::applyPreset(int preset) {
    if (preset < 0 || preset > 2) return;
    setIntensity(preset);
    config_.fps = preset == 0 ? 30 : 60;
    config_.wind = preset == 0 ? 0.05F : preset == 1 ? 0.15F : 0.45F;
    if (config_.kind == EffectKind::Sakura) {
        config_.branchOpacity = 0.4F + 0.3F*preset;
        config_.branchSide = preset == 2 ? 2 : 1;
    }
    modified();
}
bool Settings::flush() {
    saveProfile();
    store_->setValue("sakura/side", config_.branchSide);
    store_->setValue("sakura/width", config_.branchWidth);
    store_->setValue("sakura/opacity", config_.branchOpacity);
    store_->setValue("render/economy", config_.economy);
    store_->setValue("sound/volume", soundVolume_);
    store_->setValue("retro/hero", config_.retroHero);
    store_->setValue("cat/coat", config_.catCoat);
    store_->setValue("snow/festive", config_.festive);
    saveTimer_.stop();
    store_->setValue("effect/enabled", config_.enabled);
    store_->setValue("effect/kind", profileId(config_.kind));
    store_->setValue("layers/weather", profileId(weather_));
    store_->setValue("layers/pet", profileId(pet_));
    store_->setValue("layers/pets", petMask_);
    store_->setValue("layers/weatherEnabled", weatherEnabled_);
    store_->setValue("layers/petEnabled", petEnabled_);
    store_->setValue("snow/intensity", config_.intensity);
    store_->setValue("snow/accumulation", config_.accumulation);
    store_->setValue("snow/maxDepth", config_.maxDepth);
    store_->setValue("rain/intensity", config_.rainIntensity);
    store_->setValue("rain/grass", config_.grass);
    store_->setValue("rain/grassHeight", config_.grassHeight);
    store_->setValue("rain/lightning", config_.lightning);
    store_->setValue("rain/flashInterval", config_.flashInterval);
    store_->setValue("sakura/intensity", config_.sakuraIntensity);
    store_->setValue("sakura/angle", config_.sakuraAngle);
    store_->setValue("sakura/branches", config_.sakuraBranches);
    store_->setValue("sakura/color", config_.sakuraColor);
    store_->setValue("sakura/custom", config_.sakuraCustom);
    store_->setValue("sakura/glow", config_.sakuraGlow);
    store_->sync();
    if (store_->status() != QSettings::NoError) {
        emit saveFailed(QStringLiteral("Не удалось сохранить настройки. Проверьте доступ к пользовательскому каталогу."));
        return false;
    }
    return true;
}
}
