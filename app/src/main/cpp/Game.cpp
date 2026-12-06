#include "Game.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.28318530718f;

constexpr float kIslandRadius = 900.0f;
constexpr float kWalkRadius = 840.0f;
constexpr Vec2 kMountainCenter{0.0f, -420.0f};
constexpr float kMountainRadius = 300.0f;
constexpr Vec2 kWreckCenter{230.0f, -120.0f};
constexpr float kWreckAngle = 0.92f;
constexpr Vec2 kCampCenter{0.0f, 140.0f};
constexpr float kFireRadius = 170.0f;
constexpr Vec2 kSpringCenter{-420.0f, 300.0f};
constexpr float kSpringRadius = 80.0f;

constexpr float kDayLength = 180.0f;
constexpr float kPlayerSpeed = 230.0f;
constexpr float kCompanionSpeed = 120.0f;
constexpr float kSurvivorRadius = 18.0f;
constexpr float kViewHeight = 900.0f;

constexpr Color kOcean{0.05f, 0.30f, 0.50f, 1.0f};
constexpr Color kShallow{0.12f, 0.52f, 0.66f, 1.0f};
constexpr Color kSand{0.89f, 0.79f, 0.56f, 1.0f};
constexpr Color kGrass{0.30f, 0.55f, 0.27f, 1.0f};
constexpr Color kDarkGrass{0.22f, 0.44f, 0.21f, 1.0f};
constexpr Color kWater{0.20f, 0.55f, 0.85f, 1.0f};
constexpr Color kMud{0.45f, 0.38f, 0.26f, 1.0f};
constexpr Color kRockDark{0.27f, 0.28f, 0.31f, 1.0f};
constexpr Color kRock{0.40f, 0.41f, 0.44f, 1.0f};
constexpr Color kRockLight{0.55f, 0.56f, 0.58f, 1.0f};
constexpr Color kSnow{0.93f, 0.95f, 0.97f, 1.0f};
constexpr Color kMetal{0.82f, 0.83f, 0.86f, 1.0f};
constexpr Color kMetalDark{0.58f, 0.60f, 0.64f, 1.0f};
constexpr Color kStripe{0.18f, 0.32f, 0.62f, 1.0f};
constexpr Color kWood{0.50f, 0.33f, 0.18f, 1.0f};
constexpr Color kWoodDark{0.33f, 0.21f, 0.11f, 1.0f};
constexpr Color kLeaf{0.18f, 0.48f, 0.20f, 1.0f};
constexpr Color kCoconut{0.40f, 0.26f, 0.12f, 1.0f};
constexpr Color kFlame{0.98f, 0.50f, 0.10f, 1.0f};
constexpr Color kFlameCore{1.0f, 0.85f, 0.30f, 1.0f};
constexpr Color kSkin{0.93f, 0.76f, 0.60f, 1.0f};
constexpr Color kDead{0.35f, 0.35f, 0.35f, 1.0f};
constexpr Color kShadow{0.0f, 0.0f, 0.0f, 0.25f};
constexpr Color kHealth{0.86f, 0.20f, 0.20f, 1.0f};
constexpr Color kHunger{0.95f, 0.60f, 0.15f, 1.0f};
constexpr Color kThirst{0.25f, 0.60f, 0.95f, 1.0f};
constexpr Color kPanel{0.0f, 0.0f, 0.0f, 0.45f};
constexpr Color kWhite{1.0f, 1.0f, 1.0f, 1.0f};

float clampStat(float value) {
    return std::clamp(value, 0.0f, 100.0f);
}

}

Game::Game() : random_(std::random_device{}()) {
    reset();
}

void Game::reset() {
    const Vec2 starts[4] = {{-40.0f, 190.0f}, {45.0f, 185.0f}, {-60.0f, 110.0f}, {65.0f, 105.0f}};
    const Color colors[4] = {
        {0.95f, 0.45f, 0.15f, 1.0f},
        {0.20f, 0.45f, 0.85f, 1.0f},
        {0.25f, 0.70f, 0.35f, 1.0f},
        {0.62f, 0.30f, 0.75f, 1.0f},
    };

    for (int i = 0; i < 4; ++i) {
        survivors_[i] = Survivor{};
        survivors_[i].position = starts[i];
        survivors_[i].target = starts[i];
        survivors_[i].color = colors[i];
    }

    palms_ = {
        {{-600.0f, -150.0f}},
        {{-650.0f, 80.0f}},
        {{-250.0f, 560.0f}},
        {{300.0f, 520.0f}},
        {{620.0f, 200.0f}},
        {{560.0f, -260.0f}},
        {{-120.0f, 700.0f}},
    };

    crates_ = {
        {{330.0f, -60.0f}},
        {{120.0f, -20.0f}},
        {{400.0f, -190.0f}},
    };

    active_ = 0;
    elapsed_ = 0.0f;
    timeOfDay_ = 0.3f;
    day_ = 1;
    gameOver_ = false;
    camera_ = survivors_[0].position;
}

