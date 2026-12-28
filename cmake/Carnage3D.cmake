add_subdirectory(src)
add_executable(carnage3d ${CARNAGE3D_SRC})

set_target_properties(carnage3d PROPERTIES CXX_STANDARD 17)
set_target_properties(carnage3d PROPERTIES CXX_STANDARD_REQUIRED ON)

target_precompile_headers(carnage3d PUBLIC src/stdafx.h)
# precompiled header is for C++ only
set_source_files_properties(src/stb_vorbis.c PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

if(NOT MSVC)
    # no warnings from bundled libraries
    set_source_files_properties(
        src/cJSON.cpp
        src/imgui.cpp
        src/imgui_demo.cpp
        src/imgui_draw.cpp
        src/imgui_widgets.cpp
        src/stb_rect_pack.cpp
        src/stb_vorbis.c
        PROPERTIES COMPILE_OPTIONS "-w")
endif()

if(APPLE)
    add_definitions(-D"GL_SILENCE_DEPRECATION")
    target_link_libraries(carnage3d "-framework CoreGraphics")
endif()

if(WITH_BOX2D)
    set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "Skip tests")
    set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "Skip testbed")

    add_subdirectory(third_party/Box2D)

    target_include_directories(carnage3d PUBLIC "third_party/Box2D/include/")
    target_link_libraries(carnage3d "${CMAKE_BINARY_DIR}/third_party/Box2D/bin/libbox2d.a")

    add_dependencies(carnage3d box2d)
else()
    find_package(Box2D 2.4.0 REQUIRED)
    target_include_directories(carnage3d PUBLIC ${BOX2D_INCLUDE_DIR})
    target_link_libraries(carnage3d ${BOX2D_LIBRARY})
endif()

if(EMSCRIPTEN)
    include(Web)
    return()
endif()

find_package(OpenAL REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

if(NOT(APPLE))
    target_link_libraries(carnage3d stdc++fs)
endif()

target_include_directories(carnage3d PUBLIC ${OPENAL_INCLUDE_DIR} ${OPENGL_INCLUDE_DIR} ${GLEW_INCLUDE_DIR})
target_link_libraries(carnage3d glfw ${GLEW_LIBRARY} ${OPENAL_LIBRARY} ${OPENGL_LIBRARY} ${CMAKE_THREAD_LIBS_INIT})
