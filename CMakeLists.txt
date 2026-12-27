cmake_minimum_required(VERSION 3.22)
project(vku-all)

include(cmake/VkuWarnings.cmake)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Third-party dependencies manage their own diagnostics; keep their headers
# system so they do not enter the vku warning baseline.
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

set(SDL_STATIC TRUE CACHE INTERNAL TRUE)
set(CMAKE_SUPPRESS_REGENERATION true)
set(SDL3_DISABLE_SDL3MAIN ON CACHE BOOL "Disable SDL Entrypoint")
set(SDL3_DISABLE_INSTALL ON CACHE BOOL "Disable SDL Install")
set(SDL3_DISABLE_UNINSTALL ON CACHE BOOL "Disable SDL Uninstall")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Disable ASSIMP dynamic linking")

option(VKU_RT_SHADER_COMPILATION "Enable Runtime Shader Compilation" TRUE)
option(VKU_BUILD_EXAMPLES "Build vku examples" ON)

add_subdirectory(submodules/vulkan_headers)
add_subdirectory(submodules/glm)
add_subdirectory(submodules/assimp)
add_subdirectory(submodules/sdl)
add_subdirectory(submodules/volk)

if (VKU_RT_SHADER_COMPILATION)
    set(SHADERC_SKIP_TESTS ON CACHE BOOL "" FORCE)
    set(SHADERC_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
    set(SHADERC_SKIP_INSTALL ON CACHE BOOL "" FORCE)
    set(SHADERC_ENABLE_SHARED_CRT ON CACHE BOOL "" FORCE)
    set(SKIP_GLSLANG_INSTALL ON CACHE BOOL "" FORCE)
    set(SKIP_SPIRV_TOOLS_INSTALL ON CACHE BOOL "" FORCE)

    # Add the vku-managed copies of the shaderc dependencies first. shaderc's
    # third_party/CMakeLists.txt skips adding its own copy when the targets
    # (SPIRV-Tools / glslang) already exist.
    set(SPIRV_HEADERS_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
    set(SPIRV_SKIP_TESTS ON CACHE BOOL "" FORCE)
    add_subdirectory(submodules/SPIRV-headers)
    add_subdirectory(submodules/SPIRV-tools)
    add_subdirectory(submodules/glslang)
    add_subdirectory(submodules/shaderc)
endif ()

set(ASSIMP_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/submodules/assimp/include CACHE INTERNAL "")
set(GLM_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/submodules/glm CACHE INTERNAL "")
set(SDL_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/submodules/sdl/include CACHE INTERNAL "")
set(SHADERC_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/submodules/shaderc/libshaderc/include CACHE INTERNAL "")
set(SHADERC_UTIL_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/submodules/shaderc/libshaderc_util/include CACHE INTERNAL "")
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third-party/imgui CACHE INTERNAL "")
set_target_properties(glm PROPERTIES FOLDER "ThirdParty/glm")
set_target_properties(SDL3-static PROPERTIES FOLDER "ThirdParty/SDL")

add_subdirectory(vku)
add_subdirectory(backends/sdl)

if (VKU_BUILD_EXAMPLES)
    add_subdirectory(examples/msaa)
    add_subdirectory(examples/nanovg)
    add_subdirectory(examples/lights-forward)
    add_subdirectory(examples/im3d-multiview)
    add_subdirectory(examples/compute)
    add_subdirectory(examples/dynamic-rendering)
endif ()
