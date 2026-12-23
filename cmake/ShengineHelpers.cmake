# shengine_game_assets(<game target> <folder> [<folder> ...])
#
# Makes folders of game files (fonts, models, textures...) available to the game:
#   - they are copied next to the exe every build, so running from the IDE finds them
#   - they are included when the game is installed or packaged
# Folder names are relative to the CMakeLists.txt that calls this.
function(shengine_game_assets target)
	foreach(folder IN LISTS ARGN)
		set(source "${CMAKE_CURRENT_SOURCE_DIR}/${folder}")
		if(NOT EXISTS "${source}")
			message(WARNING "shengine_game_assets: '${folder}' does not exist, skipping it")
			continue()
		endif()

		# a target of its own, so it runs on every build, even when only an asset changed and nothing needs recompiling
		string(MAKE_C_IDENTIFIER "${target}_copy_${folder}" copy_target)
		add_custom_target(${copy_target}
			COMMAND ${CMAKE_COMMAND} -E copy_directory "${source}" "$<TARGET_FILE_DIR:${target}>/${folder}"
			COMMENT "Copying ${folder}/ next to ${target}")
		set_target_properties(${copy_target} PROPERTIES FOLDER assets)
		add_dependencies(${target} ${copy_target})
	endforeach()

	# the Visual Studio debugger starts the game in the folder the assets were copied to
	set_target_properties(${target} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>")
endfunction()