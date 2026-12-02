#pragma once
#include "effects/IEffect.h"
#include <random>
#include <string_view>
#include <vector>

namespace te {
// Dark Cathedral: a grey pixel church stands in the lower right corner, a full moon hangs in the
// upper right one and its light falls softly on the domes; ash drifts down, and every 10–20 seconds
// a wave of eyes opens across the window from the top left to the bottom right while a short phrase
// is typed in the brand's pixel font. The church and the moon keep to two corners at the right edge,
// quarter ellipses, so the chats stay clear; only the moon's glow spills over.
// The church and the moon are drawn once per size; the living parts are drawn every frame.
class DarkCathedralEffect final : public IEffect {
public:
    explicit DarkCathedralEffect(unsigned seed = std::random_device{}());
    void configure(EffectConfig config) override;
    void resize(float width, float height) override;
    void advance(float seconds, CursorSample cursor) override;
    void setLoadScale(float) override {}
    void clear() override;
    void resetCursor() override { cursor_ = {}; }
    bool needsAnimation() const override { return config_.enabled && width_ > 0 && height_ > 0; }
    const EffectFrame& frame() const override { return frame_; }
    // How frightening the moment is, 0 to 1: high while the eyes are open. Pets tremble with it.
    float fright() const;
    bool eyesOpen() const { return wave_ >= 0; }
    // The corners the church and the moon keep to: quarter ellipses at the right edge, their radii
    // as parts of the window's width and height. Slack widens them, in points, for tests.
    static constexpr float churchWidth = .12F, churchHeight = .385F, moonWidth = .095F, moonHeight = .195F;
    bool inChurchArea(Vec2 point, float slack = 0) const;
    bool inMoonArea(Vec2 point, float slack = 0) const;
    // The church's size against the picture's own, at most 1.
    float churchScale() const { return scale_; }
    // The moon's centre and how far its glow reaches, in points.
    Vec2 moonCenter() const { return moon_; }
    float moonGlow() const { return float(glowReach_) * PixelCanvas::pixel; }
    // The words typed in the middle of the window during this wave: "I see you", "are u scared?"
    // and "pray" in turn; empty between waves.
    std::string_view phrase() const;
    static constexpr float waveSweep = 1.8F, eyeLife = 1.25F;
private:
    struct Eye { float x, y; int width, height; float delay, gazeSeed; };
    struct Ash { float x, y, speed, sway; };
    struct Run { int x, y, length; };
    struct Cloud { float x, y, speed; int width, height; std::vector<char> cells; };
    float random(float low, float high);
    void build();
    void buildChurch(PixelCanvas& canvas);
    void buildMoon(PixelCanvas& canvas, PixelCanvas& glow);
    void placeEyes();
    void draw();
    void drawMoonlight(PixelCanvas& canvas, float pulse);
    // How far inside the moon's corner an art pixel lies: 1 well inside, down to 0 at the border.
    float moonFade(float left, float top) const;
    void drawEye(PixelCanvas& canvas, const Eye& eye, float open, float time) const;
    void drawPhrase(PixelCanvas& canvas) const;
    int textScale() const; // Art pixels per font pixel.
    Vec2 phraseOrigin(std::string_view text) const;
    std::mt19937 rng_;
    unsigned seed_;
    EffectConfig config_;
    EffectFrame frame_;
    float width_ = 0, height_ = 0, time_ = 0;
    float nextWave_ = 0, wave_ = -1; // Seconds until the next wave; seconds into the current one, or -1.
    // The church as drawn: a tone per art pixel or -1, its top left corner in points.
    float scale_ = 0;
    int churchCols_ = 0, churchRows_ = 0;
    Vec2 churchOrigin_{};
    std::vector<signed char> church_;
    std::vector<Run> rows_, rim_; // Stone by row, for the falling light; edges facing the moon.
    std::vector<Vec2> glints_;    // The tops of the crosses.
    Vec2 moon_{};
    int moonRadius_ = 0, glowReach_ = 0;
    int phrase_ = -1, nextPhrase_ = 0;
    std::vector<Cloud> clouds_;
    std::vector<Eye> eyes_;
    std::vector<Ash> ash_;
    CursorSample cursor_{};
};
}
