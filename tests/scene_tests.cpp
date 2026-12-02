#include "effects/AquariumEffect.h"
#include "effects/BlackHoleEffect.h"
#include "effects/CatEffect.h"
#include "effects/EffectFactory.h"
#include "effects/ParadeEffect.h"
#include "effects/PetrickEffect.h"
#include "effects/VerityEffect.h"
#include "effects/VerityQuiz.h"
#include "effects/LayeredEffect.h"
#include "effects/MeowlEffect.h"
#include "effects/MeiMeiEffect.h"
#include "effects/DarkCathedralEffect.h"
#include "effects/SceneSprites.h"
#include "effects/SnowEffect.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
int checks = 0;
void check(bool condition, std::string_view message) {
    ++checks;
    if (!condition) throw std::runtime_error(std::string(message));
}
te::EffectConfig config(te::EffectKind kind, int intensity = 1) {
    te::EffectConfig c;
    c.kind = kind;
    c.ambientIntensity = c.intensity = intensity;
    c.flightPause = 2;
    return c;
}
void sane(const std::vector<te::ShapeVertex>& shapes, std::string_view message) {
    check(shapes.size() % 3 == 0, "shapes are whole triangles");
    check(std::all_of(shapes.begin(), shapes.end(), [](const te::ShapeVertex& v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && v.r <= v.a && v.g <= v.a && v.b <= v.a;
    }), message);
}
// Nothing may leave the strip above the bottom edge.
void confined(const std::vector<te::ShapeVertex>& shapes, float width, float height, float strip, std::string_view message) {
    check(std::all_of(shapes.begin(), shapes.end(), [&](const te::ShapeVertex& v) {
        return v.y >= height - strip - 1 && v.y <= height + 40 && v.x >= -80 && v.x <= width + 80;
    }), message);
}

void testSprites() {
    for (const auto* art : {&te::art::catSit, &te::art::catSitWag, &te::art::catBlink, &te::art::catHappy, &te::art::catWalkA, &te::art::catWalkB,
            &te::art::catSleepA, &te::art::catSleepB, &te::art::catPaw, &te::art::yarnBall, &te::art::heart, &te::art::letterZ, &te::art::tree, &te::art::smallTree,
            &te::art::snowman, &te::art::giftBox, &te::art::planet, &te::art::ringed, &te::art::rocket, &te::art::saucer, &te::art::clown, &te::art::tang,
            &te::art::minnow, &te::art::puffer, &te::art::pufferBig, &te::art::crabA, &te::art::crabB, &te::art::chestClosed, &te::art::chestOpen, &te::art::coral,
            &te::art::eagleUp, &te::art::eagleDown, &te::art::truckA, &te::art::truckB, &te::art::riderA, &te::art::riderB, &te::art::astroA, &te::art::astroB,
            &te::art::hotDogA, &te::art::hotDogB, &te::art::tinyFlag, &te::art::musicNote}) {
        check(int(art->rows.size()) == art->width * art->height, "sprite grids are rectangular");
        check(float(art->height) * te::PixelCanvas::pixel <= 32, "sprites keep the size of the 8-bit heroes");
    }
    std::vector<te::ShapeVertex> out;
    te::PixelCanvas canvas(out);
    constexpr te::PixelArt probe{3, 2, "aa.b.."};
    constexpr std::array<te::Tint, 2> tints{{{'a', 0xff0000}, {'b', 0x00ff00}}};
    canvas.sprite(probe, tints, 10.4F, 20.3F);
    check(out.size() == 12, "equal neighbours share one quad");
    check(std::all_of(out.begin(), out.end(), [](const te::ShapeVertex& v) { return v.x == std::round(v.x) && v.y == std::round(v.y); }), "pixels snap to whole points");
    const float left = out.front().x;
    out.clear();
    canvas.sprite(probe, tints, 10.4F, 20.3F, true);
    check(out.front().x == left + 2, "sprites mirror in place");
    sane(out, "sprite geometry");
}

void testDevicePixelGrid() {
    constexpr te::Vec2 origin{.3F, 9.4F};
    constexpr std::array<te::Vec2, 4> diamond{{{8, 1}, {14, 9}, {8, 17}, {2, 9}}};
    for (const float scale : {1.F, 1.25F, 1.5F}) {
        std::vector<te::ShapeVertex> out;
        te::PixelCanvas canvas(out, scale, origin);
        canvas.pixelPolygon(diamond, 1.5F, 0xf4c5ef, te::pixelOpacity(.73F));
        canvas.rect(4.1F, 7.3F, 2.F, 2.F, 0xffffff);
        check(out.size() > 12 && out.size() % 6 == 0, "sloped edges rasterize to rows of pixel quads");
        for (const auto& corner : out) {
            const float x = (corner.x + origin.x) * scale, y = (corner.y + origin.y) * scale;
            check(std::abs(x - std::round(x)) < .0001F && std::abs(y - std::round(y)) < .0001F,
                  "every corner lands at a physical pixel edge at fractional scale");
        }
        check(out.front().a == 191, "fade uses a single quantized alpha across the outline");
        sane(out, "pixel colors use premultiplied alpha");
    }
}

