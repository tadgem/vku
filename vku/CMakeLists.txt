cmake_minimum_required(VERSION 3.14)
project(vku)
set(CMAKE_CXX_STANDARD 23)
option(VKU_RT_SHADER_COMPILATION "Enable Runtime Shader Compilation" TRUE)

set(VKU_SRCS
        src/vku/Texture.cpp
        src/vku/Framebuffer.cpp
        src/vku/Mesh.cpp
        src/vku/Material.cpp
        src/vku/Shader.cpp
        src/vku/Structs.cpp
        src/vku/DescriptorSetAllocator.cpp
        src/vku/Pipeline.cpp
        src/vku/Buffer.cpp
        src/vku/Commands.cpp
        src/vku/Utils.cpp
        src/vku/Init.cpp
        src/vku/Descriptor.cpp
        src/vku/RenderPass.cpp
        src/vku/Submission.cpp
        src/vku/Sync.cpp
        src/vku/Debug.cpp
        src/ThirdParty/spirv_reflect.c
        src/ThirdParty/nanovg.c
        ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui.cpp
        src/Im3D/im3d.cpp
        src/Im3D/im3d_vku.cpp
)

add_library(${PROJECT_NAME}
        ${VKU_SRCS}
)

if (COMMAND set_warnings_as_errors)
    set_warnings_as_errors(${PROJECT_NAME})
    if (COMMAND suppress_warnings_as_errors_sources)
        suppress_warnings_as_errors_sources(
                src/ThirdParty/spirv_reflect.c
                src/ThirdParty/nanovg.c
                ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
                ${IMGUI_DIR}/imgui_draw.cpp
                ${IMGUI_DIR}/imgui_tables.cpp
                ${IMGUI_DIR}/imgui_widgets.cpp
                ${IMGUI_DIR}/imgui.cpp
                src/Im3D/im3d.cpp
        )
    endif ()
endif ()

set(VKU_INCLUDES
        ${GLM_INCLUDES}
        ${SHADERC_INCLUDES}
        ${SHADERC_UTIL_INCLUDES}
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${IMGUI_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include/Im3D
        ${CMAKE_CURRENT_SOURCE_DIR}/include/ThirdParty
        CACHE INTERNAL "")

target_include_directories(${PROJECT_NAME} PUBLIC
        ${GLM_INCLUDES}
        ${SHADERC_INCLUDES}
        ${SHADERC_UTIL_INCLUDES}
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(${PROJECT_NAME} SYSTEM PUBLIC
        ${IMGUI_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include/Im3D
        ${CMAKE_CURRENT_SOURCE_DIR}/include/ThirdParty)

target_compile_definitions(${PROJECT_NAME} PUBLIC IMGUI_IMPL_VULKAN_USE_VOLK)

if (VKU_RT_SHADER_COMPILATION)
    target_compile_definitions(${PROJECT_NAME} PUBLIC VKU_RT_SHADER_COMPILATION)
endif ()

if (MSVC)
    # temporarily remove MP to make it easier to diagnose where unique copies are coming from
    target_compile_options(${PROJECT_NAME} PRIVATE /bigobj /Zi)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release>:ProgramDatabase>")
endif ()

target_link_libraries(${PROJECT_NAME} PUBLIC volk Vulkan-Headers)

if (VKU_RT_SHADER_COMPILATION)
    target_link_libraries(${PROJECT_NAME} PUBLIC shaderc shaderc_util)
endif ()
