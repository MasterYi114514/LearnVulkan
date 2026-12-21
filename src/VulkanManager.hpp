#pragma once

#include <vulkan/vulkan_raii.hpp>

struct VulkanManager
{
    vk::raii::Context                   m_context;
    vk::raii::Instance                  m_instance          = nullptr;
    vk::raii::DebugUtilsMessengerEXT    m_debug_messenger   = nullptr;
    vk::raii::PhysicalDevice            m_physical_device   = nullptr;
    vk::raii::Device                    m_device            = nullptr;
    vk::raii::Queue                     m_graphics_queue    = nullptr;

    void init_vulkan();

public:
    // 常量配置
    static constexpr const char* const kValidationLayers[] = {
        "VK_LAYER_KHRONOS_validation"
    };

    static constexpr bool is_validation_layers_enabled() { return VALIDATION_LAYER_ENABLED; }

    static constexpr const char* const kRequiredDeviceExtensions[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

private:
    void create_instance();
    void setup_debug_messenger();
    void pick_physical_device();
    void create_device();
};