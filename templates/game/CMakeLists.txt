cmake_minimum_required(VERSION 3.21)
project(game VERSION 1.0.0 LANGUAGES CXX)

# Get the engine
if(NOT TARGET shengine::shengine)
	if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engine/CMakeLists.txt")
		set(FETCHCONTENT_SOURCE_DIR_SHENGINE "${CMAKE_CURRENT_SOURCE_DIR}/engine")
	endif()
	include(FetchContent)
	FetchContent_Declare(shengine GIT_REPOSITORY https://github.com/shayusername/shengine.git GIT_TAG master GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(shengine)
endif()

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(game ${GAME_SOURCES})
target_link_libraries(game PRIVATE shengine::shengine)

# Visual Studio: press F5 to run the game instead of the first project in the list
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)

# creates assets
shengine_game_assets(game)

# ---- packaging: "cmake --install build --config Release --prefix dist" makes a folder you can ship,
# and "cpack --config build/CPackConfig.cmake -C Release" makes a zip of it
install(TARGETS game RUNTIME DESTINATION .)
if(PROJECT_IS_TOP_LEVEL)
	set(CPACK_GENERATOR ZIP)
	include(CPack)
endif()