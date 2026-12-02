#pragma once
#include "core/WindowTracker.h"
#include "effects/LayeredEffect.h"
#include <QElapsedTimer>
#include <QPointer>
#include <QDialog>
#include <QQuickWindow>
#include <QTimer>
#include <memory>

namespace te {
class EffectItem;
class OverlayFrameTimer;
class OverlayController final : public QObject {
    Q_OBJECT
public:
    OverlayController(NativePlatform& platform, WindowTracker& tracker, QObject* parent = nullptr);
    ~OverlayController() override;
    void configure(EffectConfig config, std::vector<EffectConfig> pets = {}, bool weatherEnabled = true);
    void clearSnow();
    enum class State { Off, Missing, Hidden, Preparing, Running, Recovering, Failed };
    State state() const { return state_; }
    QString status() const { return status_; }
    QString diagnostics() const;
signals:
    void statusChanged();
private:
    void synchronize();
    void tick();
    void watchPress(quintptr target);
    void syncQuestion(bool foreground);
    void closeQuestion();
    void createLayer();
    void retireLayer();
    void recover(const QString& reason);
    void record(const QString& event);
    void transition(State state, const QString& reason);
    void schedule();
    void restartFrameTimer();
    void ensureRunning();
    NativePlatform& platform_;
    WindowTracker& tracker_;
    LayeredEffect effect_;
    std::unique_ptr<QQuickWindow> window_;
    EffectItem* item_ = nullptr;
    QPointer<QDialog> quiz_;
    // How long the open question has been without Telegram or TFX in front.
    QElapsedTimer questionAway_;
    std::unique_ptr<OverlayFrameTimer> timer_;
    QElapsedTimer elapsed_;
    qint64 lastTickNanos_ = 0, nextTickNanos_ = 0;
    QElapsedTimer lastFrame_;
    EffectConfig config_;
    std::vector<EffectConfig> petConfigs_;
    bool weatherEnabled_ = true;
    bool pendingFrame_ = false, native_ = false;
    State state_ = State::Off;
    QString status_, failure_;
    QStringList history_;
    QRectF loggedBounds_;
    qreal loggedDpr_ = 0;
    int retries_ = 0;
    quint64 generation_ = 0;
    QElapsedTimer healthy_;
    QTimer retry_;
    int ticks_ = 0, lateTicks_ = 0;
    float loadScale_ = 1;
    quintptr targetId_ = 0, pressTarget_ = 0;
    quint64 pressWatchId_ = 0;
};
}
