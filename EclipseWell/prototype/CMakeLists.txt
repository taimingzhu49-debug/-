cmake_minimum_required(VERSION 3.16)
project(light_room)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(SFML 2.5 COMPONENTS graphics window REQUIRED)

add_executable(light_room
    main.cpp
    RaySolver.cpp
    SceneController.cpp
    Renderer.cpp
)

target_link_libraries(light_room sfml-graphics sfml-window)

add_executable(light_room_3d
    3D/main.cpp
    3D/Room.cpp 3D/Voyage.cpp
    3D/View.cpp 3D/GpuScene.cpp
)
target_link_libraries(light_room_3d sfml-graphics sfml-window)
if(WIN32)
    set_target_properties(light_room_3d PROPERTIES WIN32_EXECUTABLE TRUE)
    target_link_libraries(light_room_3d sfml-main winmm)
endif()
set(light_room_3d_art "${CMAKE_CURRENT_SOURCE_DIR}/3D/art")
add_custom_command(TARGET light_room_3d POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:light_room_3d>/art"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${light_room_3d_art}/chamber.png" "${light_room_3d_art}/deck.png"
        "$<TARGET_FILE_DIR:light_room_3d>/art"
    VERBATIM
)

if(MSVC)
    target_compile_options(light_room PRIVATE /utf-8)
    target_compile_options(light_room_3d PRIVATE /utf-8)
endif()
target_link_libraries(light_room_3d OpenGL::GL)
