#include "Application.hpp"

LearnVulkanApplication::LearnVulkanApplication()
{
    m_vulkan_manager.init_vulkan(m_glfw_manager);
}

void LearnVulkanApplication::run()
{
    // 主循环
    while (!glfwWindowShouldClose(m_glfw_manager.m_window))
    {
        glfwPollEvents();
    }
}