void testParade() {
    check(te::art::ladyLiberty.width * te::art::ladyLiberty.height == int(te::art::ladyLiberty.rows.size())
          && float(te::art::ladyLiberty.height) * te::PixelCanvas::pixel <= te::edgeStrip, "the statue fits into the strip");
    te::ParadeEffect parade(11);
    auto c = config(te::EffectKind::UnitedStates, 2);
    c.flightLimit = 3;
    c.wind = 1;
    parade.configure(c);
    parade.resize(1000, 640);
    std::size_t most = 0, rockets = 0;
    bool seen = false;
    for (int i = 0; i < 4000; ++i) {
        te::CursorSample cursor;
        if (parade.guestCount() > 0 && i % 7 == 0) cursor = {parade.guestPoint(0), true};
        parade.advance(.05F, cursor);
        if (i % 90 == 0 && parade.guestCount() > 0) seen = parade.pressed(parade.guestPoint(0)) || seen;
        most = std::max(most, parade.guestCount());
        rockets = std::max(rockets, parade.rocketCount());
        check(parade.guestCount() <= 3 && parade.rocketCount() <= 10 && parade.confettiCount() <= 48, "the parade stays small");
        confined(parade.frame().overlay, 1000, 640, te::edgeStrip, "the parade stays in the bottom strip");
        sane(parade.frame().overlay, "parade geometry");
    }
    check(most == 3 && rockets >= 2 && seen, "guests come together and answer with fireworks");
    // A greeting needs the cursor and the interaction setting.
    te::ParadeEffect shy(5);
    shy.configure(c); shy.resize(1000, 640);
    for (int i = 0; i < 400 && shy.guestCount() == 0; ++i) shy.advance(.05F, {});
    check(shy.guestCount() > 0 && shy.pressable(), "the first guests arrive soon");
    check(!shy.pressed({500, 20}), "empty places do not answer");
    auto off = c; off.interaction = false; shy.configure(off);
    for (int i = 0; i < 40; ++i) shy.advance(.05F, {shy.guestPoint(0), true});
    check(shy.guestCheer(0) == 0 && !shy.pressable() && !shy.pressed(shy.guestPoint(0)), "interaction can be switched off");
    shy.configure(c);
    shy.advance(.05F, {shy.guestPoint(0), true});
    check(shy.guestCheer(0) > 0 && shy.confettiCount() > 0, "a hovered guest greets with confetti");
    // Wind decides the side the column comes from.
    for (float wind : {-1.F, 1.F}) {
        te::ParadeEffect column(3);
        auto windy = c; windy.wind = wind; column.configure(windy); column.resize(900, 500);
        for (int i = 0; i < 400 && column.guestCount() == 0; ++i) column.advance(.02F, {});
        check((column.guestPoint(0).x < 0) == (wind > 0), "the wind chooses the direction");
    }
    parade.resize(300, 200);
    parade.advance(.05F, {});
    confined(parade.frame().overlay, 300, 200, te::edgeStrip, "a resize keeps the strip");
    c.enabled = false; parade.configure(c);
    check(parade.frame().overlay.empty() && parade.guestCount() == 0 && !parade.needsAnimation(), "the parade can be switched off");
}
void testFestiveSnow() {
    te::SnowEffect snow(4);
    auto c = config(te::EffectKind::Snow);
    c.maxDepth = 24;
    snow.configure(c);
    snow.resize(1000, 640);
    snow.advance(.05F, {});
    check(snow.frame().overlay.empty() && snow.frame().underlay.empty(), "nothing hangs over the chat");
    for (int i = 0; i < 1500; ++i) {
        snow.advance(.1F, {});
        check(snow.frame().overlay.empty(), "the snowfall keeps its plain flakes");
        confined(snow.frame().underlay, 1000, 640, te::edgeStrip, "figures stay in the bottom strip");
    }
    check(!snow.frame().underlay.empty() && !snow.frame().detail.empty(), "figures and lights appear on textured snow");
    float highest = 0;
    for (const auto& s : snow.frame().snow) highest = std::max(highest, s.height);
    confined(snow.frame().detail, 1000, 640, highest + 8, "the texture stays on the drift");
    sane(snow.frame().underlay, "figure geometry"); sane(snow.frame().detail, "snow texture");
    const auto decorated = snow.frame().detail.size();
    c.festive = false; snow.configure(c); snow.advance(.05F, {});
    check(snow.frame().underlay.empty() && !snow.frame().detail.empty() && snow.frame().detail.size() < decorated, "decorations can be switched off, the texture stays");
    te::SnowEffect deep(4);
    c.festive = true; c.maxDepth = 120; deep.configure(c); deep.resize(1000, 640); deep.settle(90); deep.advance(.016F, {});
    float crest = 0;
    for (const auto& s : deep.frame().snow) crest = std::max(crest, s.height);
    confined(deep.frame().underlay, 1000, 640, std::max(te::edgeStrip, crest + 12), "deep snow buries the figures");
}

void testBlackHole() {
    te::BlackHoleEffect hole(3), few(3), many(3);
    hole.configure(config(te::EffectKind::BlackHole)); hole.resize(1000, 640);
    few.configure(config(te::EffectKind::BlackHole, 0)); few.resize(1000, 640); few.advance(.02F, {});
    many.configure(config(te::EffectKind::BlackHole, 2)); many.resize(1000, 640); many.advance(.02F, {});
    check(few.starCount() < many.starCount(), "intensity controls the stars");
    const auto run = [&](int frames, bool fed) {
        for (int i = 0; i < frames; ++i) {
            hole.advance(1.F / 60, fed ? te::CursorSample{hole.center(), true} : te::CursorSample{});
            confined(hole.frame().overlay, 1000, 640, te::edgeStrip, "the hole, stars and sparks stay in the strip");
        }
    };
    run(60, false);
    check(hole.center().x > 900 && hole.center().y > 600, "the hole sits in the corner");
    run(80, true);
    check(hole.charge() > .6F, "a resting cursor feeds the hole");
    run(1, false);
    check(hole.erupting() && hole.charge() == 0, "letting go releases sparks");
    run(90, false);
    check(!hole.erupting(), "the burst ends");
    bool burst = false;
    for (int i = 0; i < 300; ++i) { run(1, true); burst |= hole.erupting(); }
    check(burst, "an overfed hole bursts by itself");
    bool travel = false;
    for (int i = 0; i < 60 * 30; ++i) { run(1, false); travel |= hole.travelling(); }
    check(travel, "travellers fly in");
    auto c = config(te::EffectKind::BlackHole); c.interaction = false;
    te::BlackHoleEffect passive(3); passive.configure(c); passive.resize(1000, 640);
    for (int i = 0; i < 90; ++i) passive.advance(1.F / 60, {passive.center(), true});
    check(passive.charge() == 0, "interaction can be switched off");
}

