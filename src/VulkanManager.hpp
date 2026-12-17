#pragma once

#include <vulkan/vulkan_raii.hpp>

struct VulkanManager
{
    vk::raii::Context   m_context;
    vk::raii::Instance  m_instance = nullptr;

    void init_vulkan();

private:
    void create_instance();
};