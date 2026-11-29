# CMakeLists.txt — build configuration for "Sombra y Llave"
# CMake downloads raylib automatically (FetchContent), so nothing has to be installed by hand.
cmake_minimum_required(VERSION 3.20)
project(SombraYLlave LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- raylib -----------------------------------------------------------------
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)  # don't build the raylib examples
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        6.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(raylib)

# --- our game ----------------------------------------------------------------
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(SombraYLlave ${GAME_SOURCES})
target_link_libraries(SombraYLlave PRIVATE raylib)

# Copy the assets/ folder (background music) next to the executable after building
add_custom_command(TARGET SombraYLlave POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:SombraYLlave>/assets)

if (MSVC)
    target_compile_options(SombraYLlave PRIVATE /W3 /utf-8)  # /utf-8: source files are read as UTF-8
    # Make Visual Studio run this project when you press ▶
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SombraYLlave)
endif()
