find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(weaver_unit_tests
	unit_test_main.cpp
	serialization/SerializationRoundTripTests.cpp
	Misc/PathUtilsTests.cpp
	Misc/RandomTests.cpp
	validation/NullPropertyTests.cpp
)

if(MSVC)
	target_compile_options(weaver_unit_tests PRIVATE /bigobj)
endif()

target_link_libraries(weaver_unit_tests
	PRIVATE
		GTest::gtest
		weaver_config_validator
		weaver_core_misc
		weaver_app_maths_physics
		weaver_app_living_beings
		weaver_map_spatial_tree
)

gtest_discover_tests(weaver_unit_tests
	DISCOVERY_MODE PRE_TEST
	PROPERTIES LABELS unit
)

if(WEAVER_ENABLE_COVERAGE)
	find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
	find_program(GCOVR_EXECUTABLE gcovr REQUIRED)

	set(WEAVER_COVERAGE_REPORT_DIR "${CMAKE_BINARY_DIR}/coverage")
	set(WEAVER_SERIALIZATION_COVERAGE_SCRIPT
		"${CMAKE_SOURCE_DIR}/tools/serialization_coverage_report.py")

	add_custom_target(coverage_report
		COMMAND "${CMAKE_COMMAND}" -E make_directory "${WEAVER_COVERAGE_REPORT_DIR}"
		COMMAND "${GCOVR_EXECUTABLE}"
			--root "${CMAKE_SOURCE_DIR}"
			--filter src/
			--filter include/
			--object-directory "${CMAKE_BINARY_DIR}"
			--html-details "${WEAVER_COVERAGE_REPORT_DIR}/index.html"
			--json-summary "${WEAVER_COVERAGE_REPORT_DIR}/summary.json"
			--print-summary
		COMMAND "${GCOVR_EXECUTABLE}"
			--root "${CMAKE_SOURCE_DIR}"
			--filter src/
			--filter include/
			--object-directory "${CMAKE_BINARY_DIR}"
			--json "${WEAVER_COVERAGE_REPORT_DIR}/coverage.json"
		COMMAND "${Python3_EXECUTABLE}" "${WEAVER_SERIALIZATION_COVERAGE_SCRIPT}"
			"${WEAVER_COVERAGE_REPORT_DIR}/coverage.json"
			"${WEAVER_COVERAGE_REPORT_DIR}/serialization-summary.json"
			"${WEAVER_COVERAGE_REPORT_DIR}/serialization.html"
		WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
		DEPENDS weaver_unit_tests
		COMMENT "Generating overall and serialization coverage reports"
		VERBATIM
	)
endif()