void testCat() {
    te::CatEffect cat(8);
    cat.configure(config(te::EffectKind::Cat, 2)); cat.resize(1000, 640);
    check(cat.ballCount() == 3, "intensity controls the yarn");
    for (int i = 0; i < 30; ++i) cat.advance(1.F / 60, {});
    const auto ball = cat.ball(0);
    for (int i = 0; i < 8; ++i) cat.advance(1.F / 60, {{ball.x - 30 + 8 * float(i), ball.y}, true});
    cat.advance(1.F / 60, {});
    check(cat.ball(0).x > ball.x && cat.mode() == te::CatEffect::Mode::Chase, "pushed yarn rolls and the cat gives chase");
    const float before = cat.x();
    bool slept = false, walked = false;
    for (int i = 0; i < 60 * 120; ++i) {
        cat.advance(1.F / 60, {});
        if (i == 60) check(std::abs(cat.x() - before) > 20, "the cat runs");
        check(cat.x() >= 0 && cat.x() <= 1000, "the cat stays inside the window");
        confined(cat.frame().overlay, 1000, 640, te::edgeStrip, "the cat and yarn stay in the strip");
        slept |= cat.mode() == te::CatEffect::Mode::Sleep; walked |= cat.mode() == te::CatEffect::Mode::Walk;
    }
    check(walked, "the cat strolls on its own");
    check(slept, "without a moving cursor the cat falls asleep");
    te::CatEffect pet(5);
    pet.configure(config(te::EffectKind::Cat)); pet.resize(1000, 640);
    for (int i = 0; i < 150; ++i) {
        pet.advance(1.F / 60, {{pet.x() + 8 * std::sin(float(i) * .4F), pet.ground() - 16}, true});
        confined(pet.frame().overlay, 1000, 640, te::edgeStrip, "hearts stay in the strip");
    }
    check(pet.purr() > .5F && pet.heartCount() > 0, "stroking makes it purr");
    te::CatEffect playful(5);
    playful.configure(config(te::EffectKind::Cat)); playful.resize(1000, 640);
    bool swat = false;
    for (int i = 0; i < 90; ++i) {
        playful.advance(1.F / 60, {{playful.x() - 28 + float(i % 4) * 2, playful.ground() - 24}, true}); swat |= playful.swatting();
        confined(playful.frame().overlay, 1000, 640, te::edgeStrip, "the paw stays in the strip");
    }
    check(swat, "a fidgeting cursor nearby gets swatted");
}

void testAquarium() {
    te::AquariumEffect tank(6);
    tank.configure(config(te::EffectKind::Aquarium)); tank.resize(1000, 640);
    bool bubbles = false;
    for (int i = 0; i < 60 * 60; ++i) {
        tank.advance(1.F / 60, {});
        bubbles |= tank.bubbleCount() > 0;
        confined(tank.frame().overlay, 1000, 640, te::edgeStrip, "sea life stays in the strip");
    }
    check(bubbles, "bubbles rise");
    const auto shy = tank.fishPoint(0);
    const auto inside = std::clamp(shy.x, 200.F, 800.F);
    if (inside == shy.x) {
        for (int i = 0; i < 40; ++i) tank.advance(1.F / 60, {shy, true});
        check(std::abs(tank.fishPoint(0).x - shy.x) > 25, "fish flee from the cursor");
    }
    for (int i = 0; i < 30; ++i) { tank.advance(1.F / 60, {tank.pufferPoint(), true}); confined(tank.frame().overlay, 1000, 640, te::edgeStrip, "a puffed fish stays in the strip"); }
    check(tank.puffed() > .5F, "the puffer inflates");
    const auto chest = tank.chestPoint();
    for (int i = 0; i < 60; ++i) tank.advance(1.F / 60, {{chest.x, chest.y - 4}, true});
    check(tank.chestOpen() > .9F, "the chest opens under the cursor");
    for (int i = 0; i < 240; ++i) tank.advance(1.F / 60, {});
    check(tank.chestOpen() < .1F && tank.puffed() < .3F, "everything calms down");
    te::AquariumEffect few(2), many(2);
    few.configure(config(te::EffectKind::Aquarium, 0)); few.resize(1000, 640); few.advance(.02F, {});
    many.configure(config(te::EffectKind::Aquarium, 2)); many.resize(1000, 640); many.advance(.02F, {});
    check(few.fishCount() < many.fishCount() && many.fishCount() < 12, "intensity controls the fish");
}

