#pragma once

#include <vulkan/vulkan_raii.hpp>

struct VulkanManager
{
    vk::raii::Context                   m_context;
    vk::raii::Instance                  m_instance = nullptr;
    vk::raii::DebugUtilsMessengerEXT    m_debug_messenger = nullptr;

    void init_vulkan();

public:
    // 校验层相关配置
    static constexpr const char* const kValidationLayers[] = {
        "VK_LAYER_KHRONOS_validation"
    };

    static constexpr bool is_validation_layers_enabled() { return VALIDATION_LAYER_ENABLED; }

private:
    void create_instance();
    void setup_debug_messenger();
};