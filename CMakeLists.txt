cmake_minimum_required(VERSION 3.20)
project(Bloxcraft)

set(BLOXCRAFT_VERSION "0.0.13a_03")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/src/*.cpp"
)

# Build Universal Binary (Intel + Apple Silicon) on macOS
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
endif()

if(EMSCRIPTEN)

    add_executable(Bloxcraft ${SOURCES})

    set_target_properties(Bloxcraft PROPERTIES
            OUTPUT_NAME "index"
            SUFFIX ".html"
    )

    target_compile_options(Bloxcraft PRIVATE
            -O2
    )

    target_link_options(Bloxcraft PRIVATE
            "-sUSE_GLFW=3"
            "-sLEGACY_GL_EMULATION=1"
            "-sGL_UNSAFE_OPTS=0"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sINITIAL_MEMORY=134217728"
            "-sMIN_WEBGL_VERSION=2"
            "-sMAX_WEBGL_VERSION=2"
            "-sFORCE_FILESYSTEM=1"
            "-lidbfs.js"
            "--preload-file=${CMAKE_SOURCE_DIR}/assets/terrain.png@/terrain.png"
            "--preload-file=${CMAKE_SOURCE_DIR}/assets/char.png@/char.png"
            "--preload-file=${CMAKE_SOURCE_DIR}/assets/default.gif@/default.gif"
    )

else()

    include(FetchContent)

    if(NOT EMSCRIPTEN)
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
    endif()

    if(APPLE)
        add_executable(Bloxcraft MACOSX_BUNDLE ${SOURCES})
        target_compile_definitions(Bloxcraft PRIVATE GL_SILENCE_DEPRECATION)
        set_target_properties(Bloxcraft PROPERTIES
                MACOSX_BUNDLE_GUI_IDENTIFIER "com.bloxcraft.${BLOXCRAFT_VERSION}"
                MACOSX_BUNDLE_BUNDLE_NAME "bc-${BLOXCRAFT_VERSION}"
                OUTPUT_NAME "${BLOXCRAFT_VERSION}"
        )
    elseif(WIN32)
        add_executable(Bloxcraft WIN32 ${SOURCES})
        target_compile_definitions(Bloxcraft PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
        target_link_options(Bloxcraft PRIVATE "/ENTRY:mainCRTStartup")
        set_target_properties(Bloxcraft PROPERTIES OUTPUT_NAME "${BLOXCRAFT_VERSION}")
    else()
        add_executable(Bloxcraft ${SOURCES})
        set_target_properties(Bloxcraft PROPERTIES OUTPUT_NAME "${BLOXCRAFT_VERSION}")
    endif()

    target_link_libraries(Bloxcraft PRIVATE glfw OpenGL::GL)
    if(WIN32)
        target_link_libraries(Bloxcraft PRIVATE ws2_32)
    endif()
endif()

target_compile_definitions(Bloxcraft PRIVATE BLOXCRAFT_VERSION="${BLOXCRAFT_VERSION}")
target_include_directories(Bloxcraft PRIVATE src include)

# Copy textures for desktop builds only
if(NOT EMSCRIPTEN)
    add_custom_command(TARGET Bloxcraft POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/assets/terrain.png"
            "${CMAKE_SOURCE_DIR}/assets/char.png"
            "${CMAKE_SOURCE_DIR}/assets/default.gif"
            $<TARGET_FILE_DIR:Bloxcraft>
    )
endif()

# Automatically archive the macOS .app bundle into /Applications/Bloxcraft Versions/
if(APPLE AND NOT EMSCRIPTEN)
    add_custom_command(TARGET Bloxcraft POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "/Applications/Bloxcraft Versions"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<TARGET_BUNDLE_DIR:Bloxcraft>"
            "/Applications/Bloxcraft Versions/$<TARGET_BUNDLE_DIR_NAME:Bloxcraft>"
    )
endif()
