import argparse
import csv
import json
import shutil
import subprocess
import sys
from copy import deepcopy
from pathlib import Path

from failure_artifacts import preserve_failure_artifacts
from output_analyzers import create_output_analyzer


RESUME_MODES = {
	"text": "FromTextCheckpoint",
	"binary": "FromBinaryCheckpoint",
}
RESUME_CONFIG_DIRECTORIES = (
	"animals",
	"resources",
	"population_changes/additions",
	"patches/obstacle",
	"patches/habitat_domain",
	"patches/moisture",
	"patches/resource",
)
ADDED_RESOURCE_SPECIES_NAME = "Biofilm_clone"
SOURCE_RESOURCE_SPECIES_NAME = "Biofilm"
PATCH_BOTTOM_LEFT = [1050, 0]
PATCH_TOP_RIGHT = [1250, 1000]
PATCH_CELL_BOUNDS = (21, 0, 25, 20)


class WeaverExecutionError(AssertionError):
	def __init__(self, command, result):
		self.command = command
		self.stdout = result.stdout
		self.stderr = result.stderr
		super().__init__(
			f"WeaverCLI failed in mode '{command[2]}' for config '{command[4]}' "
			f"with exit code {result.returncode}:\n"
			f"stdout:\n{result.stdout[-3000:]}\n"
			f"stderr:\n{result.stderr[-3000:]}"
		)


def clear_path(path):
	if path.is_dir() and not path.is_symlink():
		shutil.rmtree(path)
	elif path.exists() or path.is_symlink():
		path.unlink()


def run_weaver(executable, mode, config_path, output_root, parallel_threads):
	output_root.mkdir()
	command = [
		str(executable),
		"--mode",
		mode,
		"--input_config",
		str(config_path),
		"--output_folder",
		str(output_root),
		"--parallel",
		str(parallel_threads),
		"--silent",
	]
	result = subprocess.run(command, capture_output=True, text=True)
	if result.returncode != 0:
		raise WeaverExecutionError(command, result)


def create_added_resource_species(base_config, resume_config):
	source_configs = []
	existing_names = set()
	for species_file in (base_config / "resources").glob("*.json"):
		with species_file.open(encoding="utf-8") as file:
			species_config = json.load(file)
		species_name = species_config["resource"]["name"]
		existing_names.add(species_name)
		if species_name == SOURCE_RESOURCE_SPECIES_NAME:
			source_configs.append(species_config)

	if len(source_configs) != 1:
		raise ValueError(
			f"Expected one source resource species named '{SOURCE_RESOURCE_SPECIES_NAME}' "
			f"in {base_config / 'resources'}, found {len(source_configs)}"
		)
	if ADDED_RESOURCE_SPECIES_NAME in existing_names:
		raise ValueError(
			f"Added resource species name '{ADDED_RESOURCE_SPECIES_NAME}' already exists "
			"in the base configuration"
		)

	new_species_config = deepcopy(source_configs[0])
	new_species_config["resource"]["name"] = ADDED_RESOURCE_SPECIES_NAME
	new_species_path = resume_config / "resources" / f"{ADDED_RESOURCE_SPECIES_NAME}.json"
	with new_species_path.open("w", encoding="utf-8") as species_file:
		json.dump(new_species_config, species_file, indent=2)
		species_file.write("\n")


def create_added_resource_patch(base_config, resume_config):
	source_patches = []
	patch_directory = base_config / "patches" / "resource"
	for patch_file in patch_directory.glob("*.json"):
		with patch_file.open(encoding="utf-8") as file:
			patch_config = json.load(file)
		if patch_config["patch"]["resourceSpecies"] == SOURCE_RESOURCE_SPECIES_NAME:
			source_patches.append(patch_config)

	if len(source_patches) != 1:
		raise ValueError(
			f"Expected one resource patch for '{SOURCE_RESOURCE_SPECIES_NAME}' "
			f"in {patch_directory}, found {len(source_patches)}"
		)

	new_patch_config = deepcopy(source_patches[0])
	patch_shape = new_patch_config["patch"]["shape"]
	if patch_shape["type"] != "Cubic":
		raise ValueError(f"Expected a cubic source patch for '{SOURCE_RESOURCE_SPECIES_NAME}'")
	original_top_right = patch_shape["cubicParams"]["topRightCorner"]
	if PATCH_BOTTOM_LEFT[0] < original_top_right[0]:
		raise ValueError("The added Biofilm patch would overlap the existing Biofilm patch")
	patch_shape["cubicParams"]["bottomLeftCorner"] = PATCH_BOTTOM_LEFT
	patch_shape["cubicParams"]["topRightCorner"] = PATCH_TOP_RIGHT
	new_patch_path = resume_config / "patches" / "resource" / "Biofilm_added_patch.json"
	with new_patch_path.open("w", encoding="utf-8") as patch_file:
		json.dump(new_patch_config, patch_file, indent=2)
		patch_file.write("\n")


