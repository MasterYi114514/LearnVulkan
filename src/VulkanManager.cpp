#include "VulkanManager.hpp"
#include <GLFW/glfw3.h>

#include <iostream>
#include <cstdint>

void VulkanManager::init_vulkan()
{
    create_instance();
}

void VulkanManager::create_instance()
{
    constexpr vk::ApplicationInfo app_info
    {
        .pApplicationName   = "LearnVulkan",
        .applicationVersion = VK_MAKE_VERSION( 1, 0, 0 ),
        .pEngineName        = "No Engine",
        .engineVersion      = VK_MAKE_VERSION( 1, 0, 0 ),
        .apiVersion         = vk::ApiVersion14
    };

    uint32_t glfw_extension_count = 0;
    const char **glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

    vk::InstanceCreateInfo create_info
    {
        .pApplicationInfo = &app_info,
        .enabledExtensionCount = glfw_extension_count,
        .ppEnabledExtensionNames = glfw_extensions
    };

    m_instance = vk::raii::Instance(m_context, create_info);
}