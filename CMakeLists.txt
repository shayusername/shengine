cmake_minimum_required(VERSION 3.21)
project(shengine VERSION 1.0.0 LANGUAGES C CXX)

option(SHENGINE_BUILD_TEMPLATE "Build the template game as a quick check that the engine works" ${PROJECT_IS_TOP_LEVEL})

# Windows: link the C++ runtime into the exe, like the old Visual Studio project did, so a game runs without the VC++ redistributable.
# It is a cache setting so it is also seen by the game that uses the engine.
if(MSVC AND NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "")
endif()

include(cmake/ShengineDependencies.cmake)
include(cmake/ShengineHelpers.cmake)

# ---- glad (OpenGL loader), generated code kept in the repo because it is specific to the GL version the engine uses
add_library(glad STATIC shengine/external/glad/src/glad.c)
target_include_directories(glad PUBLIC shengine/external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# ---- the shaders are turned into a generated source file, so a game needs no shaders folder
file(GLOB SHENGINE_SHADERS CONFIGURE_DEPENDS shengine/shaders/*.vs shengine/shaders/*.fs)
set(SHENGINE_SHADER_SOURCE "${CMAKE_CURRENT_BINARY_DIR}/generated/shader_sources.cpp")
add_custom_command(
	OUTPUT "${SHENGINE_SHADER_SOURCE}"
	COMMAND ${CMAKE_COMMAND} "-DSHADER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/shengine/shaders" "-DOUT_FILE=${SHENGINE_SHADER_SOURCE}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedShaders.cmake"
	DEPENDS ${SHENGINE_SHADERS} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedShaders.cmake"
	COMMENT "Embedding shaders"
	VERBATIM)

# ---- the engine
file(GLOB SHENGINE_SOURCES CONFIGURE_DEPENDS shengine/src/*.cpp)
file(GLOB SHENGINE_HEADERS CONFIGURE_DEPENDS shengine/include/shengine/*.h)
add_library(shengine STATIC ${SHENGINE_SOURCES} ${SHENGINE_HEADERS} ${SHENGINE_SHADERS} "${SHENGINE_SHADER_SOURCE}")
add_library(shengine::shengine ALIAS shengine)

target_include_directories(shengine PUBLIC shengine/include shengine/external/stb)
target_compile_features(shengine PUBLIC cxx_std_20)
target_link_libraries(shengine PUBLIC glad glm::glm glfw assimp::assimp freetype nlohmann_json::nlohmann_json)

# Visual Studio: list the engine's headers and shaders in the project, in folders that match the repository
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/shengine" FILES ${SHENGINE_SOURCES} ${SHENGINE_HEADERS} ${SHENGINE_SHADERS})
source_group(generated FILES "${SHENGINE_SHADER_SOURCE}")
set_target_properties(glad PROPERTIES FOLDER dependencies)

if(SHENGINE_BUILD_TEMPLATE)
	add_subdirectory(templates/game)
	# Visual Studio: F5 runs the template game
	set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
endif()