def extend_ontogenetic_matrix(source_path, destination_path):
	with source_path.open(encoding="utf-8-sig", newline="") as matrix_file:
		rows = list(csv.reader(matrix_file))
	if not rows:
		raise ValueError(f"Ontogenetic-link matrix is empty: {source_path}")

	header = rows[0]
	if not header:
		raise ValueError(f"Ontogenetic-link matrix has no header: {source_path}")
	if any(row[0] == f"{ADDED_RESOURCE_SPECIES_NAME}$1" for row in rows[1:] if row):
		raise ValueError(
			f"Ontogenetic-link matrix already contains '{ADDED_RESOURCE_SPECIES_NAME}$1': {source_path}"
		)
	for row_number, row in enumerate(rows[1:], start=2):
		if len(row) != len(header):
			raise ValueError(
				f"Invalid row width in {source_path} at row {row_number}: "
				f"expected {len(header)} cells, found {len(row)}"
			)

	rows.append([f"{ADDED_RESOURCE_SPECIES_NAME}$1"] + ["0"] * (len(header) - 1))
	with destination_path.open("w", encoding="utf-8", newline="") as matrix_file:
		csv.writer(matrix_file, lineterminator="\n").writerows(rows)


def prepare_resume_config(
	args,
	analyzer,
	checkpoint_generation_output,
	config_name,
	add_resource_species,
	add_resource_patch,
):
	resume_config = args.work_dir / config_name
	resume_config.mkdir()
	shutil.copy2(args.change_config / "simulation_params.json", resume_config / "simulation_params.json")
	shutil.copy2(args.base_config / "landscape_life_params.json", resume_config / "landscape_life_params.json")
	for config_directory in RESUME_CONFIG_DIRECTORIES:
		(resume_config / config_directory).mkdir(parents=True, exist_ok=True)

	if add_resource_species:
		create_added_resource_species(args.base_config, resume_config)
		for matrix_name in ("ontogeneticLinksPreference.csv", "ontogeneticLinksProfitability.csv"):
			extend_ontogenetic_matrix(
				args.base_config / matrix_name,
				resume_config / matrix_name,
			)
	if add_resource_patch:
		create_added_resource_patch(args.base_config, resume_config)

	analyzer.stage_checkpoint_for_resume(
		checkpoint_generation_output,
		args.checkpoint_format,
		resume_config,
	)
	return resume_config


