find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

set(WEAVER_SERIALIZATION_TEST_CONFIG_ROOT
	"${CMAKE_SOURCE_DIR}/tests/functional/serialization/configs"
	CACHE PATH "Root directory containing text and binary serialization test configurations")
set(WEAVER_FUNCTIONAL_OUTPUT_ANALYZER "filesystem" CACHE STRING
	"Output analyzer used by functional tests")
set_property(CACHE WEAVER_FUNCTIONAL_OUTPUT_ANALYZER PROPERTY STRINGS filesystem)
set(WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR
	"${CMAKE_CURRENT_BINARY_DIR}/functional_failures" CACHE PATH
	"Directory where failing functional tests preserve reproduction configurations and logs")
set(WEAVER_POPULATION_CHANGE_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/population_addition")
set(WEAVER_ANIMAL_SPECIES_ADDITIONS_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/animal_species_additions")
set(WEAVER_RESOURCE_SPECIES_ADDITIONS_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/resource_species_additions")
set(WEAVER_OBSTACLE_PATCH_ADDITIONS_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/obstacle_patch_additions")
set(WEAVER_MOISTURE_PATCH_ADDITIONS_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/moisture_patch_additions")
set(WEAVER_HABITAT_DOMAIN_PATCH_ADDITIONS_TEST_CONFIG
	"${CMAKE_CURRENT_SOURCE_DIR}/serialization/configs/changes/habitat_domain_patch_additions")

include(ProcessorCount)
ProcessorCount(WEAVER_AVAILABLE_PROCESSORS)
if(WEAVER_AVAILABLE_PROCESSORS LESS 1)
	set(WEAVER_AVAILABLE_PROCESSORS 1)
endif()

set(all_serialization_configurations)
foreach(checkpoint_format IN ITEMS text binary)
	set(format_root "${WEAVER_SERIALIZATION_TEST_CONFIG_ROOT}/${checkpoint_format}")
	if(NOT IS_DIRECTORY "${format_root}")
		message(FATAL_ERROR "Missing ${checkpoint_format} checkpoint config directory: ${format_root}")
	endif()

	file(GLOB format_candidates
		LIST_DIRECTORIES true
		CONFIGURE_DEPENDS
		"${format_root}/*")
	set(format_configurations)
	foreach(config_path IN LISTS format_candidates)
		if(IS_DIRECTORY "${config_path}")
			list(APPEND format_configurations "${config_path}")
		endif()
	endforeach()
	if(IS_DIRECTORY "${format_root}/minimal_landscape")
		file(GLOB_RECURSE minimal_landscape_files CONFIGURE_DEPENDS
			"${format_root}/minimal_landscape/*")
		file(READ "${format_root}/minimal_landscape/landscape_map_params.json" base_map_params)
		string(JSON base_simulation_type GET "${base_map_params}" landscape mapConfig simulationType)
		foreach(simulation_type IN ITEMS Arthropods Dinosaurs)
			string(TOLOWER "${simulation_type}" simulation_type_id)
			set(variant_config "${CMAKE_CURRENT_BINARY_DIR}/generated_serialization_configs/${checkpoint_format}/${simulation_type_id}_landscape")
			file(MAKE_DIRECTORY "${variant_config}")
			file(COPY "${format_root}/minimal_landscape/" DESTINATION "${variant_config}")
			string(REPLACE
				"\"simulationType\": \"${base_simulation_type}\""
				"\"simulationType\": \"${simulation_type}\""
				variant_map_params
				"${base_map_params}")
			if("${variant_map_params}" STREQUAL "${base_map_params}")
				message(FATAL_ERROR "Could not set simulationType=${simulation_type} in the minimal landscape fixture")
			endif()
			file(WRITE "${variant_config}/landscape_map_params.json" "${variant_map_params}")
			list(APPEND format_configurations "${variant_config}")
		endforeach()
	endif()
	if(NOT format_configurations)
		message(FATAL_ERROR "No test configurations found under ${format_root}")
	endif()
	set("${checkpoint_format}_configurations" "${format_configurations}")
	list(APPEND all_serialization_configurations ${format_configurations})
endforeach()

list(LENGTH all_serialization_configurations serialization_configuration_count)
math(EXPR WEAVER_FUNCTIONAL_THREADS_PER_CASE
	"${WEAVER_AVAILABLE_PROCESSORS} / ${serialization_configuration_count}")
if(WEAVER_FUNCTIONAL_THREADS_PER_CASE LESS 1)
	set(WEAVER_FUNCTIONAL_THREADS_PER_CASE 1)
endif()

set(WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE "functional_failure_artifacts_cleaned")
add_test(NAME "functional_failure_artifacts_cleanup"
	COMMAND "${Python3_EXECUTABLE}"
		"${CMAKE_CURRENT_SOURCE_DIR}/clear_failure_artifacts.py"
		--artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
		--build-dir "${CMAKE_CURRENT_BINARY_DIR}"
)
set_tests_properties("functional_failure_artifacts_cleanup" PROPERTIES
	FIXTURES_SETUP "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
	PROCESSORS 1
	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
	LABELS "functional;setup;failure-artifacts"
)

foreach(checkpoint_format IN ITEMS text binary)
	set(format_configurations "${${checkpoint_format}_configurations}")
	foreach(config_path IN LISTS format_configurations)
		get_filename_component(config_name "${config_path}" NAME)
		string(MAKE_C_IDENTIFIER "${checkpoint_format}_${config_name}" case_id)
		set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/serialization_work/${case_id}")
		set(fixture_name "serialization_fixture_${case_id}")
		set(restored_fixture_name "serialization_restored_fixture_${case_id}")
		set(comparison_fixture_name "serialization_compared_fixture_${case_id}")
		set(generation_test "serialization_${case_id}_generate_checkpoint")
		set(deserialization_test "serialization_${case_id}_deserialize_checkpoint")
		set(comparison_test "serialization_${case_id}_compare_checkpoint_state")
		set(comparison_population_change_args)
		if(config_name STREQUAL "minimal_landscape")
			set(comparison_population_change_args --preserve-resume-output)
		endif()

		add_test(NAME "${generation_test}"
			COMMAND "${Python3_EXECUTABLE}"
				"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_checkpoint_tests.py"
				--executable "$<TARGET_FILE:WeaverCLI>"
				--config-path "${config_path}"
				--checkpoint-format "${checkpoint_format}"
				--phase generate
				--work-dir "${work_dir}"
				--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
				--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
		)
		add_test(NAME "${comparison_test}"
			COMMAND "${Python3_EXECUTABLE}"
				"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_checkpoint_tests.py"
				--executable "$<TARGET_FILE:WeaverCLI>"
				--config-path "${config_path}"
				--checkpoint-format "${checkpoint_format}"
				--phase compare
				--work-dir "${work_dir}"
				--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
				--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
				${comparison_population_change_args}
		)
		add_test(NAME "${deserialization_test}"
			COMMAND "${Python3_EXECUTABLE}"
				"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_checkpoint_tests.py"
				--executable "$<TARGET_FILE:WeaverCLI>"
				--config-path "${config_path}"
				--checkpoint-format "${checkpoint_format}"
				--phase deserialize
				--work-dir "${work_dir}"
				--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
				--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
		)

		set_tests_properties("${generation_test}" PROPERTIES
			FIXTURES_SETUP "${fixture_name}"
			FIXTURES_REQUIRED "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
			PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
			WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
			LABELS "functional;serialization;checkpoint-generation"
		)
		set_tests_properties("${deserialization_test}" PROPERTIES
			DEPENDS "${generation_test}"
			FIXTURES_REQUIRED "${fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
			FIXTURES_SETUP "${restored_fixture_name}"
			PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
			WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
			LABELS "functional;serialization;checkpoint-deserialization"
		)

		if(config_name STREQUAL "minimal_landscape")
			set(population_change_test "functional_${checkpoint_format}_population_change_addition")
			set(population_change_work_dir "${CMAKE_CURRENT_BINARY_DIR}/population_changes_work/${case_id}")
			add_test(NAME "${population_change_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_population_change_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--checkpoint-output "${work_dir}/resume_output"
					--change-config "${WEAVER_POPULATION_CHANGE_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${population_change_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${population_change_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;population-addition"
			)

			set(animal_species_additions_test "functional_${checkpoint_format}_animal_species_additions")
			set(animal_species_additions_work_dir "${CMAKE_CURRENT_BINARY_DIR}/species_work/${case_id}")
			add_test(NAME "${animal_species_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_animal_species_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_ANIMAL_SPECIES_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${animal_species_additions_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${animal_species_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;animal-species-additions"
			)

			set(resource_species_additions_test "functional_${checkpoint_format}_resource_species_additions")
			set(resource_species_additions_work_dir "${CMAKE_CURRENT_BINARY_DIR}/resource_work/${case_id}")
			add_test(NAME "${resource_species_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_resource_species_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_RESOURCE_SPECIES_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${resource_species_additions_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${resource_species_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;resource-species-additions"
			)

			set(resource_patch_additions_test "functional_${checkpoint_format}_resource_patch_additions")
			set(resource_species_patch_work_dir "${CMAKE_CURRENT_BINARY_DIR}/resource_patch_work/${case_id}")
			add_test(NAME "${resource_patch_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_resource_species_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_RESOURCE_SPECIES_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${resource_patch_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--patch-only
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${resource_patch_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;resource-patch-additions"
			)

			set(obstacle_patch_additions_test "functional_${checkpoint_format}_obstacle_patch_additions")
			set(obstacle_patch_work_dir "${CMAKE_CURRENT_BINARY_DIR}/obstacle_work/${case_id}")
			add_test(NAME "${obstacle_patch_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_obstacle_patch_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_OBSTACLE_PATCH_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${obstacle_patch_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${obstacle_patch_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;obstacle-patch-additions"
			)

			set(moisture_patch_additions_test "functional_${checkpoint_format}_moisture_patch_additions")
			set(moisture_patch_work_dir "${CMAKE_CURRENT_BINARY_DIR}/moisture_work/${case_id}")
			add_test(NAME "${moisture_patch_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_moisture_patch_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_MOISTURE_PATCH_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${moisture_patch_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${moisture_patch_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;moisture-patch-additions"
			)

			set(habitat_domain_patch_additions_test "functional_${checkpoint_format}_habitat_domain_patch_additions")
			set(habitat_domain_patch_work_dir "${CMAKE_CURRENT_BINARY_DIR}/habitat_domain_work/${case_id}")
			add_test(NAME "${habitat_domain_patch_additions_test}"
				COMMAND "${Python3_EXECUTABLE}"
					"${CMAKE_CURRENT_SOURCE_DIR}/serialization/run_habitat_domain_patch_additions_tests.py"
					--executable "$<TARGET_FILE:WeaverCLI>"
					--base-config "${config_path}"
					--change-config "${WEAVER_HABITAT_DOMAIN_PATCH_ADDITIONS_TEST_CONFIG}"
					--checkpoint-format "${checkpoint_format}"
					--work-dir "${habitat_domain_patch_work_dir}"
					--parallel "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
					--output-analyzer "${WEAVER_FUNCTIONAL_OUTPUT_ANALYZER}"
					--failure-artifact-dir "${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR}"
			)
			set_tests_properties("${habitat_domain_patch_additions_test}" PROPERTIES
				DEPENDS "${comparison_test}"
				FIXTURES_REQUIRED "${comparison_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
				PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				LABELS "functional;changes;habitat-domain-patch-additions"
			)
		endif()

		set_tests_properties("${comparison_test}" PROPERTIES
			DEPENDS "${deserialization_test}"
			FIXTURES_REQUIRED "${restored_fixture_name};${WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_CLEANUP_FIXTURE}"
			FIXTURES_SETUP "${comparison_fixture_name}"
			PROCESSORS "${WEAVER_FUNCTIONAL_THREADS_PER_CASE}"
			WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
			LABELS "functional;serialization;checkpoint-state-comparison"
		)
	endforeach()
endforeach()
