#include "VulkanManager.hpp"
#include <GLFW/glfw3.h>

#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <span>
#include <string_view>
#include <stdexcept>

namespace
{
    template <typename Property, typename NameOf>
    std::vector<std::string_view> find_missing(std::span<const char* const> required,
                                            const std::vector<Property>& available,
                                            NameOf name_of)
    {
        std::vector<std::string_view> missing;
        for (const char* name : required)
        {
            if (std::ranges::none_of(available, [&](const Property& prop) { return name_of(prop) == std::string_view{ name }; }))
            {
                missing.emplace_back(name);
            }
        }
        return missing;
    }

    std::vector<std::string_view> find_missing_instance_layers(const vk::raii::Context& context, std::span<const char* const> names)
    {
        return find_missing(names, context.enumerateInstanceLayerProperties(),
            [](const vk::LayerProperties& prop) { return std::string_view{ prop.layerName.data() }; });
    }

    std::vector<std::string_view> find_missing_instance_extensions(const vk::raii::Context& context, std::span<const char* const> names)
    {
        return find_missing(names, context.enumerateInstanceExtensionProperties(),
            [](const vk::ExtensionProperties& prop) { return std::string_view{ prop.extensionName.data() }; });
    }
} // 匿名命名空间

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

    // 添加需要的 Layer
    std::vector<const char*> required_layers;
    if (is_validation_layers_enabled())
    {
        required_layers.insert(required_layers.end(), std::begin(kValidationLayers), std::end(kValidationLayers));
    }

    // 检查 Extension 和 Layer 是否存在
    if (auto missing = find_missing_instance_extensions(m_context, {glfw_extensions, glfw_extension_count}); !missing.empty())
    {
        std::string err_msg = "Missing required extensions:";
        for(auto layer_name : missing)
        {
            err_msg += " ";
            err_msg += layer_name;
        }

        throw std::runtime_error(err_msg);
    }

    if (auto missing = find_missing_instance_layers(m_context, required_layers); !missing.empty())
    {
        std::string err_msg = "Missing required layers:";
        for(auto layer_name : missing)
        {
            err_msg += " ";
            err_msg += layer_name;
        }

        throw std::runtime_error(err_msg);
    }

    vk::InstanceCreateInfo create_info
    {
        .pApplicationInfo = &app_info,
        .enabledLayerCount = static_cast<uint32_t>(required_layers.size()),
        .ppEnabledLayerNames = required_layers.data(),
        .enabledExtensionCount = glfw_extension_count,
        .ppEnabledExtensionNames = glfw_extensions
    };

    m_instance = vk::raii::Instance(m_context, create_info);
}