void testPetrick() {
    using Mode = te::PetrickEffect::Mode;
    te::PetrickEffect hare(3);
    hare.configure(config(te::EffectKind::Petrick)); hare.resize(1000, 640);
    float appeared = -1, caught = -1, gone = -1, again = -1;
    for (int i = 0; i < 60 * 40; ++i) {
        hare.advance(1.F / 60, {});
        const float t = float(i + 1) / 60;
        if (appeared < 0 && hare.hasCabbage()) appeared = t;
        if (appeared >= 0 && caught < 0 && hare.mode() == Mode::Eat) caught = t;
        if (caught >= 0 && gone < 0 && !hare.hasCabbage()) gone = t;
        if (gone >= 0 && again < 0 && hare.hasCabbage()) again = t;
        check(hare.x() >= 0 && hare.x() <= 1000, "the hare stays inside the window");
        confined(hare.frame().overlay, 1000, 640, te::edgeStrip, "the hare, cabbage and crumbs stay in the strip");
    }
    check(appeared > 0 && appeared < 2, "a cabbage turns up soon");
    check(caught > appeared + .3F, "the hare chases it down");
    check(gone - caught > te::PetrickEffect::eatSeconds - .1F && gone - caught < te::PetrickEffect::eatSeconds + .1F, "and eats it whole");
    check(std::abs(again - gone - te::PetrickEffect::regrowSeconds) < .05F, "a new one turns up five seconds later");

    te::PetrickEffect litter(4);
    litter.configure(config(te::EffectKind::Petrick)); litter.resize(1000, 640); litter.advance(1.F / 60, {});
    check(litter.pressable() && !litter.pressed({100, 600}) && litter.bunnyCount() == 0, "only the hare answers a click");
    check(litter.pressed(litter.harePoint()), "a click on the hare");
    const auto born = litter.bunnyCount();
    check(born >= 2 && born <= std::size_t(te::PetrickEffect::maxBunnies), "lets out up to three bunnies");
    check(!litter.pressable() && !litter.pressed(litter.harePoint()) && litter.bunnyCount() == born, "and then rests");
    for (int i = 0; i < 60 * 8; ++i) {
        litter.advance(1.F / 60, {});
        confined(litter.frame().overlay, 1000, 640, te::edgeStrip, "bunnies stay in the strip");
    }
    check(litter.bunnyCount() == 0, "bunnies run off the window and are gone");
    for (int i = 0; i < 60 * 11; ++i) litter.advance(1.F / 60, {});
    check(!litter.pressable(), "for twenty seconds");
    for (int i = 0; i < 60 * 2; ++i) litter.advance(1.F / 60, {});
    check(litter.pressable() && litter.pressed(litter.harePoint()), "after which he can be clicked again");

    te::PetrickEffect still(5);
    auto calm = config(te::EffectKind::Petrick); calm.interaction = false;
    still.configure(calm); still.resize(1000, 640); still.advance(1.F / 60, {});
    check(!still.pressable() && !still.pressed(still.harePoint()) && still.bunnyCount() == 0, "clicks can be switched off");
}

void testVerity() {
    using Mode = te::VerityEffect::Mode;
    te::VerityEffect face;
    auto options = config(te::EffectKind::Verity);
    face.configure(options);
    face.resize(800, 600);
    constexpr float dt = 1.F / 32;
    constexpr te::CursorSample idle{{700, 120}, true};
    const auto wait = [&](int frames, te::CursorSample pointer) {
        for (int i = 0; i < frames; ++i) face.advance(dt, pointer);
    };

    wait(30 * 32, idle);
    check(face.mode() == Mode::Calm, "Verity waits for the default 30 seconds");
    wait(1, idle);
    check(face.mode() == Mode::Windup, "Verity starts the idle reaction at its threshold");
    wait(8, idle);
    check(face.mode() == Mode::Chase, "Verity chases after the windup");
    wait(35 * 32, idle);
    check(face.mode() == Mode::Calm, "one parked cursor does not repeat the idle reaction");

    options.verityIdleSeconds = 600;
    face.configure(options);
    wait(600 * 32, idle);
    check(face.mode() == Mode::Calm, "Verity respects the selected 600-second delay");
    wait(1, {{720, 120}, true});
    check(face.mode() == Mode::Calm, "moving the cursor resets the idle clock");
    wait(600 * 32, {{720, 120}, true});
    check(face.mode() == Mode::Windup, "a second full idle period can trigger Verity");

    face.clear();
    for (int i = 0; i < 31; ++i) face.advance(dt, {face.faceCenter(), true});
    check(face.mode() == Mode::Calm, "hover has its own one-second delay");
    face.advance(dt, {face.faceCenter(), true});
    check(face.mode() == Mode::Windup, "hover triggers independently of the idle duration");

    face.clear();
    options.verityIdleSeconds = 30;
    face.configure(options);
    wait(20 * 32, idle);
    wait(1, {});
    wait(20 * 32, idle);
    check(face.mode() == Mode::Calm, "leaving the window discards partial idle time");
    face.clear();
    face.advance(dt, {});
    const auto resting = face.faceCenter();
    check(!face.pressed({5, 5}), "clicking away from Verity leaves the scene alone");
    check(face.pressed(resting) && face.mode() == Mode::Follow, "clicking Verity starts full-window follow");
    const auto burst = face.frame().overlay.size();
    const te::CursorSample upperRight{{700, 100}, true};
    wait(3 * 32, upperRight);
    check(face.faceCenter().x > resting.x + 100 && face.faceCenter().y < resting.y - 200,
        "Verity follows the pointer horizontally and vertically");
    check(burst > 0 && face.mode() == Mode::Follow, "the click draws a burst and the follow continues");
    wait(8 * 32, upperRight);
    check(face.mode() == Mode::Calm && face.faceCenter().y > 560, "Verity returns to the lower edge");
    options.interaction = false;
    face.configure(options);
    wait(31 * 32, idle);
    check(face.mode() == Mode::Calm, "the cursor switch disables Verity reactions");
}

