# Web build with Emscripten, include after the carnage3d target is created

set(WEB_GTADATA_DIR "${CMAKE_SOURCE_DIR}/gamedata/demoversions/GTAECTS/GTADATA" CACHE PATH "GTA data to put in the web build")

# system include directory has desktop GL headers too, so take only glm from it
find_path(GLM_PARENT_DIR glm/glm.hpp PATHS /usr/include /usr/local/include /opt/homebrew/include NO_CMAKE_FIND_ROOT_PATH)
if(NOT GLM_PARENT_DIR)
    message(FATAL_ERROR "glm is not found, set GLM_PARENT_DIR")
endif()
get_filename_component(GLM_REAL_DIR "${GLM_PARENT_DIR}/glm" REALPATH)
file(COPY "${GLM_REAL_DIR}/" DESTINATION "${CMAKE_BINARY_DIR}/include/glm")
target_include_directories(carnage3d PUBLIC "${CMAKE_BINARY_DIR}/include")

target_link_options(carnage3d PRIVATE
    -sUSE_GLFW=3
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sFULL_ES3=1
    -sALLOW_MEMORY_GROWTH=1
    -sEXIT_RUNTIME=1
)
target_link_libraries(carnage3d openal GL)

foreach(directory entities fonts shaders)
    target_link_options(carnage3d PRIVATE "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/gamedata/${directory}@/gamedata/${directory}")
endforeach()
target_link_options(carnage3d PRIVATE "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/web/sys_config.json@/gamedata/config/sys_config.json")
if(EXISTS "${WEB_GTADATA_DIR}")
    target_link_options(carnage3d PRIVATE "SHELL:--preload-file ${WEB_GTADATA_DIR}@/gamedata/GTADATA")
else()
    message(WARNING "GTA data is not found, set WEB_GTADATA_DIR")
endif()
target_link_options(carnage3d PRIVATE "SHELL:--exclude-file *.DS_Store")

# pack game data again when it changes
file(GLOB WEB_PACKED_FILES CONFIGURE_DEPENDS
    web/sys_config.json gamedata/entities/* gamedata/fonts/* gamedata/shaders/* "${WEB_GTADATA_DIR}/*")
set_target_properties(carnage3d PROPERTIES LINK_DEPENDS "${WEB_PACKED_FILES}")

# carnage3D_wasm.html loads carnage3D.js
set_target_properties(carnage3d PROPERTIES OUTPUT_NAME carnage3D SUFFIX .js)
configure_file(web/carnage3D_wasm.html carnage3D_wasm.html COPYONLY)
