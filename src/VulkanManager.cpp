#include "VulkanManager.hpp"
#include <GLFW/glfw3.h>

#include <iostream>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <span>
#include <string_view>
#include <stdexcept>
#include <limits>

namespace
{
    VKAPI_ATTR vk::Bool32 VKAPI_CALL debug_callback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
        vk::DebugUtilsMessageTypeFlagsEXT type,
        const vk::DebugUtilsMessengerCallbackDataEXT* p_callback_data,
        void* /*p_user_data*/)
    {
        if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning ||
            severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError)
        {
            std::cerr << "validation layer: type " << vk::to_string(type)
                      << " msg: " << p_callback_data->pMessage << std::endl;
        }

        return vk::False;
    }

    std::vector<const char*> get_required_instance_extensions()
    {
        uint32_t glfw_extension_count = 0;
        const char **glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

        std::vector<const char*> extensions(glfw_extensions, glfw_extensions + glfw_extension_count);

        if (VulkanManager::is_validation_layers_enabled())
        {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        return extensions;
    }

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

    std::vector<std::string_view> find_missing_device_extensions(const vk::raii::PhysicalDevice& device, std::span<const char* const> names)
    {
        return find_missing(names, device.enumerateDeviceExtensionProperties(),
            [](const vk::ExtensionProperties& prop) { return std::string_view{ prop.extensionName.data() }; });
    }

    vk::SurfaceFormatKHR choose_surface_format(const std::vector<vk::SurfaceFormatKHR>& formats)
    {
        auto it = std::ranges::find_if(formats, [](const auto& format)
        {
            return format.format == vk::Format::eB8G8R8A8Srgb &&
                format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
        });

        return it != formats.end() ? *it : formats.front();
    }

    vk::PresentModeKHR choose_present_mode(const std::vector<vk::PresentModeKHR>& present_modes)
    {
        auto it = std::ranges::find(present_modes, vk::PresentModeKHR::eMailbox);
        return it != present_modes.end() ? *it : vk::PresentModeKHR::eFifo;
    }

    vk::Extent2D choose_swapchain_extent(const vk::SurfaceCapabilitiesKHR& capabilities, GLFWwindow* window)
    {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        {
            return capabilities.currentExtent;
        }

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        const auto& min_extent = capabilities.minImageExtent;
        const auto& max_extent = capabilities.maxImageExtent;
        return {
            std::clamp(static_cast<uint32_t>(width), min_extent.width, max_extent.width),
            std::clamp(static_cast<uint32_t>(height), min_extent.height, max_extent.height)
        };
    }

    uint32_t choose_min_image_count(const vk::SurfaceCapabilitiesKHR& capabilities)
    {
        uint32_t count = std::max(3u, capabilities.minImageCount);
        if (capabilities.maxImageCount != 0)
        {
            count = std::min(count, capabilities.maxImageCount);
        }
        return count;
    }
} // 匿名命名空间