void testVerityQuizAndWeather() {
    using Mode = te::VerityEffect::Mode;
    te::VerityEffect face(8);
    auto options = config(te::EffectKind::Verity);
    options.verityQuestionSeconds = 60;
    face.configure(options);
    face.resize(800, 600);
    constexpr float dt = 1.F / 16.F;
    const auto run = [&](int frames, te::CursorSample cursor = {}) {
        for (int i = 0; i < frames; ++i) face.advance(dt, cursor);
    };
    run(61 * 16);
    check(face.question() < 0, "quiz is paused when Telegram is not active");
    face.setQuizAvailable(true);
    run(60 * 16 - 1);
    check(face.question() < 0, "quiz observes the configured minimum");
    run(1);
    const int first = face.question();
    check(first >= 0, "Verity asks a question");
    face.answer(te::verityQuestions[first].correct);
    check(face.mode() == Mode::Calm && face.question() < 0, "the right answer does not anger Verity");
    run(60 * 16);
    check(face.question() >= 0 && face.question() != first, "the next question is different");
    face.answer((te::verityQuestions[face.question()].correct + 1) % 3);
    check(face.mode() == Mode::Angry && face.question() < 0, "a wrong answer triggers anger");
    run(14 * 16, {{650, 100}, true});
    check(face.mode() == Mode::Angry && face.faceCenter().y < 150, "angry Verity follows the cursor for at least 15 seconds");
    run(17 * 16, {{650, 100}, true});
    check(face.mode() != Mode::Angry, "anger ends within 30 seconds");
    for (int i = 0; i < 200 * 16 && face.question() < 0; ++i) face.advance(dt, {});
    check(face.question() >= 0, "another question comes after the anger");
    face.setQuizAvailable(false);
    run(30 * 16);
    check(face.question() >= 0 && face.mode() != Mode::Angry, "the answer clock waits while Telegram is in the background");
    face.setQuizAvailable(true);
    run(int(te::VerityEffect::answerSeconds * 16) + 2);
    check(face.question() < 0 && face.mode() == Mode::Angry, "no answer in time angers Verity too");
    run(31 * 16);
    options.verityQuiz = false;
    face.configure(options);
    run(400 * 16);
    check(face.question() < 0, "questions can be switched off");
    options.verityQuiz = true;
    face.configure(options);

    face.setQuizAvailable(false);
    face.clear();
    face.setWeather(te::EffectKind::BlackHole, {754, 579});
    bool pulled = false, fellFromTopLeft = false, returned = false;
    for (int i = 0; i < 44 * 16; ++i) {
        face.advance(dt, {});
        if (face.mode() == Mode::Pull && !pulled) check(face.faceCenter().x >= 400, "Verity is first pulled on the right half");
        pulled |= face.mode() == Mode::Pull;
        fellFromTopLeft |= face.mode() == Mode::Fall && face.faceCenter().x < 70 && face.faceCenter().y < 80;
        returned |= fellFromTopLeft && face.mode() == Mode::Calm;
    }
    check(pulled && fellFromTopLeft && returned, "the hole swallows Verity, then a new one falls from the upper left");
    face.clear();
    face.setWeather(te::EffectKind::Snow, {});
    face.advance(dt, {});
    check(std::ranges::any_of(face.frame().overlay, [](const auto& v) { return v.r == 224 && v.g == 245 && v.b == 255; }),
        "the snow cap is drawn on Verity");
    face.setWeather(te::EffectKind::Rain, {});
    face.advance(dt, {});
    check(std::ranges::any_of(face.frame().overlay, [](const auto& v) { return v.b > v.r && v.b > v.g; }),
        "rain beads are drawn on Verity");
}

void testPetWeather() {
    te::PetWeather weather;
    weather.set(te::EffectKind::Snow, {});
    constexpr float dt = 1.F / 32.F;
    for (int i = 0; i < 32; ++i) weather.advance(dt, {120, 200}, 800, 220, false);
    const float rested = weather.snow();
    for (int i = 0; i < 12; ++i) weather.advance(dt, {120.F + float(i), 200}, 800, 220, true);
    check(rested > .9F && weather.snow() < .2F, "moving shakes off the accumulated snow");
    std::vector<te::ShapeVertex> falling;
    te::PixelCanvas canvas(falling);
    weather.drawFlakes(canvas);
    check(!falling.empty(), "flung snow remains visible as falling flakes");
    for (int i = 0; i < 80; ++i) weather.advance(dt, {140, 200}, 800, 220, false);
    check(weather.snow() > .9F, "snow accumulates again after a pause");

    weather.set(te::EffectKind::BlackHole, {754, 579});
    for (int i = 0; i < 120; ++i) weather.advance(dt, {399, 580}, 800, 600, false);
    check(!weather.carried(), "the cat and hare are safe in the left half");
    weather.advance(dt, {400, 580}, 800, 600, false);
    check(weather.carried(), "the vortex starts pulling from the right half");
    weather.advance(dt, {400, 580}, 800, 600, false);
    check(weather.pose({400, 580}).point.x > 407, "the pull is already strong at the halfway line");
    std::optional<float> landed;
    for (int i = 0; i < 150 && !landed; ++i) landed = weather.advance(dt, {400, 580}, 800, 600, false);
    check(landed && *landed < 75, "a pet settles on the left after falling back");

    for (auto kind : {te::EffectKind::Petrick, te::EffectKind::Cat, te::EffectKind::Verity}) {
        auto pet = te::createEffect(kind);
        pet->configure(config(kind));
        pet->resize(800, 600);
        const auto hasColor = [&pet](int red, int green, int blue) {
            return std::ranges::any_of(pet->frame().overlay,
                [&](const auto& vertex) { return vertex.r == red && vertex.g == green && vertex.b == blue; });
        };
        for (auto plain : {te::EffectKind::Snow, te::EffectKind::Sakura, te::EffectKind::Leaves, te::EffectKind::UnitedStates, te::EffectKind::Retro}) {
            pet->setWeather(plain, {});
            pet->advance(dt, {});
            if (plain == te::EffectKind::Snow) continue;
            check(!hasColor(255, 183, 214) && !hasColor(239, 157, 56) && !hasColor(236, 89, 74) && !hasColor(255, 207, 63),
                "sakura, autumn, the parade and 8-bit leave the pets as they are");
        }
        pet->setWeather(te::EffectKind::Aquarium, {});
        pet->advance(dt, {});
        check(hasColor(243, 169, 83), "all three pets have a little aquarium fish");
    }
}

