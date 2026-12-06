#include "Renderer.h"

#include <cmath>

namespace {

const char* kVertexShader = R"(
attribute vec2 aPosition;
uniform vec4 uTransform;
void main() {
    gl_Position = vec4(aPosition * uTransform.xy + uTransform.zw, 0.0, 1.0);
}
)";

const char* kFragmentShader = R"(
precision mediump float;
uniform vec4 uColor;
void main() {
    gl_FragColor = uColor;
}
)";

constexpr float kTwoPi = 6.28318530718f;

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

}

bool Renderer::init() {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!vertexShader || !fragmentShader) {
        if (vertexShader) glDeleteShader(vertexShader);
        if (fragmentShader) glDeleteShader(fragmentShader);
        return false;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glBindAttribLocation(program_, 0, "aPosition");
    glLinkProgram(program_);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (!linked) {
        glDeleteProgram(program_);
        program_ = 0;
        return false;
    }

    transformLocation_ = glGetUniformLocation(program_, "uTransform");
    colorLocation_ = glGetUniformLocation(program_, "uColor");

    glUseProgram(program_);
    glEnableVertexAttribArray(0);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return true;
}

void Renderer::shutdown() {
    if (program_) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}

void Renderer::beginFrame(int width, int height, Color clear) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
    glViewport(0, 0, width_, height_);
    glClearColor(clear.r, clear.g, clear.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::setWorldView(Vec2 camera, float zoom) {
    float scaleX = 2.0f * zoom / static_cast<float>(width_);
    float scaleY = -2.0f * zoom / static_cast<float>(height_);
    glUniform4f(transformLocation_, scaleX, scaleY, -camera.x * scaleX, -camera.y * scaleY);
}

void Renderer::setScreenView() {
    float scaleX = 2.0f / static_cast<float>(width_);
    float scaleY = -2.0f / static_cast<float>(height_);
    glUniform4f(transformLocation_, scaleX, scaleY, -1.0f, 1.0f);
}

void Renderer::rect(Vec2 position, Vec2 size, Color color) {
    const float vertices[] = {
        position.x, position.y,
        position.x + size.x, position.y,
        position.x, position.y + size.y,
        position.x + size.x, position.y + size.y,
    };
    draw(GL_TRIANGLE_STRIP, vertices, 4, color);
}

void Renderer::rotatedRect(Vec2 center, Vec2 size, float angle, Color color) {
    float cosine = std::cos(angle);
    float sine = std::sin(angle);
    float halfX = size.x * 0.5f;
    float halfY = size.y * 0.5f;
    const Vec2 corners[4] = {{-halfX, -halfY}, {halfX, -halfY}, {-halfX, halfY}, {halfX, halfY}};
    float vertices[8];
    for (int i = 0; i < 4; ++i) {
        vertices[i * 2] = center.x + corners[i].x * cosine - corners[i].y * sine;
        vertices[i * 2 + 1] = center.y + corners[i].x * sine + corners[i].y * cosine;
    }
    draw(GL_TRIANGLE_STRIP, vertices, 4, color);
}

void Renderer::circle(Vec2 center, float radius, Color color, int segments) {
    vertices_.clear();
    vertices_.reserve(static_cast<size_t>(segments + 2) * 2);
    vertices_.push_back(center.x);
    vertices_.push_back(center.y);
    for (int i = 0; i <= segments; ++i) {
        float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(segments);
        vertices_.push_back(center.x + std::cos(angle) * radius);
        vertices_.push_back(center.y + std::sin(angle) * radius);
    }
    draw(GL_TRIANGLE_FAN, vertices_.data(), segments + 2, color);
}

void Renderer::triangle(Vec2 a, Vec2 b, Vec2 c, Color color) {
    const float vertices[] = {a.x, a.y, b.x, b.y, c.x, c.y};
    draw(GL_TRIANGLES, vertices, 3, color);
}

void Renderer::draw(GLenum mode, const float* vertices, int count, Color color) {
    glUniform4f(colorLocation_, color.r, color.g, color.b, color.a);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, vertices);
    glDrawArrays(mode, 0, count);
}
