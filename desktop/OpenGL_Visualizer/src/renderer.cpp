// #include "renderer.h"
// #include <glad/glad.h>        // GLEW: #include <GL/glew.h>
// #include <GLFW/glfw3.h>
// #include <glm/gtc/matrix_transform.hpp>
// #include <glm/gtc/type_ptr.hpp>
// #include <algorithm>
// #include <cmath>
// #include <stdexcept>
// #include <vector>

// static const char* kVert = R"(
// #version 330 core
// layout(location = 0) in vec3 aPos;
// uniform mat4 uMVP;
// out float vRange;
// void main() {
//     gl_Position = uMVP * vec4(aPos, 1.0);
//     vRange = length(aPos);
//     gl_PointSize = 3.0;
// }
// )";

// static const char* kFrag = R"(
// #version 330 core
// in float vRange;
// out vec4 FragColor;
// void main() {
//     // Simple range-based coloring: near = blue, far = red (scaled to ~1000 units)
//     float t = clamp(vRange / 1000.0, 0.0, 1.0);
//     FragColor = vec4(t, 0.3, 1.0 - t, 1.0);
// }
// )";

// Renderer::Renderer(PointQueue& queue, int width, int height, std::size_t maxPoints)
//     : queue_(queue), maxPoints_(maxPoints)
// {
//     initWindow(width, height);
//     initGL();
// }

// Renderer::~Renderer()
// {
//     if (program_) glDeleteProgram(program_);
//     if (vbo_)     glDeleteBuffers(1, &vbo_);
//     if (vao_)     glDeleteVertexArrays(1, &vao_);
//     if (window_)  glfwDestroyWindow(window_);
//     glfwTerminate();
// }

// void Renderer::initWindow(int w, int h)
// {
//     if (!glfwInit())
//         throw std::runtime_error("glfwInit failed");

//     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
//     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
//     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

//     window_ = glfwCreateWindow(w, h, "LiDAR Point Cloud", nullptr, nullptr);
//     if (!window_)
//         throw std::runtime_error("glfwCreateWindow failed");

//     glfwMakeContextCurrent(window_);
//     glfwSwapInterval(1);

//     glfwSetWindowUserPointer(window_, this);
//     glfwSetCursorPosCallback(window_, onCursor);
//     glfwSetScrollCallback(window_, onScroll);
//     glfwSetMouseButtonCallback(window_, onMouseButton);

//     if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))   // GLEW: glewInit()
//         throw std::runtime_error("GL loader failed");
// }

// void Renderer::initGL()
// {
//     // Shaders
//     unsigned int vs = compile(GL_VERTEX_SHADER, kVert);
//     unsigned int fs = compile(GL_FRAGMENT_SHADER, kFrag);
//     program_ = glCreateProgram();
//     glAttachShader(program_, vs);
//     glAttachShader(program_, fs);
//     glLinkProgram(program_);
//     glDeleteShader(vs);
//     glDeleteShader(fs);

//     GLint ok = 0;
//     glGetProgramiv(program_, GL_LINK_STATUS, &ok);
//     if (!ok) throw std::runtime_error("shader link failed");
//     mvpLoc_ = glGetUniformLocation(program_, "uMVP");

//     // Buffer: allocated once at full size, filled incrementally
//     glGenVertexArrays(1, &vao_);
//     glGenBuffers(1, &vbo_);
//     glBindVertexArray(vao_);
//     glBindBuffer(GL_ARRAY_BUFFER, vbo_);
//     glBufferData(GL_ARRAY_BUFFER, maxPoints_ * sizeof(glm::vec3),
//                  nullptr, GL_DYNAMIC_DRAW);
//     glEnableVertexAttribArray(0);
//     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
//     glBindVertexArray(0);

//     glEnable(GL_PROGRAM_POINT_SIZE);
//     glEnable(GL_DEPTH_TEST);
// }

// unsigned int Renderer::compile(unsigned int type, const char* src)
// {
//     unsigned int s = glCreateShader(type);
//     glShaderSource(s, 1, &src, nullptr);
//     glCompileShader(s);