void testWeatherWithPet() {
    te::LayeredEffect scene;
    const auto rain = config(te::EffectKind::Rain);
    const auto verity = config(te::EffectKind::Verity);
    scene.resize(800, 600);
    scene.configure(rain, std::array{verity});
    for (int i = 0; i < 120; ++i) scene.advance(1.F / 60, {});
    const auto& both = scene.frame();
    check(!both.rain.empty() && !scene.foreground()->empty(), "rain and Verity draw in the same frame");
    const auto rainCount = both.rain.size();
    scene.configure(rain, std::array{config(te::EffectKind::Petrick)});
    check(scene.frame().rain.size() == rainCount, "switching the pet preserves the running weather");
    scene.configure(rain);
    check(!scene.frame().rain.empty() && !scene.pressable(), "turning off a pet leaves rain active");
    scene.configure(verity);
    scene.advance(1.F / 60, {});
    check(scene.frame().rain.empty() && !scene.foreground()->empty() && scene.pressable(),
        "Verity can run independently of the weather");
}

void testPetGroupAndFootprints() {
    te::SnowEffect snow(42);
    snow.configure(config(te::EffectKind::Snow));
    snow.resize(800, 600);
    snow.settle(14.F);
    const float before = snow.depthAt(400);
    const float untouched = snow.depthAt(550);
    for (int i = 0; i < 8; ++i) snow.packFootprint(400.F, 1.F / 32.F);
    check(before > 2.F && snow.depthAt(400) < before - 2.F && snow.depthAt(550) == untouched,
        "footprints compact the snow locally");

    te::LayeredEffect scene;
    scene.resize(400, 320);
    const auto rain = config(te::EffectKind::Rain);
    const auto group = std::array{config(te::EffectKind::Petrick), config(te::EffectKind::Verity)};
    scene.configure(rain, group, false);
    bool greeted = false;
    for (int i = 0; i < 320; ++i) {
        scene.advance(1.F / 32.F, {});
        greeted |= std::ranges::any_of(*scene.foreground(),
            [](const auto& v) { return v.r == 244 && v.g == 71 && v.b == 111; });
    }
    check(greeted && scene.frame().rain.empty(), "two pets meet and greet with weather disabled");
    scene.configure(rain, group);
    for (int i = 0; i < 32; ++i) scene.advance(1.F / 32.F, {});
    check(!scene.frame().rain.empty() && !scene.foreground()->empty(), "rain remains visible with two pets");
}

void testMeowlSleep() {
    for (const int minutes : {3, 5, 10}) {
        auto options = config(te::EffectKind::Meowl);
        options.meowlSleepMinutes = minutes;
        te::MeowlEffect pet(23);
        pet.configure(options);
        pet.resize(640, 240);
        const auto feet = *pet.petFeet();
        const te::CursorSample hover{{feet.x, feet.y - 20}, true};
        const auto highest = [&]() {
            return std::ranges::min(pet.frame().overlay, {}, &te::ShapeVertex::y).y;
        };
        // Advance elapsed time without stepping the flight animation.
        pet.advance(60 * minutes - 1.F, hover);
        check(highest() == feet.y - 30, "awake before the selected timeout");
        pet.meet(te::EffectKind::Verity, 1);
        pet.configure(options);
        check(!pet.pressed({1, 1}), "click outside leaves the timer alone");
        pet.advance(1.F, hover);
        for (int i = 0; i < 6; ++i) pet.advance(.1F, hover);
        const float firstZ = highest();
        for (int i = 0; i < 3; ++i) pet.advance(.1F, hover);
        check(firstZ < feet.y - 30 && highest() < firstZ, "dream glyph rises above the ears");
        for (int i = 0; i < 260; ++i) pet.advance(.1F, hover);
        check(pet.petFeet() && pet.petFeet()->x == feet.x, "sleeps through the next departure");
        check(pet.pressed(hover.position) && pet.takeSound() == te::PetSound::Chirp, "click wakes Meowl");
        for (int i = 0; i < 20; ++i) pet.advance(.1F, hover);
        pet.advance(60 * minutes - 3.F, hover);
        check(highest() == feet.y - 30, "click starts a full new sleep interval");
    }

    te::MeowlEffect pet(7);
    auto options = config(te::EffectKind::Meowl);
    options.meowlSleepMinutes = 3;
    pet.configure(options);
    pet.resize(640, 240);
    float elapsed = 0;
    while (pet.petFeet()) { pet.advance(.1F, {}); elapsed += .1F; }
    pet.advance(181.F - elapsed, {});
    for (int i = 0; i < 20; ++i) pet.advance(.1F, {});
    const auto landing = pet.petFeet();
    check(bool(landing), "finishes the flight before sleeping");
    for (int i = 0; i < 260; ++i) pet.advance(.1F, {});
    check(pet.petFeet() && pet.petFeet()->x == landing->x, "flight does not reset the sleep timer");
}

