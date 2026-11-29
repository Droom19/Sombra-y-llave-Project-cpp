# CMakeLists.txt — configuración del proyecto "Sombra y Llave"
# CMake descarga raylib automáticamente (FetchContent), así que no hay que instalar nada a mano.
cmake_minimum_required(VERSION 3.20)
project(SombraYLlave LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- raylib -----------------------------------------------------------------
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)  # no compilar los ejemplos de raylib
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        6.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(raylib)

# --- nuestro juego ----------------------------------------------------------
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(SombraYLlave ${GAME_SOURCES})
target_link_libraries(SombraYLlave PRIVATE raylib)

# Copiar la carpeta assets/ (música propia, opcional) junto al ejecutable después de compilar
add_custom_command(TARGET SombraYLlave POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:SombraYLlave>/assets)

if (MSVC)
    target_compile_options(SombraYLlave PRIVATE /W3 /utf-8)  # /utf-8: acentos bien en el código
    # Que Visual Studio arranque este proyecto al darle ▶
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SombraYLlave)
endif()
