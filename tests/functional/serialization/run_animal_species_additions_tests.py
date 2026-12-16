import argparse
import csv
import json
import shutil
import subprocess
import sys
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
SOURCE_SPECIES_NAME = "Cricotopus_spx"
ADDED_SPECIES_NAME = "Cricotopus_spx_clone"
EXPECTED_ADDED_POPULATION = 1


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


def create_added_species_config(base_config):
	existing_names = set()
	source_configs = []
	for species_file in (base_config / "animals").glob("*.json"):
		with species_file.open(encoding="utf-8") as file:
			species_config = json.load(file)
		species_name = species_config["animal"]["name"]
		existing_names.add(species_name)
		if species_name == SOURCE_SPECIES_NAME:
			source_configs.append(species_config)

	if len(source_configs) != 1:
		raise ValueError(
			f"Expected one source species named '{SOURCE_SPECIES_NAME}' in {base_config / 'animals'}, "
			f"found {len(source_configs)}"
		)
	if ADDED_SPECIES_NAME in existing_names:
		raise ValueError(
			f"Added species name '{ADDED_SPECIES_NAME}' already exists in the base configuration"
		)

	new_species_config = source_configs[0]
	population_by_instar = new_species_config["animal"]["individualsPerInstar"]
	if not population_by_instar:
		raise ValueError(f"Source species '{SOURCE_SPECIES_NAME}' has no instars")

	number_of_instars = len(population_by_instar)
	new_species_config["animal"]["name"] = ADDED_SPECIES_NAME
	new_species_config["animal"]["individualsPerInstar"] = [
		EXPECTED_ADDED_POPULATION
	] + [0] * (number_of_instars - 1)
	return new_species_config, number_of_instars


def extend_ontogenetic_matrix(source_path, destination_path, number_of_instars):
	with source_path.open(encoding="utf-8-sig", newline="") as matrix_file:
		rows = list(csv.reader(matrix_file))
	if not rows:
		raise ValueError(f"Ontogenetic-link matrix is empty: {source_path}")

	header = rows[0]
	source_columns = [
		header.index(f"{SOURCE_SPECIES_NAME}${instar}")
		for instar in range(1, number_of_instars + 1)
	]
	for row_number, row in enumerate(rows[1:], start=2):
		if len(row) != len(header):
			raise ValueError(
				f"Invalid row width in {source_path} at row {row_number}: "
				f"expected {len(header)} cells, found {len(row)}"
			)

	header.extend(
		f"{ADDED_SPECIES_NAME}${instar}"
		for instar in range(1, number_of_instars + 1)
	)
	for row in rows[1:]:
		row.extend(row[column] for column in source_columns)

	row_width = len(header)
	for instar in range(1, number_of_instars + 1):
		rows.append(
			[f"{ADDED_SPECIES_NAME}${instar}"] + ["0"] * (row_width - 1)
		)

	with destination_path.open("w", encoding="utf-8", newline="") as matrix_file:
		csv.writer(matrix_file, lineterminator="\n").writerows(rows)


def prepare_resume_config(args, analyzer, checkpoint_generation_output):
	resume_config = args.work_dir / "resume_config"
	resume_config.mkdir()
	shutil.copy2(args.change_config / "simulation_params.json", resume_config / "simulation_params.json")
	shutil.copy2(args.base_config / "landscape_life_params.json", resume_config / "landscape_life_params.json")
	for config_directory in RESUME_CONFIG_DIRECTORIES:
		(resume_config / config_directory).mkdir(parents=True, exist_ok=True)

	new_species_config, number_of_instars = create_added_species_config(args.base_config)
	new_species_path = resume_config / "animals" / f"{ADDED_SPECIES_NAME}.json"
	with new_species_path.open("w", encoding="utf-8") as species_file:
		json.dump(new_species_config, species_file, indent=2)
		species_file.write("\n")

	for matrix_name in ("ontogeneticLinksPreference.csv", "ontogeneticLinksProfitability.csv"):
		extend_ontogenetic_matrix(
			args.base_config / matrix_name,
			resume_config / matrix_name,
			number_of_instars,
		)

	analyzer.stage_checkpoint_for_resume(
		checkpoint_generation_output,
		args.checkpoint_format,
		resume_config,
	)
	return resume_config


def run_animal_species_additions(args, analyzer):
	args.work_dir.mkdir(parents=True, exist_ok=True)
	checkpoint_generation_output = args.work_dir / "checkpoint_generation_output"
	resume_config = args.work_dir / "resume_config"
	animal_species_additions_output = args.work_dir / "animal_species_additions_output"
	for path in (checkpoint_generation_output, resume_config, animal_species_additions_output):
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
	resume_config = prepare_resume_config(args, analyzer, checkpoint_generation_output)
	run_weaver(
		args.executable,
		RESUME_MODES[args.checkpoint_format],
		resume_config,
		animal_species_additions_output,
		args.parallel,
	)
	analyzer.assert_species_population(
		animal_species_additions_output,
		ADDED_SPECIES_NAME,
		EXPECTED_ADDED_POPULATION,
	)

	for path in (checkpoint_generation_output, resume_config, animal_species_additions_output):
		clear_path(path)
	print(f"[PASS] {args.checkpoint_format}: animal species additions", flush=True)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--executable", required=True, type=Path)
	parser.add_argument("--base-config", required=True, type=Path)
	parser.add_argument("--change-config", required=True, type=Path)
	parser.add_argument("--checkpoint-format", required=True, choices=tuple(RESUME_MODES))
	parser.add_argument("--work-dir", required=True, type=Path)
	parser.add_argument("--parallel", required=True, type=int)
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
		parser.error(f"Animal species additions configuration does not exist: {args.change_config}")
	if not (args.change_config / "simulation_params.json").is_file():
		parser.error(f"Animal species addition simulation parameters are missing: {args.change_config}")
	if args.parallel < 1:
		parser.error("--parallel must be at least one")

	try:
		analyzer = create_output_analyzer(args.output_analyzer)
	except ValueError as error:
		print(f"Functional-test setup error: {error}", file=sys.stderr)
		return 2

	try:
		run_animal_species_additions(args, analyzer)
	except (AssertionError, KeyError, OSError, ValueError, subprocess.SubprocessError) as error:
		print(
			f"[FAIL] {args.checkpoint_format}: animal species additions: {error}",
			file=sys.stderr,
		)
		configurations = {
			"base_config": args.base_config,
			"animal_species_additions_config": args.change_config,
			"resume_config": args.work_dir / "resume_config",
		}
		outputs = {
			"checkpoint_generation_output": args.work_dir / "checkpoint_generation_output",
			"animal_species_additions_output": args.work_dir / "animal_species_additions_output",
		}
		details = {
			"test": "animal_species_additions",
			"checkpoint_format": args.checkpoint_format,
			"executable": str(args.executable.resolve()),
			"parallel": args.parallel,
			"config_used": str(args.work_dir / "resume_config"),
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
				f"animal_species_additions_{args.checkpoint_format}",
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