void testMeowl() {
    te::MeowlEffect pet(7);
    pet.configure(config(te::EffectKind::Meowl));
    pet.resize(640, 240);
    const auto feet = pet.petFeet().value();
    check(!pet.pressed({0,0}) && pet.takeSound() == te::PetSound::None, "miss is silent");
    check(pet.pressed({feet.x,feet.y-20}) && pet.takeSound() == te::PetSound::Chirp && pet.takeSound() == te::PetSound::None, "one chirp per hit");
    int tick = 0;
    while (pet.petFeet() && tick < 260) { pet.advance(.1F, {}); ++tick; }
    check(tick >= 150 && tick <= 251, "takes off after 15 to 25 seconds");
    for (int i=0; i<17; ++i) pet.advance(.1F, {});
    check(pet.petFeet() && std::abs(pet.petFeet()->x-feet.x)>50, "lands on a different perch");
    auto muted = config(te::EffectKind::Meowl);
    muted.interaction = false;
    pet.configure(muted);
    check(!pet.pressed({pet.petFeet()->x, feet.y-20}), "interaction switch disables clicks");
    te::LayeredEffect scene;
    scene.resize(640,240);
    const auto pets = std::array{config(te::EffectKind::Meowl), config(te::EffectKind::Petrick),
                                 config(te::EffectKind::Verity), config(te::EffectKind::Cat)};
    for (auto kind : {te::EffectKind::Snow, te::EffectKind::Rain, te::EffectKind::Stardust, te::EffectKind::Aquarium, te::EffectKind::BlackHole}) {
        scene.configure(config(kind), pets);
        for (int i=0; i<90; ++i) scene.advance(.1F, {});
        sane(*scene.foreground(), "four pets share weather");
    }
}

void testMeiMei() {
    using Mode = te::MeiMeiEffect::Mode;
    te::MeiMeiEffect pet(5);
    pet.configure(config(te::EffectKind::MeiMei));
    pet.resize(640, 240);
    pet.advance(.1F, {});
    const auto feet = pet.petFeet().value();
    const auto highest = [&] { return std::ranges::min(pet.frame().overlay, {}, &te::ShapeVertex::y).y; };
    check(highest() >= feet.y - 31 && highest() <= feet.y - 29, "stands about as tall as the cat");
    check(!pet.pressed({0, 0}), "a miss does nothing");
    check(pet.pressed({feet.x, feet.y - 12}) && pet.takeSound() == te::PetSound::Dance && pet.takeSound() == te::PetSound::None,
          "a click starts the tune once");
    check(pet.mode() == Mode::Dance, "a click starts the dance");
    for (int i = 0; i < 5; ++i) pet.advance(.1F, {});
    check(pet.pressed({feet.x, feet.y - 12}) && pet.takeSound() == te::PetSound::None, "a click mid-dance keeps the tune going");
    float low = feet.y;
    for (float t = .5F; t < te::MeiMeiEffect::danceTime - .05F; t += .05F) { pet.advance(.05F, {}); low = std::min(low, highest()); }
    check(pet.mode() == Mode::Dance, "the dance runs its full length");
    check(low < feet.y - 50, "notes rise above MeiMei while it dances");
    check(pet.petFeet()->x == feet.x, "dances on the spot");
    for (int i = 0; i < 3; ++i) pet.advance(.1F, {});
    check(pet.mode() == Mode::Idle, "back to standing after the bow");

    bool walked = false;
    for (int i = 0; i < 400; ++i) {
        pet.advance(.05F, {});
        walked = walked || pet.mode() == Mode::Walk;
        check(pet.x() >= 0 && pet.x() <= 640, "stays on screen");
    }
    check(walked && std::abs(pet.x() - feet.x) > 30, "strolls to another spot");

    auto muted = config(te::EffectKind::MeiMei);
    muted.interaction = false;
    pet.configure(muted);
    check(!pet.pressed({pet.x(), feet.y - 20}), "interaction switch disables clicks");

    te::MeiMeiEffect friendly(9);
    friendly.configure(config(te::EffectKind::MeiMei));
    friendly.resize(640, 240);
    friendly.advance(.1F, {});
    friendly.greetPet(-1);
    friendly.advance(.1F, {});
    check(friendly.mode() == Mode::Idle && friendly.petFeet(), "waves without leaving its spot");

    te::LayeredEffect scene;
    scene.resize(640, 240);
    const auto pets = std::array{config(te::EffectKind::MeiMei), config(te::EffectKind::Meowl), config(te::EffectKind::Petrick),
                                 config(te::EffectKind::Verity), config(te::EffectKind::Cat)};
    for (auto kind : {te::EffectKind::Snow, te::EffectKind::Rain, te::EffectKind::BlackHole}) {
        scene.configure(config(kind), pets);
        for (int i = 0; i < 90; ++i) scene.advance(.1F, {});
        sane(*scene.foreground(), "five pets share weather");
    }
}