void Game::onSurfaceCreated(int width, int height) {
    ready_ = renderer_.init();
    onResize(width, height);
}

void Game::onSurfaceDestroyed() {
    renderer_.shutdown();
    ready_ = false;
}

void Game::onResize(int width, int height) {
    width_ = std::max(width, 1);
    height_ = std::max(height, 1);
    zoom_ = static_cast<float>(height_) / kViewHeight;
}

void Game::onTouch(float x, float y, bool down) {
    if (!down) {
        touching_ = false;
        touchConsumed_ = false;
        return;
    }

    bool pressed = !touching_;
    touching_ = true;

    if (gameOver_) {
        if (pressed) {
            reset();
            touchConsumed_ = true;
        }
        return;
    }

    if (pressed) {
        int index = 0;
        if (portraitAt(x, y, index)) {
            if (survivors_[index].alive()) active_ = index;
            touchConsumed_ = true;
            return;
        }

        Vec2 world = screenToWorld(x, y);
        for (int i = 0; i < 4; ++i) {
            if (i != active_ && survivors_[i].alive() && distance(world, survivors_[i].position) < kSurvivorRadius * 2.0f) {
                active_ = i;
                survivors_[i].target = survivors_[i].position;
                touchConsumed_ = true;
                return;
            }
        }
    }

    if (touchConsumed_) return;
    survivors_[active_].target = clampToWalkable(screenToWorld(x, y));
}

void Game::update(float deltaTime) {
    if (gameOver_) return;

    elapsed_ += deltaTime;
    timeOfDay_ += deltaTime / kDayLength;
    if (timeOfDay_ >= 1.0f) {
        timeOfDay_ -= 1.0f;
        ++day_;
    }

    for (Palm& palm : palms_) {
        if (palm.coconuts >= 3) continue;
        palm.regrowTimer += deltaTime;
        if (palm.regrowTimer >= 25.0f) {
            palm.regrowTimer = 0.0f;
            ++palm.coconuts;
        }
    }

    for (int i = 0; i < 4; ++i) {
        updateSurvivor(survivors_[i], i == active_, deltaTime);
    }

    if (!survivors_[active_].alive()) {
        for (int i = 0; i < 4; ++i) {
            if (survivors_[i].alive()) {
                active_ = i;
                break;
            }
        }
    }

    gameOver_ = std::none_of(survivors_.begin(), survivors_.end(), [](const Survivor& survivor) {
        return survivor.alive();
    });

    float follow = std::min(1.0f, deltaTime * 5.0f);
    camera_ += (survivors_[active_].position - camera_) * follow;
}

void Game::updateSurvivor(Survivor& survivor, bool controlled, float deltaTime) {
    if (!survivor.alive()) return;

    survivor.hunger -= 0.45f * deltaTime;
    survivor.thirst -= 0.7f * deltaTime;

    if (distance(survivor.position, kSpringCenter) < kSpringRadius) survivor.thirst += 18.0f * deltaTime;
    if (survivor.hunger <= 0.0f) survivor.health -= 1.5f * deltaTime;
    if (survivor.thirst <= 0.0f) survivor.health -= 2.5f * deltaTime;
    if (isNight() && distance(survivor.position, kCampCenter) > kFireRadius) survivor.health -= 0.8f * deltaTime;
    if (survivor.hunger > 60.0f && survivor.thirst > 60.0f) survivor.health += 0.6f * deltaTime;

    survivor.health = clampStat(survivor.health);
    survivor.hunger = clampStat(survivor.hunger);
    survivor.thirst = clampStat(survivor.thirst);
    if (!survivor.alive()) return;

    if (!controlled) think(survivor, deltaTime);

    Vec2 delta = survivor.target - survivor.position;
    float remaining = length(delta);
    if (remaining > 2.0f) {
        float speed = controlled ? kPlayerSpeed : kCompanionSpeed;
        float step = std::min(remaining, speed * deltaTime);
        survivor.position = clampToWalkable(survivor.position + delta * (step / remaining));
    }

    survivor.interactCooldown = std::max(0.0f, survivor.interactCooldown - deltaTime);
    if (survivor.interactCooldown <= 0.0f) interact(survivor);
}

