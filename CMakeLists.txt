# CMakeLists.txt — build configuration for "Sombra y Llave"
# CMake downloads raylib automatically (FetchContent), so nothing has to be installed by hand.
cmake_minimum_required(VERSION 3.20)
project(SombraYLlave LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Link the C/C++ runtime statically (/MT) so the .exe runs on any Windows PC
# without installing the "Visual C++ Redistributable". Must be set before raylib is added.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --- raylib -----------------------------------------------------------------
# Downloaded as a .zip (not with Git), so the build works even on PCs without Git installed.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)  # don't build the raylib examples
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# --- our game ----------------------------------------------------------------
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(SombraYLlave ${GAME_SOURCES})
target_link_libraries(SombraYLlave PRIVATE raylib)

# Embed the background music inside the .exe (Windows resource), so the game is a single file
if (WIN32)
    target_sources(SombraYLlave PRIVATE ${CMAKE_SOURCE_DIR}/src/resources.rc)
endif()

# Copy the assets/ folder (background music) next to the executable after building
add_custom_command(TARGET SombraYLlave POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:SombraYLlave>/assets)

if (MSVC)
    target_compile_options(SombraYLlave PRIVATE /W3 /utf-8)  # /utf-8: source files are read as UTF-8
    # Release: a normal Windows app with no black console window behind the game
    target_link_options(SombraYLlave PRIVATE $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>)
    # Make Visual Studio run this project when you press ▶
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SombraYLlave)
endif()