void testLifecycle() {
    constexpr std::array kinds{te::EffectKind::Snow, te::EffectKind::BlackHole, te::EffectKind::Cat, te::EffectKind::Aquarium, te::EffectKind::Petrick, te::EffectKind::Verity, te::EffectKind::Meowl, te::EffectKind::MeiMei};
    for (auto kind : kinds) {
        auto effect = te::createEffect(kind);
        auto c = config(kind, 2);
        effect->configure(c);
        effect->advance(.016F, {});
        check(kind == te::EffectKind::Snow || !effect->needsAnimation(), "a scene without a size does not animate");
        for (auto size : {te::Vec2{900, 600}, te::Vec2{240, 180}, te::Vec2{3000, 1800}, te::Vec2{40, 30}, te::Vec2{0, 0}, te::Vec2{700, 500}}) {
            effect->resize(size.x, size.y);
            effect->setLoadScale(.3F);
            for (int i = 0; i < 30; ++i) effect->advance(i == 7 ? 5.F : .05F, {{size.x * .5F + float(i), size.y * .5F}, i % 3 != 0});
            effect->advance(.016F, {{std::numeric_limits<float>::quiet_NaN(), 0}, true});
            sane(effect->frame().overlay, "overlay geometry survives any size");
            sane(effect->frame().underlay, "underlay geometry survives any size");
            sane(effect->frame().detail, "detail geometry survives any size");
            check(effect->frame().overlay.size() + effect->frame().detail.size() + effect->frame().underlay.size() < 60000, "geometry stays within budget");
        }
        check(effect->needsAnimation() && (kind == te::EffectKind::Snow || !effect->frame().overlay.empty()), "an enabled scene draws");
        c.enabled = false;
        effect->configure(c);
        effect->advance(.016F, {});
        check(effect->frame().overlay.empty(), "a disabled scene draws nothing");
    }
    te::EffectConfig c;
    c.catCoat = 99; c.normalize();
    check(c.catCoat == 3, "coat index is clamped");
}
}

void testDarkCathedral() {
    te::DarkCathedralEffect scene(3);
    scene.configure(config(te::EffectKind::DarkCathedral));
    scene.resize(1330, 672);
    scene.advance(.05F, {});
    const auto& detail = scene.frame().detail;
    check(!detail.empty(), "the church and the moon are drawn");
    // Corners snap to whole points, hence a point of slack.
    check(std::all_of(detail.begin(), detail.end(), [&](const te::ShapeVertex& v) {
        return scene.inChurchArea({v.x, v.y}, 1) || scene.inMoonArea({v.x, v.y}, 1);
    }), "the church and the moon keep to their corners");
    check(std::any_of(detail.begin(), detail.end(), [](const te::ShapeVertex& v) { return v.y > 672 * .7F; }) &&
          std::any_of(detail.begin(), detail.end(), [](const te::ShapeVertex& v) { return v.y < 672 * .15F; }),
          "the church stands at the bottom and the moon hangs at the top");
    check(scene.churchScale() > .85F && scene.churchScale() <= 1, "a large window shows the church near its own size");
    const auto& glow = scene.frame().underlay;
    check(!glow.empty() && std::all_of(glow.begin(), glow.end(), [&](const te::ShapeVertex& v) {
        const float d = std::hypot(v.x - scene.moonCenter().x, v.y - scene.moonCenter().y);
        return d <= scene.moonGlow() + 4 && v.y >= 0 && v.x <= 1330;
    }), "the moon's glow is round and stays in the window");
    check(std::any_of(glow.begin(), glow.end(), [&](const te::ShapeVertex& v) { return !scene.inMoonArea({v.x, v.y}); }),
          "the glow may spill over the moon's corner");
    te::DarkCathedralEffect small(3);
    small.configure(config(te::EffectKind::DarkCathedral));
    small.resize(700, 420);
    small.advance(.05F, {});
    check(small.churchScale() > .3F && small.churchScale() < scene.churchScale(), "a small window shows a smaller church");
    check(std::all_of(small.frame().detail.begin(), small.frame().detail.end(), [&](const te::ShapeVertex& v) {
        return small.inChurchArea({v.x, v.y}, 1) || small.inMoonArea({v.x, v.y}, 1);
    }), "a small window keeps the corners too");
    const auto version = scene.frame().textureVersion;
    bool opened = false, frightened = false;
    std::size_t calm = scene.frame().overlay.size(), busiest = calm;
    for (int i = 0; i < 500 && !opened; ++i) {
        scene.advance(.05F, {{450, 300}, true});
        opened = scene.eyesOpen();
    }
    check(opened, "a wave of eyes comes within 25 seconds");
    for (int i = 0; i < 40; ++i) {
        scene.advance(.05F, {{450, 300}, true});
        frightened = frightened || scene.fright() > .5F;
        busiest = std::max(busiest, scene.frame().overlay.size());
    }
    check(frightened, "the pets are frightened while the eyes are open");
    check(busiest > calm + 300, "the eyes are drawn across the window");
    for (int i = 0; i < 100 && scene.eyesOpen(); ++i) scene.advance(.05F, {});
    check(!scene.eyesOpen() && scene.fright() == 0, "the eyes close and the fear passes");
    check(scene.frame().textureVersion == version, "the cathedral is not redrawn every frame");
    // Each wave types the next phrase, in turn.
    std::vector<std::string> said;
    for (int i = 0; i < 2400 && said.size() < 3; ++i) {
        const bool before = scene.eyesOpen();
        scene.advance(.05F, {});
        if (!before && scene.eyesOpen()) said.emplace_back(scene.phrase());
        if (!scene.eyesOpen()) check(scene.phrase().empty(), "no words between waves");
    }
    // The first wave above said "I see you".
    check(said == std::vector<std::string>{"are u scared?", "pray", "I see you"}, "the waves say: I see you, are u scared?, pray");
    scene.resize(1200, 700);
    check(scene.frame().textureVersion != version, "a new size redraws the cathedral");
}

int main() {
    try {
        testMeowl(); testMeowlSleep(); testMeiMei(); testDarkCathedral();
        testSprites(); testDevicePixelGrid(); testParade(); testFestiveSnow(); testBlackHole(); testCat(); testAquarium(); testPetrick(); testVerity(); testVerityQuizAndWeather(); testPetWeather(); testWeatherWithPet(); testPetGroupAndFootprints(); testLifecycle();
        std::cout << "PASS: " << checks << " assertions (sprites, New Year, black hole, cat, aquarium, Petrick, Verity, lifecycle)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
