#pragma once

#include <array>
#include <random>
#include <vector>

#include "Math.h"
#include "Renderer.h"

enum class Task {
    Idle,
    Drink,
    Eat,
};

struct Survivor {
    Vec2 position;
    Vec2 target;
    Color color;
    float health = 100.0f;
    float hunger = 100.0f;
    float thirst = 100.0f;
    float thinkTimer = 0.0f;
    float interactCooldown = 0.0f;
    Task task = Task::Idle;

    bool alive() const { return health > 0.0f; }
};

struct Palm {
    Vec2 position;
    int coconuts = 3;
    float regrowTimer = 0.0f;
};

struct Crate {
    Vec2 position;
    bool opened = false;
};

class Game {
public:
    Game();

    void onSurfaceCreated(int width, int height);
    void onSurfaceDestroyed();
    void onResize(int width, int height);
    void onTouch(float x, float y, bool down);

    void update(float deltaTime);
    void render();

private:
    void reset();
    void updateSurvivor(Survivor& survivor, bool controlled, float deltaTime);
    void think(Survivor& survivor, float deltaTime);
    void interact(Survivor& survivor);
    const Palm* nearestPalmWithCoconuts(Vec2 position) const;

    Vec2 screenToWorld(float x, float y) const;
    Vec2 clampToWalkable(Vec2 position) const;
    Vec2 randomOffset(float maxRadius);
    float daylight() const;
    bool isNight() const;
    float uiScale() const;
    bool portraitAt(float x, float y, int& index) const;

    void renderWorld();
    void renderWreck();
    void renderCamp();
    void renderSurvivors();
    void renderNight();
    void renderHud();

    Renderer renderer_;
    bool ready_ = false;
    int width_ = 1;
    int height_ = 1;
    float zoom_ = 1.0f;
    Vec2 camera_;

    std::array<Survivor, 4> survivors_;
    int active_ = 0;
    std::vector<Palm> palms_;
    std::vector<Crate> crates_;
    std::mt19937 random_;

    float elapsed_ = 0.0f;
    float timeOfDay_ = 0.3f;
    int day_ = 1;
    bool gameOver_ = false;
    bool touching_ = false;
    bool touchConsumed_ = false;
};
