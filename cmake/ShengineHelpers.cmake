function(shengine_game_assets target)
	set(assets "${CMAKE_CURRENT_SOURCE_DIR}/assets")
	foreach(folder fonts textures models data)
		file(MAKE_DIRECTORY "${assets}/${folder}")
	endforeach()

	# a target of its own, so it runs on every build, even when only an asset changed and nothing needs recompiling
	add_custom_target(${target}_copy_assets
		COMMAND ${CMAKE_COMMAND} -E copy_directory "${assets}" "$<TARGET_FILE_DIR:${target}>/assets"
		COMMENT "Copying assets/ next to ${target}")
	set_target_properties(${target}_copy_assets PROPERTIES FOLDER assets)
	add_dependencies(${target} ${target}_copy_assets)

	install(DIRECTORY "${assets}" DESTINATION .)

	# the Visual Studio debugger starts the game in the game's own folder, which is where assets/ is
	set_target_properties(${target} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()