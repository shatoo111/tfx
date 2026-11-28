#include "core/VerityPrompt.h"
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace te {
namespace {
// A dark pixel panel with stepped corners, the pixel title font, and answers that light up in lime.
class VerityPrompt final : public QDialog {
public:
    VerityPrompt(float secondsLeft, float totalSeconds)
        : QDialog(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus),
          left_(secondsLeft), total_(std::max(totalSeconds, 1.F)) {
        loadPromptFonts();
        clock_.start();
        // Repaint the countdown a few times a second; the panel is tiny, so this costs nothing.
        auto* ticker = new QTimer(this);
        connect(ticker, &QTimer::timeout, this, qOverload<>(&QWidget::update));
        ticker->start(100);
        setAttribute(Qt::WA_TranslucentBackground);
        setStyleSheet(QStringLiteral(
            "QLabel#title { color: #b8ff5a; font-family: 'TFX Pixel'; font-size: 12px; }"
            "QLabel#question { color: #f3f3ee; font-family: 'JetBrains Mono'; font-size: 14px; }"
            "QPushButton { color: #f3f3ee; background: #2e2e31; border: 3px solid #414145; padding: 9px 12px;"
            " text-align: left; font-family: 'JetBrains Mono'; font-size: 13px; font-weight: bold; }"
            "QPushButton:hover, QPushButton:focus { border-color: #b8ff5a; }"
            "QPushButton:pressed { background: #b8ff5a; color: #12200a; }"
            "QLabel#hint { color: #b3b3ab; font-family: 'JetBrains Mono'; font-size: 11px; }"));
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        constexpr int px = 4;
        // The frame of the settings window: an outline and a panel, each with stepped corners.
        for (const auto& [inset, colour] : {std::pair{0, QColor(0x41, 0x41, 0x45)}, std::pair{px, QColor(0x24, 0x24, 0x26)}})
            for (int row = 0; row < 3; ++row)
                painter.fillRect(inset + (2 - row) * px, inset + row * px, width() - 2 * inset - 2 * (2 - row) * px,
                                 height() - 2 * inset - 2 * row * px, colour);
        // The lime line is the time left to answer.
        const float left = std::max(0.F, left_ - float(clock_.elapsed()) / 1000.F);
        const int full = width() - 36, bar = int(std::lround(float(full) * left / total_));
        painter.fillRect(18, 12, full, 2, QColor(0x41, 0x41, 0x45));
        painter.fillRect(18, 12, bar, 2, left < 5.F ? QColor(0xff, 0x8a, 0x7a) : QColor(0xb8, 0xff, 0x5a));
    }
private:
    float left_, total_;
    QElapsedTimer clock_;
};
}

void loadPromptFonts() {
    static const bool fonts = [] {
        for (const auto* file : {":/assets/fonts/TFXPixel-Regular.ttf", ":/assets/fonts/JetBrainsMono-Regular.ttf",
                                 ":/assets/fonts/JetBrainsMono-Bold.ttf"})
            QFontDatabase::addApplicationFont(QString::fromLatin1(file));
        return true;
    }();
    Q_UNUSED(fonts);
}

QDialog* createVerityPrompt(const VerityQuestion& question, float secondsLeft, float totalSeconds) {
    auto* prompt = new VerityPrompt(secondsLeft, totalSeconds);
    prompt->setObjectName(QStringLiteral("verityPrompt"));
    prompt->setWindowTitle(QStringLiteral("Вопрос Verity"));
    prompt->setAttribute(Qt::WA_ShowWithoutActivating);
    prompt->setAttribute(Qt::WA_MacAlwaysShowToolWindow); // Stay visible while Telegram is in front.
    auto* layout = new QVBoxLayout(prompt);
    layout->setContentsMargins(26, 28, 26, 24);
    layout->setSpacing(10);
    auto* heading = new QHBoxLayout;
    heading->setSpacing(10);
    auto* face = new QLabel(prompt);
    face->setPixmap(QPixmap(QStringLiteral(":/assets/pixel/theme-11.png")).scaled(32, 32, Qt::KeepAspectRatio, Qt::FastTransformation));
    heading->addWidget(face);
    auto* title = new QLabel(QStringLiteral("VERITY СПРАШИВАЕТ"), prompt);
    title->setObjectName(QStringLiteral("title"));
    heading->addWidget(title, 1);
    layout->addLayout(heading);
    auto* text = new QLabel(QString::fromUtf8(question.text), prompt);
    text->setObjectName(QStringLiteral("question"));
    text->setWordWrap(true);
    text->setMinimumWidth(320);
    layout->addWidget(text);
    auto* hint = new QLabel(QStringLiteral("Нажмите на ответ. Ошибка или молчание разозлят Verity."), prompt);
    hint->setObjectName(QStringLiteral("hint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);
    layout->addSpacing(4);
    for (int i = 0; i < int(std::size(question.answers)); ++i) {
        auto* choice = new QPushButton(QString::fromUtf8(question.answers[i]), prompt);
        choice->setObjectName(QStringLiteral("answer%1").arg(i));
        choice->setAutoDefault(false);
        choice->setCursor(Qt::PointingHandCursor);
        layout->addWidget(choice);
        QObject::connect(choice, &QPushButton::clicked, prompt, [prompt, i] { prompt->done(i + 10); });
    }
    prompt->adjustSize();
    return prompt;
}
}
