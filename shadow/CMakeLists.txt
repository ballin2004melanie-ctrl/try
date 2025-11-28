cmake_minimum_required(VERSION 3.10)
project(GeminiSolarSystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SRC
    "main.cpp"
    "renderer.cpp"
    "scene.cpp"
)

add_executable(solar ${SRC}
    renderer.h scene.h vec3.h stb_image.h
)

if(WIN32)
    target_link_libraries(solar PRIVATE gdi32 user32)
endif()