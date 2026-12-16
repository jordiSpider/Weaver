# ------------------------------------------------------------
# Architecture check: measures module coupling from the CMake targets.
# Enabled with -DWEAVER_ARCH_CHECK=ON (see the *-architecture presets).
# Adds the `architecture_check` target (not part of ALL) and, when
# testing is enabled, a ctest entry with the same name.
# ------------------------------------------------------------
include_guard(GLOBAL)

option(WEAVER_ARCH_CHECK "Enable the module architecture check target" OFF)

# enable_testing() only takes effect at directory scope, not inside a function.
if(WEAVER_ARCH_CHECK)
	enable_testing()
endif()

function(weaver_enable_architecture_check)
	if(NOT WEAVER_ARCH_CHECK)
		return()
	endif()

	find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

	# CMake generates the model consumed by the script at the end of configure.
	if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.27)
		cmake_file_api(QUERY API_VERSION 1 CODEMODEL 2)
	else()
		# Older CMake only honours queries that exist before the first configure.
		set(query_dir "${CMAKE_BINARY_DIR}/.cmake/api/v1/query")
		file(MAKE_DIRECTORY "${query_dir}")
		file(WRITE "${query_dir}/codemodel-v2" "")
	endif()

	set(arch_command
		"${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/architecture_check.py"
		--build-dir "${CMAKE_BINARY_DIR}"
		--config "$<CONFIG>"
		--rules "${CMAKE_SOURCE_DIR}/tools/architecture_rules.json"
		--compare "${CMAKE_SOURCE_DIR}/tools/architecture_baseline.json"
		--out "${CMAKE_BINARY_DIR}/architecture")

	add_custom_target(architecture_check
		COMMAND ${arch_command}
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
		COMMENT "Checking module architecture"
		USES_TERMINAL
		VERBATIM)

	enable_testing()
	add_test(NAME architecture_check COMMAND ${arch_command}
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endfunction()