def run_resource_change_test(args, analyzer):
	test_name = (
		"resource_patch_additions" if args.patch_only else "resource_species_additions"
	)
	args.work_dir.mkdir(parents=True, exist_ok=True)
	checkpoint_generation_output = args.work_dir / "checkpoint_generation_output"
	baseline_config = args.work_dir / "baseline_config"
	changed_config = args.work_dir / "changed_config"
	baseline_output = args.work_dir / "baseline_output"
	changed_output = args.work_dir / "changed_output"
	for path in (checkpoint_generation_output, baseline_config, changed_config, baseline_output, changed_output):
		clear_path(path)

	run_weaver(
		args.executable,
		"FromConfig",
		args.base_config,
		checkpoint_generation_output,
		args.parallel,
	)
	analyzer.assert_checkpoint_formats(
		checkpoint_generation_output,
		{args.checkpoint_format},
	)

	baseline_config = prepare_resume_config(
		args,
		analyzer,
		checkpoint_generation_output,
		"baseline_config",
		False,
		False,
	)
	changed_config = prepare_resume_config(
		args,
		analyzer,
		checkpoint_generation_output,
		"changed_config",
		not args.patch_only,
		args.patch_only,
	)

	run_weaver(
		args.executable,
		RESUME_MODES[args.checkpoint_format],
		baseline_config,
		baseline_output,
		args.parallel,
	)
	run_weaver(
		args.executable,
		RESUME_MODES[args.checkpoint_format],
		changed_config,
		changed_output,
		args.parallel,
	)
	if args.patch_only:
		analyzer.assert_resource_species_mass_increased_in_region(
			baseline_output,
			changed_output,
			SOURCE_RESOURCE_SPECIES_NAME,
			*PATCH_CELL_BOUNDS,
		)
	else:
		analyzer.assert_resource_species_column_added(
			baseline_output,
			changed_output,
			ADDED_RESOURCE_SPECIES_NAME,
		)

	for path in (checkpoint_generation_output, baseline_config, changed_config, baseline_output, changed_output):
		clear_path(path)
	print(f"[PASS] {args.checkpoint_format}: {test_name}", flush=True)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--executable", required=True, type=Path)
	parser.add_argument("--base-config", required=True, type=Path)
	parser.add_argument("--change-config", required=True, type=Path)
	parser.add_argument("--checkpoint-format", required=True, choices=tuple(RESUME_MODES))
	parser.add_argument("--work-dir", required=True, type=Path)
	parser.add_argument("--parallel", required=True, type=int)
	parser.add_argument("--patch-only", action="store_true")
	parser.add_argument("--output-analyzer", default="filesystem")
	parser.add_argument("--failure-artifact-dir", type=Path)
	args = parser.parse_args()
	if args.failure_artifact_dir is None:
		args.failure_artifact_dir = args.work_dir.parent / "functional_failures"

	if not args.executable.is_file():
		parser.error(f"WeaverCLI executable does not exist: {args.executable}")
	if not args.base_config.is_dir():
		parser.error(f"Base checkpoint configuration does not exist: {args.base_config}")
	if not args.change_config.is_dir():
		parser.error(f"Resource species additions configuration does not exist: {args.change_config}")
	if not (args.change_config / "simulation_params.json").is_file():
		parser.error(f"Resource change simulation parameters are missing: {args.change_config}")
	if args.parallel < 1:
		parser.error("--parallel must be at least one")

	try:
		analyzer = create_output_analyzer(args.output_analyzer)
	except ValueError as error:
		print(f"Functional-test setup error: {error}", file=sys.stderr)
		return 2

	try:
		run_resource_change_test(args, analyzer)
	except (AssertionError, KeyError, OSError, ValueError, subprocess.SubprocessError) as error:
		test_name = (
			"resource_patch_additions" if args.patch_only else "resource_species_additions"
		)
		print(
			f"[FAIL] {args.checkpoint_format}: {test_name}: {error}",
			file=sys.stderr,
		)
		configurations = {
			"base_config": args.base_config,
			"resource_species_additions_config": args.change_config,
			"baseline_resume_config": args.work_dir / "baseline_config",
			"changed_resume_config": args.work_dir / "changed_config",
		}
		outputs = {
			"checkpoint_generation_output": args.work_dir / "checkpoint_generation_output",
			"baseline_output": args.work_dir / "baseline_output",
			"changed_output": args.work_dir / "changed_output",
		}
		details = {
			"test": test_name,
			"checkpoint_format": args.checkpoint_format,
			"executable": str(args.executable.resolve()),
			"parallel": args.parallel,
			"config_used": str(args.work_dir / "changed_config"),
		}
		stdout = None
		stderr = None
		if isinstance(error, WeaverExecutionError):
			details["command"] = error.command
			details["config_used"] = error.command[error.command.index("--input_config") + 1]
			stdout = error.stdout
			stderr = error.stderr
		try:
			artifact_dir = preserve_failure_artifacts(
				args.failure_artifact_dir,
				f"{details['test']}_{args.checkpoint_format}",
				configurations,
				error,
				details,
				stdout,
				stderr,
				outputs,
			)
			print(f"Failure reproduction artifacts saved to: {artifact_dir}", file=sys.stderr)
		except OSError as artifact_error:
			print(f"Could not preserve failure artifacts: {artifact_error}", file=sys.stderr)
		return 1
	return 0


if __name__ == "__main__":
	sys.exit(main())