void Game::think(Survivor& survivor, float deltaTime) {
    survivor.thinkTimer -= deltaTime;

    if (survivor.task == Task::Drink && survivor.thirst >= 95.0f) survivor.task = Task::Idle;
    if (survivor.task == Task::Eat && survivor.hunger >= 90.0f) survivor.task = Task::Idle;

    if (survivor.task == Task::Idle) {
        if (survivor.thirst < 40.0f) {
            survivor.task = Task::Drink;
        } else if (survivor.hunger < 40.0f) {
            survivor.task = Task::Eat;
        }
    }

    if (survivor.task == Task::Drink) {
        survivor.target = kSpringCenter;
        return;
    }

    if (survivor.task == Task::Eat) {
        const Palm* palm = nearestPalmWithCoconuts(survivor.position);
        if (palm) {
            survivor.target = palm->position;
            return;
        }
        survivor.task = Task::Idle;
    }

    if (isNight()) {
        if (distance(survivor.target, kCampCenter) > kFireRadius * 0.6f) {
            survivor.target = kCampCenter + randomOffset(kFireRadius * 0.5f);
        }
        return;
    }

    if (survivor.thinkTimer <= 0.0f) {
        std::uniform_real_distribution<float> wait(3.0f, 7.0f);
        survivor.thinkTimer = wait(random_);
        survivor.target = clampToWalkable(kCampCenter + randomOffset(260.0f));
    }
}

void Game::interact(Survivor& survivor) {
    for (Palm& palm : palms_) {
        if (palm.coconuts > 0 && survivor.hunger < 90.0f && distance(survivor.position, palm.position) < 60.0f) {
            --palm.coconuts;
            survivor.hunger = clampStat(survivor.hunger + 30.0f);
            survivor.interactCooldown = 0.8f;
            return;
        }
    }

    for (Crate& crate : crates_) {
        if (!crate.opened && distance(survivor.position, crate.position) < 55.0f &&
            (survivor.health < 90.0f || survivor.hunger < 90.0f)) {
            crate.opened = true;
            survivor.health = clampStat(survivor.health + 35.0f);
            survivor.hunger = clampStat(survivor.hunger + 20.0f);
            survivor.interactCooldown = 0.8f;
            return;
        }
    }
}

const Palm* Game::nearestPalmWithCoconuts(Vec2 position) const {
    const Palm* best = nullptr;
    float bestDistance = 0.0f;
    for (const Palm& palm : palms_) {
        if (palm.coconuts <= 0) continue;
        float current = distance(position, palm.position);
        if (!best || current < bestDistance) {
            best = &palm;
            bestDistance = current;
        }
    }
    return best;
}

Vec2 Game::screenToWorld(float x, float y) const {
    Vec2 center{static_cast<float>(width_) * 0.5f, static_cast<float>(height_) * 0.5f};
    return camera_ + (Vec2{x, y} - center) / zoom_;
}

Vec2 Game::clampToWalkable(Vec2 position) const {
    float fromCenter = length(position);
    if (fromCenter > kWalkRadius) position = position * (kWalkRadius / fromCenter);

    Vec2 fromMountain = position - kMountainCenter;
    float mountainDistance = length(fromMountain);
    float limit = kMountainRadius + kSurvivorRadius;
    if (mountainDistance < limit) {
        if (mountainDistance < 0.001f) {
            fromMountain = {0.0f, 1.0f};
            mountainDistance = 1.0f;
        }
        position = kMountainCenter + fromMountain * (limit / mountainDistance);
    }
    return position;
}

Vec2 Game::randomOffset(float maxRadius) {
    std::uniform_real_distribution<float> angle(0.0f, kTwoPi);
    std::uniform_real_distribution<float> radius(0.0f, maxRadius);
    return fromAngle(angle(random_)) * radius(random_);
}

float Game::daylight() const {
    return 0.5f - 0.5f * std::cos(timeOfDay_ * kTwoPi);
}

bool Game::isNight() const {
    return daylight() < 0.25f;
}

float Game::uiScale() const {
    return static_cast<float>(height_) / 720.0f;
}

