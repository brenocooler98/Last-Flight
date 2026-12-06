#pragma once

#include <cmath>

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float xValue, float yValue) : x(xValue), y(yValue) {}

    constexpr Vec2 operator+(Vec2 other) const { return {x + other.x, y + other.y}; }
    constexpr Vec2 operator-(Vec2 other) const { return {x - other.x, y - other.y}; }
    constexpr Vec2 operator*(float scalar) const { return {x * scalar, y * scalar}; }
    constexpr Vec2 operator/(float scalar) const { return {x / scalar, y / scalar}; }

    Vec2& operator+=(Vec2 other) {
        x += other.x;
        y += other.y;
        return *this;
    }
};

inline float length(Vec2 value) {
    return std::sqrt(value.x * value.x + value.y * value.y);
}

inline float distance(Vec2 a, Vec2 b) {
    return length(a - b);
}

inline Vec2 fromAngle(float angle) {
    return {std::cos(angle), std::sin(angle)};
}

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

inline Color withAlpha(Color color, float alpha) {
    color.a = alpha;
    return color;
}
