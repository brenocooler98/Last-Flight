#pragma once

#include <GLES2/gl2.h>

#include <vector>

#include "Math.h"

class Renderer {
public:
    bool init();
    void shutdown();

    void beginFrame(int width, int height, Color clear);
    void setWorldView(Vec2 camera, float zoom);
    void setScreenView();

    void rect(Vec2 position, Vec2 size, Color color);
    void rotatedRect(Vec2 center, Vec2 size, float angle, Color color);
    void circle(Vec2 center, float radius, Color color, int segments = 32);
    void triangle(Vec2 a, Vec2 b, Vec2 c, Color color);

private:
    void draw(GLenum mode, const float* vertices, int count, Color color);

    GLuint program_ = 0;
    GLint transformLocation_ = -1;
    GLint colorLocation_ = -1;
    int width_ = 1;
    int height_ = 1;
    std::vector<float> vertices_;
};
