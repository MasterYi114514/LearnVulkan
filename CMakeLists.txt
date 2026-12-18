cmake_minimum_required(VERSION 4.1.0)

project(LearnVulkan)

option(ENABLE_VALIDATION_LAYER "是否启用 Vulkan 校验层" ON)

if(NOT DEFINED ENV{VULKAN_SDK} AND EXISTS "D:/Code/VulkanSDK/Include/vulkan/vulkan.h")
    set(ENV{VULKAN_SDK} "D:/Code/VulkanSDK")
    set(ENV{VK_SDK_PATH} "D:/Code/VulkanSDK")
endif()

find_package(Vulkan 1.4.335 REQUIRED)

file(GLOB_RECURSE SOURCES src/*.cpp src/*.hpp)
add_executable(LearnVulkan ${SOURCES})

# 基础设置
set_target_properties(LearnVulkan
    PROPERTIES
        # C++ 标准
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF

        # 输出目录
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin
)

# Vulkan-Hpp 配置
target_compile_definitions(LearnVulkan
    PRIVATE
        VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
        VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
        VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS
)

# 对 Vulkan 校验层的支持
if(ENABLE_VALIDATION_LAYER)
    target_compile_definitions(LearnVulkan PRIVATE VALIDATION_LAYER_ENABLED=1)
else()
    target_compile_definitions(LearnVulkan PRIVATE VALIDATION_LAYER_ENABLED=0)
endif()

# 头文件目录（glm、tinyobjloader 均为 header-only）
target_include_directories(LearnVulkan
    PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/glfw/include
        ${CMAKE_SOURCE_DIR}/third_party/glm
        ${CMAKE_SOURCE_DIR}/third_party/tinyobjloader
)

# 链接三方库
target_link_directories(LearnVulkan
    PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/glfw/lib-mingw-w64
)

target_link_libraries(LearnVulkan PRIVATE glfw3 Vulkan::Vulkan gdi32)
