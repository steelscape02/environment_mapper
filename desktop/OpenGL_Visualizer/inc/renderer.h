#pragma once
#include "pointQueue.h"
#include <glm/glm.hpp>
#include <cstddef>

struct GLFWwindow;

class Renderer {
public:
    Renderer(PointQueue& queue,
             int width = 1280, int height = 720,
             std::size_t maxPoints = 1'000'000);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void run();   // blocks until the window is closed

private:
    void initWindow(int w, int h);
    void initGL();
    void uploadPending();
    void draw();

    static unsigned int compile(unsigned int type, const char* src);
    static void onCursor(GLFWwindow* w, double x, double y);
    static void onScroll(GLFWwindow* w, double dx, double dy);
    static void onMouseButton(GLFWwindow* w, int button, int action, int mods);

    PointQueue& queue_;
    GLFWwindow* window_ = nullptr;

    unsigned int vao_ = 0, vbo_ = 0, program_ = 0;
    int mvpLoc_ = -1;

    // Ring buffer state: new points overwrite the oldest once full
    std::size_t maxPoints_;
    std::size_t head_  = 0;
    std::size_t count_ = 0;

    // Orbit camera (Y-up, matches frameToPoint)
    float yaw_   = glm::radians(45.0f);
    float pitch_ = glm::radians(25.0f);
    float dist_  = 500.0f;          // sensor units (cm if TF-series)
    bool  dragging_ = false;
    double lastX_ = 0, lastY_ = 0;
};