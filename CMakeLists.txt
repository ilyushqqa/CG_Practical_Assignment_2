cmake_minimum_required(VERSION 3.20)
project(CG_Practical_2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(FreeGLUT CONFIG REQUIRED)

add_executable(CG_Practical_2
    main.cpp
    controls.cpp
    shapes.cpp
    textures.cpp
    controls.h
    scene_state.h
    shapes.h
    textures.h
)

source_group("Source Files" FILES
    main.cpp
    controls.cpp
    shapes.cpp
    textures.cpp
)

source_group("Header Files" FILES
    controls.h
    scene_state.h
    shapes.h
    textures.h
)

target_link_libraries(CG_Practical_2 PRIVATE
    OpenGL::GL
    OpenGL::GLU
    FreeGLUT::freeglut
)

if(WIN32)
    target_link_libraries(CG_Practical_2 PRIVATE windowscodecs ole32)
endif()

add_custom_command(TARGET CG_Practical_2 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:FreeGLUT::freeglut>
            $<TARGET_FILE_DIR:CG_Practical_2>
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data/textures
            $<TARGET_FILE_DIR:CG_Practical_2>/textures
)

file(COPY data/textures DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

