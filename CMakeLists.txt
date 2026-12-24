cmake_minimum_required(VERSION 3.20)
project(Bloxcraft)

set(BLOXCRAFT_VERSION "0.0.12a_03")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

# Build Universal Binary (Intel + Apple Silicon) on macOS
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

find_package(OpenGL REQUIRED)

set(SOURCES
        src/main.cpp
        src/Timer.cpp
        src/Textures.cpp
        src/Player.cpp
        src/HitResult.cpp
        src/phys/AABB.cpp
        src/level/Tesselator.cpp
        src/level/Tile.cpp
        src/level/Level.cpp
        src/level/Frustum.cpp
        src/level/Chunk.cpp
        src/level/LevelRenderer.cpp
        src/level/PerlinNoiseFilter.cpp
        src/Entity.cpp
        src/character/Polygon.cpp
        src/character/Cube.cpp
        src/character/Zombie.cpp
        src/particle/Particle.cpp
        src/particle/ParticleEngine.cpp
        src/gui/Font.cpp
        src/net/Server.cpp
)

if(APPLE)
    add_executable(Bloxcraft MACOSX_BUNDLE ${SOURCES})
    target_compile_definitions(Bloxcraft PRIVATE GL_SILENCE_DEPRECATION)
    set_target_properties(Bloxcraft PROPERTIES
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.bloxcraft.${BLOXCRAFT_VERSION}"
            MACOSX_BUNDLE_BUNDLE_NAME "bc-${BLOXCRAFT_VERSION}"
            OUTPUT_NAME "${BLOXCRAFT_VERSION}"
    )
elseif(WIN32)
    # WIN32 hides the background black command prompt window when double-clicking the .exe
    add_executable(Bloxcraft WIN32 ${SOURCES})
    target_compile_definitions(Bloxcraft PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_options(Bloxcraft PRIVATE "/ENTRY:mainCRTStartup")
    set_target_properties(Bloxcraft PROPERTIES OUTPUT_NAME "${BLOXCRAFT_VERSION}")
else()
    add_executable(Bloxcraft ${SOURCES})
    set_target_properties(Bloxcraft PROPERTIES OUTPUT_NAME "${BLOXCRAFT_VERSION}")
endif()

target_compile_definitions(Bloxcraft PRIVATE BLOXCRAFT_VERSION="${BLOXCRAFT_VERSION}")
target_include_directories(Bloxcraft PRIVATE src include)
target_link_libraries(Bloxcraft PRIVATE glfw OpenGL::GL)
if(WIN32)
    target_link_libraries(Bloxcraft PRIVATE ws2_32)
endif()

# Automatically copy textures next to the executable on Windows, macOS, and Linux
add_custom_command(TARGET Bloxcraft POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/assets/terrain.png"
        "${CMAKE_SOURCE_DIR}/assets/char.png"
        "${CMAKE_SOURCE_DIR}/assets/default.gif"
        $<TARGET_FILE_DIR:Bloxcraft>
)

# Automatically archive the macOS .app bundle into /Applications/Bloxcraft Versions/
if(APPLE)
    add_custom_command(TARGET Bloxcraft POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "/Applications/Bloxcraft Versions"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<TARGET_BUNDLE_DIR:Bloxcraft>"
            "/Applications/Bloxcraft Versions/$<TARGET_BUNDLE_DIR_NAME:Bloxcraft>"
    )
endif()
