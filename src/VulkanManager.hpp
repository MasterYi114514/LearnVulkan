#pragma once

#include <vulkan/vulkan_raii.hpp>

#include "GlfwManager.hpp"

struct VulkanManager
{
    vk::raii::Context                   m_context;
    vk::raii::Instance                  m_instance          = nullptr;
    vk::raii::DebugUtilsMessengerEXT    m_debug_messenger   = nullptr;
    vk::raii::SurfaceKHR                m_surface           = nullptr;
    vk::raii::PhysicalDevice            m_physical_device   = nullptr;
    vk::raii::Device                    m_device            = nullptr;
    vk::raii::Queue                     m_graphics_queue    = nullptr;
    vk::raii::SwapchainKHR              m_swapchain         = nullptr;
    std::vector<vk::Image>              m_swapchain_images;
    vk::SurfaceFormatKHR                m_swapchain_surface_format;
    vk::Extent2D                        m_swapchain_extent;
    std::vector<vk::raii::ImageView>    m_swapchain_image_views;

    void init_vulkan(const GLFWManager& glfw_manager);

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
    void create_window_surface(const GLFWManager& glfw_manager);
    void pick_physical_device();
    void create_device();
    void create_swapchain(const GLFWManager& glfw_manager);
    void create_image_views();
};