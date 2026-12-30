cmake_minimum_required(VERSION 3.31)
cmake_policy(SET CMP0175 NEW)

project(BoronEngine)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<CONFIG:Debug,RelWithDebInfo>,ProgramDatabase,Embedded>")
    add_compile_options($<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:/Zi>)
    add_compile_options($<$<CONFIG:Debug>:/Od>)
    add_compile_options($<$<CONFIG:Debug>:/RTC1>)
    add_link_options($<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:/DEBUG:FULL>)
endif()

find_package(Vulkan)

if(Vulkan_FOUND)
    message(STATUS "Using Vulkan SDK at: ${Vulkan_INCLUDE_DIRS}")
    add_compile_definitions(BGE_VULKAN)
else()
    message(STATUS "Vulkan SDK not found, building without Vulkan support")
endif()

include(FetchContent)

FetchContent_Declare(glfw GIT_REPOSITORY "https://github.com/glfw/glfw.git" GIT_TAG 3.4)
FetchContent_Declare(BoronMathLibrary GIT_REPOSITORY "https://github.com/Kahviz/BoronMathLibrary.git" GIT_TAG 0.07)
FetchContent_Declare(assimp GIT_REPOSITORY "https://github.com/assimp/assimp.git" GIT_TAG v5.4.3)
FetchContent_Declare(SDL3 GIT_REPOSITORY "https://github.com/libsdl-org/SDL.git" GIT_TAG release-3.2.16)
FetchContent_Declare(imgui GIT_REPOSITORY "https://github.com/ocornut/imgui.git" GIT_TAG docking)
FetchContent_Declare(enet GIT_REPOSITORY "https://github.com/lsalzman/enet.git" GIT_TAG v1.3.18)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw BoronMathLibrary enet assimp SDL3 imgui)

# Apply AFTER FetchContent_MakeAvailable(assimp)
if(TARGET assimp AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(assimp PRIVATE
        -Wno-error=padded
        -Wno-error=switch-default
        -Wno-error=unsafe-buffer-usage
    )
endif()

# Discord
option(BORON_USE_DISCORD "Enable Discord integration" ON)
if(BORON_USE_DISCORD)
    add_compile_definitions(BORON_USE_DISCORD=1)
else()
    add_compile_definitions(BORON_USE_DISCORD=0)
endif()

if(WIN32 AND BORON_USE_DISCORD)
    set(DISCORD_SDK_ROOT "${CMAKE_SOURCE_DIR}/lib/discord_social_sdk")
    set(DISCORD_SDK_INCLUDE_DIR "${DISCORD_SDK_ROOT}/include")
    set(DISCORD_LIB_PATH "${DISCORD_SDK_ROOT}/lib/release/discord_partner_sdk.lib")
    set(DISCORD_SHARED_LIB "${DISCORD_SDK_ROOT}/bin/release/discord_partner_sdk.dll")

    if(EXISTS "${DISCORD_SDK_INCLUDE_DIR}/discordpp.h" AND EXISTS "${DISCORD_LIB_PATH}" AND EXISTS "${DISCORD_SHARED_LIB}")
        set(DISCORD_SDK_FOUND TRUE)
        message(STATUS "Discord SDK found")
    else()
        set(DISCORD_SDK_FOUND FALSE)
        message(WARNING "Discord SDK not found, building without Discord support")
    endif()
else()
    set(DISCORD_SDK_FOUND FALSE)
endif()

add_compile_definitions(PROJECT_DIR="${CMAKE_SOURCE_DIR}/")

# ImGui
set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
)

if(Vulkan_FOUND)
    list(APPEND IMGUI_SOURCES ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp)
endif()

if(WIN32)
    list(APPEND IMGUI_SOURCES
        ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
    )
endif()

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${CMAKE_SOURCE_DIR}/lib/stb_truetype
)

target_link_libraries(imgui PUBLIC glfw)
if(Vulkan_FOUND)
    target_link_libraries(imgui PUBLIC Vulkan::Vulkan)
endif()

add_subdirectory(Core)
add_subdirectory(Editor)
