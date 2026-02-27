cmake_minimum_required(VERSION 3.11)

project(VoxelArena VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Find Raylib ---
find_package(raylib REQUIRED)

# --- Game Executable ---
add_executable(${PROJECT_NAME} 
    src/main.cpp
    src/Player.cpp
    src/Game.cpp
    src/NetworkManager.cpp
    src/Renderer.cpp
    src/ParticleSystem.cpp
    src/CharacterModel.cpp
    src/TextureGenerator.cpp
)

# Link Raylib
target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()

# --- Server Executable ---
add_executable(${PROJECT_NAME}Server 
    src/server_main.cpp
    src/NetworkManager.cpp
)
target_link_libraries(${PROJECT_NAME}Server PRIVATE raylib) # For Vector3 definitions mainly
