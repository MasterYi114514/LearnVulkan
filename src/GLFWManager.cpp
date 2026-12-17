#include "GlfwManager.hpp"

GLFWManager::GLFWManager()
{
    // 1. 初始化 glfw
    if (!glfwInit())
    {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    // 2. 设置 glfwWindowHint
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    // 3. 创建窗口
    m_window = glfwCreateWindow(WindowDesc::kWindowWidth, WindowDesc::kWindowHeight, WindowDesc::kWindowTitle, nullptr, nullptr);
    if (m_window == nullptr)
    {
        throw std::runtime_error("Failed to create GLFW window");
    }
}

// 倒序销毁对应资源
GLFWManager::~GLFWManager()
{
    if (m_window)
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
}