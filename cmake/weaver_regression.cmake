# ------------------------------------------------------------
# Deterministic regression check: runs WeaverCLI on a fixed-seed scenario
# and compares its numeric outputs with the stored reference.
# Enabled with -DWEAVER_REGRESSION_CHECK=ON (see the *-regression presets).
# Adds the `regression_check` target (not part of ALL) and, when
# testing is enabled, a ctest entry with the same name.
# ------------------------------------------------------------
include_guard(GLOBAL)

option(WEAVER_REGRESSION_CHECK "Enable the deterministic regression check target" OFF)

# enable_testing() only takes effect at directory scope, not inside a function.
if(WEAVER_REGRESSION_CHECK)
	enable_testing()
endif()

function(weaver_enable_regression_check)
	if(NOT WEAVER_REGRESSION_CHECK)
		return()
	endif()

	find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

	set(regression_command
		"${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/regression_check.py"
		--exe "$<TARGET_FILE:WeaverCLI>")

	add_custom_target(regression_check
		COMMAND ${regression_command}
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
		DEPENDS WeaverCLI
		COMMENT "Checking deterministic regression"
		USES_TERMINAL
		VERBATIM)

	enable_testing()
	add_test(NAME regression_check COMMAND ${regression_command}
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
	set_tests_properties(regression_check PROPERTIES LABELS regression)
endfunction()
