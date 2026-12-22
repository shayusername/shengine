cmake_minimum_required(VERSION 3.21)
project(game VERSION 1.0.0 LANGUAGES CXX)

# Get the engine. Inside the engine's own repository it is already there; anywhere else it is downloaded.
# To build against a copy of the engine you are editing, configure with -DFETCHCONTENT_SOURCE_DIR_SHENGINE=<path to that copy>
if(NOT TARGET shengine::shengine)
	include(FetchContent)
	FetchContent_Declare(shengine GIT_REPOSITORY https://github.com/shayusername/shengine.git GIT_TAG master GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(shengine)
endif()

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(game ${GAME_SOURCES})
target_link_libraries(game PRIVATE shengine::shengine)

# Visual Studio: press F5 to run the game instead of the first project in the list
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)

# folders of game files, copied next to the exe and included when packaging (uncomment the ones your game has)
# shengine_game_assets(game fonts models textures)

# ---- packaging: "cmake --install build --config Release --prefix dist" makes a folder you can ship,
# and "cpack --config build/CPackConfig.cmake -C Release" makes a zip of it
install(TARGETS game RUNTIME DESTINATION .)
if(PROJECT_IS_TOP_LEVEL)
	set(CPACK_GENERATOR ZIP)
	include(CPack)
endif()