//     GLint ok = 0;
//     glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
//     if (!ok) {
//         char log[1024];
//         glGetShaderInfoLog(s, sizeof(log), nullptr, log);
//         throw std::runtime_error(std::string("shader compile failed: ") + log);
//     }
//     return s;
// }

// void Renderer::uploadPending()
// {
//     static std::vector<glm::vec3> fresh;   // reused to avoid per-frame allocation
//     fresh.clear();
//     queue_.drain(fresh);
//     if (fresh.empty()) return;

//     glBindBuffer(GL_ARRAY_BUFFER, vbo_);

//     std::size_t offset = 0;
//     while (offset < fresh.size()) {
//         // Write up to the end of the buffer, then wrap to the start
//         std::size_t chunk = std::min(fresh.size() - offset, maxPoints_ - head_);
//         glBufferSubData(GL_ARRAY_BUFFER,
//                         head_ * sizeof(glm::vec3),
//                         chunk * sizeof(glm::vec3),
//                         fresh.data() + offset);
//         head_   = (head_ + chunk) % maxPoints_;
//         count_  = std::min(count_ + chunk, maxPoints_);
//         offset += chunk;
//     }
// }

// void Renderer::draw()
// {
//     int fbw, fbh;
//     glfwGetFramebufferSize(window_, &fbw, &fbh);
//     if (fbw == 0 || fbh == 0) return;   // minimized
//     glViewport(0, 0, fbw, fbh);

//     glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
//     glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

//     const glm::vec3 eye = dist_ * glm::vec3(std::cos(pitch_) * std::cos(yaw_),
//                                             std::sin(pitch_),
//                                             std::cos(pitch_) * std::sin(yaw_));
//     const glm::mat4 view = glm::lookAt(eye, glm::vec3(0), glm::vec3(0, 1, 0));
//     const glm::mat4 proj = glm::perspective(glm::radians(45.0f),
//                                             static_cast<float>(fbw) / fbh,
//                                             1.0f, 100000.0f);
//     const glm::mat4 mvp = proj * view;

//     glUseProgram(program_);
//     glUniformMatrix4fv(mvpLoc_, 1, GL_FALSE, glm::value_ptr(mvp));
//     glBindVertexArray(vao_);
//     glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(count_));
// }

// void Renderer::run()
// {
//     while (!glfwWindowShouldClose(window_)) {
//         glfwPollEvents();
//         uploadPending();
//         draw();
//         glfwSwapBuffers(window_);
//     }
// }

// // ---- input callbacks (orbit with left-drag, zoom with scroll) ----

// void Renderer::onMouseButton(GLFWwindow* w, int button, int action, int)
// {
//     auto* r = static_cast<Renderer*>(glfwGetWindowUserPointer(w));
//     if (button == GLFW_MOUSE_BUTTON_LEFT) {
//         r->dragging_ = (action == GLFW_PRESS);
//         glfwGetCursorPos(w, &r->lastX_, &r->lastY_);
//     }
// }

// void Renderer::onCursor(GLFWwindow* w, double x, double y)
// {
//     auto* r = static_cast<Renderer*>(glfwGetWindowUserPointer(w));
//     if (!r->dragging_) return;

//     const float sens = 0.005f;
//     r->yaw_   += static_cast<float>(x - r->lastX_) * sens;
//     r->pitch_ += static_cast<float>(y - r->lastY_) * sens;
//     r->pitch_  = glm::clamp(r->pitch_, glm::radians(-89.0f), glm::radians(89.0f));
//     r->lastX_ = x;
//     r->lastY_ = y;
// }

// void Renderer::onScroll(GLFWwindow* w, double, double dy)
// {
//     auto* r = static_cast<Renderer*>(glfwGetWindowUserPointer(w));
//     r->dist_ *= std::pow(0.9f, static_cast<float>(dy));
//     r->dist_  = glm::clamp(r->dist_, 10.0f, 50000.0f);
// }