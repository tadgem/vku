cmake_minimum_required(VERSION 3.14)
project(vku-sdl)

set(CMAKE_CXX_STANDARD 23)

add_library(${PROJECT_NAME} STATIC
        src/VkSDL.cpp
        include/VkSDL.h
        ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
)

set(VKU_SDL_INCLUDES ${VKU_INCLUDES} ${CMAKE_CURRENT_SOURCE_DIR}/include ${SDL_INCLUDES} CACHE INTERNAL "")

target_include_directories(${PROJECT_NAME} PUBLIC ${VKU_SDL_INCLUDES})

target_link_libraries(${PROJECT_NAME} SDL3-static vku)

