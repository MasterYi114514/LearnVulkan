#pragma once

#include "GlfwManager.hpp"
#include "VulkanManager.hpp"

#include <iostream>
#include <stdexcept>

class LearnVulkanApplication
{
public:
    LearnVulkanApplication();

    void run();

private:
    GLFWManager     m_glfw_manager;
    VulkanManager   m_vulkan_manager;
};