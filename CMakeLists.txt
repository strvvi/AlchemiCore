cmake_minimum_required(VERSION 3.16)

# Use the active default macOS SDK symlink if not explicitly specified
if(APPLE AND NOT DEFINED CMAKE_OSX_SYSROOT)
    if(EXISTS "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk")
        set(CMAKE_OSX_SYSROOT "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk" CACHE PATH "macOS SDK" FORCE)
    endif()
endif()

project(AlchemiCore VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(alchemicore ${SOURCES})

target_include_directories(alchemicore PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

set(USE_MACOS_FRAMEWORKS FALSE)
if(APPLE)
    set(FRAMEWORK_SEARCH_PATHS
        "$ENV{HOME}/Library/Frameworks"
        "/Library/Frameworks"
    )
    find_library(SDL2_FRAMEWORK NAMES SDL2 PATHS ${FRAMEWORK_SEARCH_PATHS} NO_DEFAULT_PATH)
    find_library(SDL2_IMAGE_FRAMEWORK NAMES SDL2_image PATHS ${FRAMEWORK_SEARCH_PATHS} NO_DEFAULT_PATH)
    find_library(SDL2_TTF_FRAMEWORK NAMES SDL2_ttf PATHS ${FRAMEWORK_SEARCH_PATHS} NO_DEFAULT_PATH)
    find_library(SDL2_MIXER_FRAMEWORK NAMES SDL2_mixer PATHS ${FRAMEWORK_SEARCH_PATHS} NO_DEFAULT_PATH)

    if(SDL2_FRAMEWORK AND SDL2_IMAGE_FRAMEWORK AND SDL2_TTF_FRAMEWORK AND SDL2_MIXER_FRAMEWORK)
        set(USE_MACOS_FRAMEWORKS TRUE)
        message(STATUS "Using macOS SDL2 frameworks: ${SDL2_FRAMEWORK}")
        target_include_directories(alchemicore PRIVATE
            "${SDL2_FRAMEWORK}/Headers"
            "${SDL2_IMAGE_FRAMEWORK}/Headers"
            "${SDL2_TTF_FRAMEWORK}/Headers"
            "${SDL2_MIXER_FRAMEWORK}/Headers"
        )
        target_link_libraries(alchemicore PRIVATE
            "${SDL2_FRAMEWORK}"
            "${SDL2_IMAGE_FRAMEWORK}"
            "${SDL2_TTF_FRAMEWORK}"
            "${SDL2_MIXER_FRAMEWORK}"
        )
        set_target_properties(alchemicore PROPERTIES
            BUILD_RPATH "$ENV{HOME}/Library/Frameworks;/Library/Frameworks"
            INSTALL_RPATH "$ENV{HOME}/Library/Frameworks;/Library/Frameworks"
        )
    endif()
endif()

if(NOT USE_MACOS_FRAMEWORKS)
    if(APPLE)
        set(ENV{PKG_CONFIG_PATH} "/opt/homebrew/lib/pkgconfig:/usr/local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
    endif()

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    pkg_check_modules(SDL2_IMAGE REQUIRED SDL2_image)
    pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
    pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)

    target_include_directories(alchemicore PRIVATE
        ${SDL2_INCLUDE_DIRS}
        ${SDL2_IMAGE_INCLUDE_DIRS}
        ${SDL2_TTF_INCLUDE_DIRS}
        ${SDL2_MIXER_INCLUDE_DIRS}
    )
    target_link_directories(alchemicore PRIVATE
        ${SDL2_LIBRARY_DIRS}
        ${SDL2_IMAGE_LIBRARY_DIRS}
        ${SDL2_TTF_LIBRARY_DIRS}
        ${SDL2_MIXER_LIBRARY_DIRS}
    )
    target_link_libraries(alchemicore PRIVATE
        ${SDL2_LIBRARIES}
        ${SDL2_IMAGE_LIBRARIES}
        ${SDL2_TTF_LIBRARIES}
        ${SDL2_MIXER_LIBRARIES}
    )
endif()

if(WIN32)
    target_compile_definitions(alchemicore PRIVATE _WIN32_WINNT=0x0601 WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(alchemicore PRIVATE ws2_32)
endif()

if(MSVC)
    target_compile_options(alchemicore PRIVATE /W4 /utf-8)
else()
    target_compile_options(alchemicore PRIVATE -Wall -Wextra)
endif()

# Always mirror assets/ next to the built binary
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET alchemicore POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:alchemicore>/assets"
    )
endif()
