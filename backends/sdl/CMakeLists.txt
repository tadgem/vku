cmake_minimum_required(VERSION 3.14)
project(vku-sdl)

set(CMAKE_CXX_STANDARD 23)

file(GLOB_RECURSE VKU_SDL_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_library(${PROJECT_NAME} STATIC
        ${VKU_SDL_SOURCES}
        ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
)

set(VKU_SDL_INCLUDES ${VKU_INCLUDES} ${CMAKE_CURRENT_SOURCE_DIR}/include ${SDL_INCLUDES} CACHE INTERNAL "")

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(${PROJECT_NAME} SYSTEM PUBLIC ${VKU_THIRD_PARTY_INCLUDES} ${SDL_INCLUDES})

vku_set_warnings_as_errors(${PROJECT_NAME})
vku_suppress_warnings_as_errors_sources(${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp)

target_link_libraries(${PROJECT_NAME} SDL3-static vku)

