cmake_minimum_required(VERSION 3.14)
project(vku)
set(CMAKE_CXX_STANDARD 23)
option(VKU_RT_SHADER_COMPILATION "Enable Runtime Shader Compilation" TRUE)

file(GLOB_RECURSE VKU_LIBRARY_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/vku/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Im3D/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ThirdParty/*.c
)
file(GLOB_RECURSE VKU_THIRD_PARTY_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ThirdParty/*.c
)
set(VKU_EXTERNAL_SOURCES
        ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Im3D/im3d.cpp
)

add_library(${PROJECT_NAME}
        ${VKU_LIBRARY_SOURCES}
        ${VKU_EXTERNAL_SOURCES}
)

if (COMMAND set_warnings_as_errors)
    set_warnings_as_errors(${PROJECT_NAME})
    if (COMMAND suppress_warnings_as_errors_sources)
        suppress_warnings_as_errors_sources(
                ${VKU_THIRD_PARTY_SOURCES}
                ${VKU_EXTERNAL_SOURCES}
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