bool Game::portraitAt(float x, float y, int& index) const {
    float ui = uiScale();
    float size = 56.0f * ui;
    float gap = 12.0f * ui;
    float top = 24.0f * ui;
    for (int i = 0; i < 4; ++i) {
        float left = static_cast<float>(width_) - 24.0f * ui - static_cast<float>(4 - i) * size - static_cast<float>(3 - i) * gap;
        if (x >= left && x <= left + size && y >= top && y <= top + size) {
            index = i;
            return true;
        }
    }
    return false;
}

void Game::render() {
    if (!ready_) return;

    renderer_.beginFrame(width_, height_, kOcean);
    renderer_.setWorldView(camera_, zoom_);
    renderWorld();
    renderNight();
    renderer_.setScreenView();
    renderHud();
}

void Game::renderWorld() {
    float wave = std::sin(elapsed_ * 0.8f) * 12.0f;
    renderer_.circle({0.0f, 0.0f}, kIslandRadius + 80.0f + wave, kShallow, 96);
    renderer_.circle({0.0f, 0.0f}, kIslandRadius, kSand, 96);
    renderer_.circle({0.0f, 0.0f}, kIslandRadius - 110.0f, kGrass, 96);
    renderer_.circle({-300.0f, -100.0f}, 220.0f, kDarkGrass, 48);
    renderer_.circle({320.0f, 330.0f}, 180.0f, kDarkGrass, 48);

    renderer_.circle(kSpringCenter, kSpringRadius + 14.0f, kMud, 40);
    renderer_.circle(kSpringCenter, kSpringRadius, kWater, 40);
    renderer_.circle(kSpringCenter + Vec2{-20.0f, -18.0f}, 22.0f, withAlpha(kWhite, 0.2f), 20);

    renderer_.circle(kMountainCenter, kMountainRadius + 24.0f, kRockDark, 64);
    renderer_.circle(kMountainCenter, kMountainRadius, kRock, 64);
    renderer_.circle(kMountainCenter + Vec2{-30.0f, -20.0f}, 200.0f, kRockLight, 48);
    renderer_.circle(kMountainCenter + Vec2{-40.0f, -30.0f}, 85.0f, kSnow, 32);

    renderWreck();

    for (const Crate& crate : crates_) {
        Vec2 size{44.0f, 44.0f};
        Vec2 corner = crate.position - size * 0.5f;
        renderer_.circle(crate.position + Vec2{5.0f, 7.0f}, 26.0f, kShadow, 20);
        renderer_.rect(corner, size, crate.opened ? kWoodDark : kWood);
        if (!crate.opened) {
            renderer_.rotatedRect(crate.position, {56.0f, 6.0f}, kPi * 0.25f, kWoodDark);
            renderer_.rotatedRect(crate.position, {56.0f, 6.0f}, -kPi * 0.25f, kWoodDark);
        }
    }

    renderCamp();

    for (const Palm& palm : palms_) {
        renderer_.circle(palm.position + Vec2{14.0f, 18.0f}, 48.0f, kShadow, 24);
        for (int i = 0; i < 5; ++i) {
            Vec2 offset = fromAngle(kTwoPi * static_cast<float>(i) / 5.0f + 0.3f) * 24.0f;
            renderer_.circle(palm.position + offset, 28.0f, kLeaf, 20);
        }
        renderer_.circle(palm.position, 14.0f, kWood, 16);
        for (int i = 0; i < palm.coconuts; ++i) {
            Vec2 offset = fromAngle(kTwoPi * static_cast<float>(i) / 3.0f) * 14.0f;
            renderer_.circle(palm.position + offset, 8.0f, kCoconut, 12);
        }
    }

    renderSurvivors();
}

