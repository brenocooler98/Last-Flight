#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include <algorithm>
#include <chrono>

#include "Game.h"

namespace {

struct Engine {
    android_app* app = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0;
    int height = 0;
    bool focused = false;
    Game game;
};

void terminateDisplay(Engine& engine) {
    if (engine.display != EGL_NO_DISPLAY) {
        if (engine.context != EGL_NO_CONTEXT && engine.surface != EGL_NO_SURFACE) {
            engine.game.onSurfaceDestroyed();
        }
        eglMakeCurrent(engine.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (engine.context != EGL_NO_CONTEXT) eglDestroyContext(engine.display, engine.context);
        if (engine.surface != EGL_NO_SURFACE) eglDestroySurface(engine.display, engine.surface);
        eglTerminate(engine.display);
    }
    engine.display = EGL_NO_DISPLAY;
    engine.surface = EGL_NO_SURFACE;
    engine.context = EGL_NO_CONTEXT;
}

bool initDisplay(Engine& engine) {
    const EGLint configAttributes[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_NONE,
    };
    const EGLint contextAttributes[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};

    engine.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (engine.display == EGL_NO_DISPLAY || !eglInitialize(engine.display, nullptr, nullptr)) {
        engine.display = EGL_NO_DISPLAY;
        return false;
    }

    EGLConfig config = nullptr;
    EGLint configCount = 0;
    if (!eglChooseConfig(engine.display, configAttributes, &config, 1, &configCount) || configCount == 0) {
        terminateDisplay(engine);
        return false;
    }

    engine.surface = eglCreateWindowSurface(engine.display, config, engine.app->window, nullptr);
    engine.context = eglCreateContext(engine.display, config, EGL_NO_CONTEXT, contextAttributes);
    if (engine.surface == EGL_NO_SURFACE || engine.context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(engine.display, engine.surface, engine.surface, engine.context)) {
        terminateDisplay(engine);
        return false;
    }

    eglSwapInterval(engine.display, 1);
    eglQuerySurface(engine.display, engine.surface, EGL_WIDTH, &engine.width);
    eglQuerySurface(engine.display, engine.surface, EGL_HEIGHT, &engine.height);
    engine.game.onSurfaceCreated(engine.width, engine.height);
    return true;
}

void handleCommand(android_app* app, int32_t command) {
    Engine& engine = *static_cast<Engine*>(app->userData);
    switch (command) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) initDisplay(engine);
            break;
        case APP_CMD_TERM_WINDOW:
            terminateDisplay(engine);
            break;
        case APP_CMD_GAINED_FOCUS:
            engine.focused = true;
            break;
        case APP_CMD_LOST_FOCUS:
            engine.focused = false;
            break;
        default:
            break;
    }
}

int32_t handleInput(android_app* app, AInputEvent* event) {
    if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return 0;

    Engine& engine = *static_cast<Engine*>(app->userData);
    int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    float x = AMotionEvent_getX(event, 0);
    float y = AMotionEvent_getY(event, 0);

    switch (action) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_MOVE:
            engine.game.onTouch(x, y, true);
            break;
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_CANCEL:
            engine.game.onTouch(x, y, false);
            break;
        default:
            break;
    }
    return 1;
}

}

void android_main(android_app* app) {
    Engine engine;
    engine.app = app;
    app->userData = &engine;
    app->onAppCmd = handleCommand;
    app->onInputEvent = handleInput;

    auto previous = std::chrono::steady_clock::now();

    while (!app->destroyRequested) {
        int events = 0;
        android_poll_source* source = nullptr;
        bool animating = engine.display != EGL_NO_DISPLAY && engine.focused;

        while (ALooper_pollOnce(animating ? 0 : -1, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app, source);
            if (app->destroyRequested) break;
            animating = engine.display != EGL_NO_DISPLAY && engine.focused;
        }

        if (app->destroyRequested) break;

        auto now = std::chrono::steady_clock::now();
        float deltaTime = std::chrono::duration<float>(now - previous).count();
        previous = now;

        if (engine.display == EGL_NO_DISPLAY) continue;

        EGLint width = 0;
        EGLint height = 0;
        eglQuerySurface(engine.display, engine.surface, EGL_WIDTH, &width);
        eglQuerySurface(engine.display, engine.surface, EGL_HEIGHT, &height);
        if (width != engine.width || height != engine.height) {
            engine.width = width;
            engine.height = height;
            engine.game.onResize(width, height);
        }

        if (engine.focused) engine.game.update(std::min(deltaTime, 0.05f));
        engine.game.render();
        eglSwapBuffers(engine.display, engine.surface);
    }

    terminateDisplay(engine);
}
