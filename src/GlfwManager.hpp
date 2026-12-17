#pragma once

#include <GLFW/glfw3.h>

#include <stdexcept>

/**
 *  对 GLFW 有关资源进行 RAII 封装
 */
struct GLFWManager
{
    GLFWManager();
    ~GLFWManager();

    struct WindowDesc
    {
        static constexpr uint32_t kWindowWidth = 800;
        static constexpr uint32_t kWindowHeight = 600;
        static constexpr const char* kWindowTitle = "LearnVulkan";
    };

    GLFWwindow* m_window = nullptr;
};