void Game::renderWreck() {
    Vec2 axis = fromAngle(kWreckAngle);
    Vec2 nose = kWreckCenter - axis * 150.0f;

    renderer_.circle(kWreckCenter, 170.0f, withAlpha({0.10f, 0.09f, 0.08f, 1.0f}, 0.35f), 40);
    renderer_.rotatedRect(kWreckCenter + Vec2{6.0f, 8.0f}, {300.0f, 64.0f}, kWreckAngle, kShadow);
    renderer_.rotatedRect(kWreckCenter + Vec2{-20.0f, 25.0f}, {60.0f, 280.0f}, kWreckAngle + 0.15f, kMetalDark);
    renderer_.rotatedRect(kWreckCenter, {300.0f, 64.0f}, kWreckAngle, kMetal);
    renderer_.rotatedRect(kWreckCenter, {280.0f, 12.0f}, kWreckAngle, kStripe);
    renderer_.circle(nose, 34.0f, kMetalDark, 24);

    Vec2 tail = kWreckCenter + Vec2{150.0f, 210.0f};
    renderer_.rotatedRect(tail, {100.0f, 44.0f}, 0.35f, kMetal);
    renderer_.rotatedRect(tail + Vec2{10.0f, -6.0f}, {24.0f, 80.0f}, 0.35f, kMetalDark);

    const Vec2 debris[5] = {{60.0f, 40.0f}, {300.0f, 80.0f}, {420.0f, -40.0f}, {180.0f, 60.0f}, {90.0f, -200.0f}};
    for (int i = 0; i < 5; ++i) {
        renderer_.rotatedRect(debris[i], {26.0f, 12.0f}, static_cast<float>(i) * 1.3f, kMetalDark);
    }

    for (int i = 0; i < 6; ++i) {
        float t = std::fmod(elapsed_ * 0.25f + static_cast<float>(i) / 6.0f, 1.0f);
        Vec2 puff = nose + Vec2{t * 60.0f, -t * 260.0f};
        renderer_.circle(puff, 20.0f + t * 45.0f, {0.35f, 0.35f, 0.37f, (1.0f - t) * 0.35f}, 24);
    }
}

void Game::renderCamp() {
    renderer_.circle(kCampCenter, kFireRadius, withAlpha(kSand, 0.35f), 48);
    renderer_.rotatedRect(kCampCenter + Vec2{0.0f, -75.0f}, {90.0f, 20.0f}, 0.0f, kWood);
    renderer_.rotatedRect(kCampCenter + Vec2{0.0f, 75.0f}, {90.0f, 20.0f}, 0.0f, kWood);
    renderer_.rotatedRect(kCampCenter + Vec2{-80.0f, 0.0f}, {20.0f, 90.0f}, 0.0f, kWood);

    renderer_.circle(kCampCenter, 30.0f, kRockDark, 20);
    renderer_.rotatedRect(kCampCenter, {54.0f, 12.0f}, 0.6f, kWoodDark);
    renderer_.rotatedRect(kCampCenter, {54.0f, 12.0f}, -0.6f, kWoodDark);

    float flicker = std::sin(elapsed_ * 12.0f) * 3.0f + std::sin(elapsed_ * 7.3f) * 2.0f;
    renderer_.circle(kCampCenter, 20.0f + flicker, kFlame, 20);
    renderer_.circle(kCampCenter, 10.0f + flicker * 0.5f, kFlameCore, 16);
}

void Game::renderSurvivors() {
    const Survivor& controlled = survivors_[active_];
    if (controlled.alive() && distance(controlled.position, controlled.target) > 10.0f) {
        renderer_.circle(controlled.target, 10.0f, withAlpha(kWhite, 0.4f), 16);
    }

    for (int i = 0; i < 4; ++i) {
        const Survivor& survivor = survivors_[i];
        Vec2 position = survivor.position;
        renderer_.circle(position + Vec2{4.0f, 6.0f}, kSurvivorRadius, kShadow, 20);

        if (!survivor.alive()) {
            renderer_.rotatedRect(position, {44.0f, 20.0f}, 0.4f, kDead);
            continue;
        }

        if (i == active_) renderer_.circle(position, kSurvivorRadius + 8.0f, withAlpha(kWhite, 0.8f), 24);
        renderer_.circle(position, kSurvivorRadius, survivor.color, 24);
        renderer_.circle(position + Vec2{0.0f, -3.0f}, 9.0f, kSkin, 16);

        if (i != active_) {
            Vec2 barPosition = position + Vec2{-20.0f, -38.0f};
            renderer_.rect(barPosition, {40.0f, 6.0f}, kPanel);
            renderer_.rect(barPosition, {40.0f * survivor.health / 100.0f, 6.0f}, kHealth);
        }
    }
}

void Game::renderNight() {
    float darkness = std::clamp((0.45f - daylight()) / 0.45f, 0.0f, 1.0f) * 0.65f;
    if (darkness <= 0.0f) return;

    renderer_.setScreenView();
    renderer_.rect({0.0f, 0.0f}, {static_cast<float>(width_), static_cast<float>(height_)}, {0.02f, 0.03f, 0.12f, darkness});

    renderer_.setWorldView(camera_, zoom_);
    float pulse = 1.0f + std::sin(elapsed_ * 6.0f) * 0.04f;
    renderer_.circle(kCampCenter, kFireRadius * pulse, withAlpha(kFlame, darkness * 0.18f), 48);
    renderer_.circle(kCampCenter, kFireRadius * 0.55f * pulse, withAlpha(kFlameCore, darkness * 0.22f), 40);
}