void VulkanManager::init_vulkan(const GLFWManager& glfw_manager)
{
    create_instance();
    setup_debug_messenger();
    create_window_surface(glfw_manager);
    pick_physical_device();
    create_device();
    create_swapchain(glfw_manager);
    create_image_views();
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

    // 添加需要的 Layer
    std::vector<const char*> required_layers;
    if (is_validation_layers_enabled())
    {
        required_layers.insert(required_layers.end(), std::begin(kValidationLayers), std::end(kValidationLayers));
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

    std::vector<const char*> required_extensions = get_required_instance_extensions();

    if (auto missing = find_missing_instance_extensions(m_context, required_extensions); !missing.empty())
    {
        std::string err_msg = "Missing required extensions:";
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
        .enabledExtensionCount = static_cast<uint32_t>(required_extensions.size()),
        .ppEnabledExtensionNames = required_extensions.data()
    };

    m_instance = vk::raii::Instance(m_context, create_info);
}

void VulkanManager::setup_debug_messenger()
{
    if (!is_validation_layers_enabled())
    {
        return;
    }

    const vk::DebugUtilsMessageSeverityFlagsEXT message_severity =
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError;
    const vk::DebugUtilsMessageTypeFlagsEXT message_type =
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
        vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
        vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation;

    const vk::DebugUtilsMessengerCreateInfoEXT create_info
    {
        .messageSeverity = message_severity,
        .messageType     = message_type,
        .pfnUserCallback = &debug_callback
    };

    m_debug_messenger = m_instance.createDebugUtilsMessengerEXT(create_info);
}

void VulkanManager::create_window_surface(const GLFWManager& glfw_manager)
{
    VkSurfaceKHR _surface;
    if (glfwCreateWindowSurface(static_cast<VkInstance>(*m_instance), glfw_manager.m_window, nullptr, &_surface) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create window surface!");
    }

    m_surface = vk::raii::SurfaceKHR(m_instance, _surface);
}

void VulkanManager::pick_physical_device()
{
    // 查找支持 Vulkan 的物理设备
    auto physical_devices = m_instance.enumeratePhysicalDevices();
    if (physical_devices.empty())
    {
        throw std::runtime_error("Failed to find GPUs with Vulkan support!");
    }

    // 选择第一个符合要求的物理设备
    for (const auto& device : physical_devices)
    {
        // 1. 支持 Vulkan 1.4
        auto properties = device.getProperties();
        if (properties.apiVersion < VK_API_VERSION_1_4)
        {
            continue;
        }

        // 2. 寻找同时支持图形操作和渲染到surface的队列族
        auto queue_family_properties = device.getQueueFamilyProperties();
        bool has_graphics_queue = std::any_of(queue_family_properties.begin(), queue_family_properties.end(),
            [&queue_family_properties, &device, this](const vk::QueueFamilyProperties& qfp) 
            { 
                bool res = ( qfp.queueFlags & vk::QueueFlagBits::eGraphics ) && 
                device.getSurfaceSupportKHR(static_cast<uint32_t>(&qfp - &queue_family_properties[0]), *m_surface);
                return res;
            });
        if (!has_graphics_queue)
        {
            continue;
        }

        // 3. 支持需要的扩展
        if (!find_missing_device_extensions(device, kRequiredDeviceExtensions).empty())
        {
            continue;
        }

        if (device.getSurfaceFormatsKHR(*m_surface).empty() || device.getSurfacePresentModesKHR(*m_surface).empty())
        {
            continue;
        }

        // 4. 检查其是否支持需要的功能：着色器绘制参数、动态渲染等
        auto features = device.getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceVulkan11Features,
            vk::PhysicalDeviceVulkan13Features>();

        const auto& features2  = features.get<vk::PhysicalDeviceFeatures2>();
        const auto& features11 = features.get<vk::PhysicalDeviceVulkan11Features>();
        const auto& features13 = features.get<vk::PhysicalDeviceVulkan13Features>();

        if (!features11.shaderDrawParameters || !features13.dynamicRendering)
        {
            continue;
        }

        m_physical_device = device;
        return;
    }

    throw std::runtime_error("Failed to find a suitable GPU!");
}

void VulkanManager::create_device()
{
    // 1. 创建需要的 Queue Family
    std::vector<vk::QueueFamilyProperties> queue_family_properties = m_physical_device.getQueueFamilyProperties();
    auto qfp_with_graphics = std::ranges::find_if(queue_family_properties, 
        [this, &queue_family_properties](auto const &qfp) 
        { 
            bool res = ((qfp.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0))
                        && (m_physical_device.getSurfaceSupportKHR(static_cast<uint32_t>(&qfp - &queue_family_properties[0]), *m_surface));
            return res; 
        });
    auto qfidx_with_graphics = static_cast<uint32_t>(std::distance(queue_family_properties.begin(), qfp_with_graphics));

    vk::DeviceQueueCreateInfo device_queue_create_info 
    { 
        .queueFamilyIndex = qfidx_with_graphics,
        .queueCount = 1,
        .pQueuePriorities = new float(1.0f)
    };

    // 2. 启用额外的功能
    vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
        vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
    features_chain = 
    {
        {},                                     // vk::PhysicalDeviceFeatures2 暂时置空
        { .shaderDrawParameters = true },       // vk::PhysicalDeviceVulkan11Features 启用着色器绘制参数功能
        { .dynamicRendering = true },           // vk::PhysicalDeviceVulkan13Features 启用动态渲染功能
        { .extendedDynamicState = true }        // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT 启用扩展动态状态功能
    };

    // 3. 创建逻辑设备
    vk::DeviceCreateInfo device_create_info
    {
        .pNext = &features_chain.get<vk::PhysicalDeviceFeatures2>(),
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &device_queue_create_info,
        .enabledExtensionCount = static_cast<uint32_t>(std::size(kRequiredDeviceExtensions)),
        .ppEnabledExtensionNames = kRequiredDeviceExtensions
    };

    m_device = vk::raii::Device(m_physical_device, device_create_info);

    // 4. 获取图形队列句柄
    m_graphics_queue = vk::raii::Queue(m_device, qfidx_with_graphics, 0);
}

void VulkanManager::create_swapchain(const GLFWManager& glfw_manager)
{
    const auto capabilities  = m_physical_device.getSurfaceCapabilitiesKHR(*m_surface);
    const auto formats       = m_physical_device.getSurfaceFormatsKHR(*m_surface);
    const auto present_modes = m_physical_device.getSurfacePresentModesKHR(*m_surface);

    if (formats.empty() || present_modes.empty())
    {
        throw std::runtime_error("No supported surface format or present mode!");
    }

    m_swapchain_surface_format = choose_surface_format(formats);
    m_swapchain_extent = choose_swapchain_extent(capabilities, glfw_manager.m_window);

    vk::SwapchainCreateInfoKHR create_info
    {
        .surface          = *m_surface,
        .minImageCount    = choose_min_image_count(capabilities),
        .imageFormat      = m_swapchain_surface_format.format,
        .imageColorSpace  = m_swapchain_surface_format.colorSpace,
        .imageExtent      = m_swapchain_extent,
        .imageArrayLayers = 1,
        .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
        .imageSharingMode = vk::SharingMode::eExclusive,
        .preTransform     = capabilities.currentTransform,
        .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode      = choose_present_mode(present_modes),
        .clipped          = true
    };

    m_swapchain = vk::raii::SwapchainKHR(m_device, create_info);
    m_swapchain_images = m_swapchain.getImages();
}

void VulkanManager::create_image_views()
{
    vk::ImageViewCreateInfo create_info
    {
        .viewType = vk::ImageViewType::e2D,
        .format   = m_swapchain_surface_format.format,
        .subresourceRange = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .levelCount = 1,
            .layerCount = 1
        }
    };

    m_swapchain_image_views.reserve(m_swapchain_images.size());
    for (const auto& image : m_swapchain_images)
    {
        create_info.image = image;
        m_swapchain_image_views.emplace_back(m_device, create_info);
    }
}