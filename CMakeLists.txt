cmake_minimum_required(VERSION 3.15)

project(ChessApp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use SFML installed by vcpkg (version 3.x is fine)
# CONFIG is important so it uses SFMLConfig.cmake from vcpkg.
find_package(SFML CONFIG REQUIRED COMPONENTS Graphics Window System Audio)

add_executable(ChessApp
    src/main.cpp
    src/App.cpp
    src/GameState.cpp
    src/ChessEngine.cpp
)

target_include_directories(ChessApp
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# SFML 3 uses imported targets like SFML::Graphics, SFML::Window, SFML::System, SFML::Audio
target_link_libraries(ChessApp
    PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
        SFML::Audio
)

# Copy assets folder to build directory so the executable can find them
# This automatically copies assets/ to the same directory as the executable
add_custom_command(TARGET ChessApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:ChessApp>/assets
    COMMENT "Copying assets to output directory"
)