void Game::renderHud() {
    float ui = uiScale();
    const Survivor& survivor = survivors_[active_];

    const float values[3] = {survivor.health, survivor.hunger, survivor.thirst};
    const Color colors[3] = {kHealth, kHunger, kThirst};
    float left = 24.0f * ui;
    float barWidth = 240.0f * ui;
    float barHeight = 16.0f * ui;
    for (int i = 0; i < 3; ++i) {
        float top = 24.0f * ui + static_cast<float>(i) * 30.0f * ui;
        renderer_.circle({left + 9.0f * ui, top + barHeight * 0.5f}, 9.0f * ui, colors[i], 16);
        Vec2 barPosition{left + 26.0f * ui, top};
        renderer_.rect(barPosition - Vec2{3.0f * ui, 3.0f * ui}, {barWidth + 6.0f * ui, barHeight + 6.0f * ui}, kPanel);
        renderer_.rect(barPosition, {barWidth * values[i] / 100.0f, barHeight}, colors[i]);
    }

    float size = 56.0f * ui;
    float gap = 12.0f * ui;
    float top = 24.0f * ui;
    for (int i = 0; i < 4; ++i) {
        const Survivor& member = survivors_[i];
        float x = static_cast<float>(width_) - 24.0f * ui - static_cast<float>(4 - i) * size - static_cast<float>(3 - i) * gap;
        if (i == active_) renderer_.rect({x - 4.0f * ui, top - 4.0f * ui}, {size + 8.0f * ui, size + 8.0f * ui}, kWhite);
        renderer_.rect({x, top}, {size, size}, member.alive() ? member.color : kDead);
        renderer_.circle({x + size * 0.5f, top + size * 0.45f}, size * 0.22f, kSkin, 16);
        renderer_.rect({x, top + size + 6.0f * ui}, {size, 6.0f * ui}, kPanel);
        renderer_.rect({x, top + size + 6.0f * ui}, {size * member.health / 100.0f, 6.0f * ui}, kHealth);
        if (!member.alive()) renderer_.rect({x, top}, {size, size}, {0.0f, 0.0f, 0.0f, 0.55f});
    }

    Vec2 sky{static_cast<float>(width_) * 0.5f, 40.0f * ui};
    if (isNight()) {
        renderer_.circle(sky, 18.0f * ui, {0.90f, 0.92f, 1.0f, 1.0f}, 24);
        renderer_.circle(sky + Vec2{7.0f * ui, -5.0f * ui}, 15.0f * ui, {0.10f, 0.12f, 0.25f, 1.0f}, 24);
    } else {
        renderer_.circle(sky, 22.0f * ui, withAlpha(kFlameCore, 0.35f), 24);
        renderer_.circle(sky, 16.0f * ui, kFlameCore, 24);
    }

    int dots = std::min(day_, 10);
    float dotSpacing = 14.0f * ui;
    float dotStart = sky.x - dotSpacing * static_cast<float>(dots - 1) * 0.5f;
    for (int i = 0; i < dots; ++i) {
        renderer_.circle({dotStart + dotSpacing * static_cast<float>(i), 76.0f * ui}, 4.0f * ui, kWhite, 12);
    }

    if (gameOver_) {
        renderer_.rect({0.0f, 0.0f}, {static_cast<float>(width_), static_cast<float>(height_)}, {0.45f, 0.02f, 0.02f, 0.45f});
        renderer_.circle({static_cast<float>(width_) * 0.5f, static_cast<float>(height_) * 0.5f}, 60.0f * ui, withAlpha(kWhite, 0.85f), 40);
        renderer_.triangle(
            {static_cast<float>(width_) * 0.5f - 18.0f * ui, static_cast<float>(height_) * 0.5f - 28.0f * ui},
            {static_cast<float>(width_) * 0.5f - 18.0f * ui, static_cast<float>(height_) * 0.5f + 28.0f * ui},
            {static_cast<float>(width_) * 0.5f + 30.0f * ui, static_cast<float>(height_) * 0.5f},
            {0.45f, 0.02f, 0.02f, 1.0f});
    }
}
