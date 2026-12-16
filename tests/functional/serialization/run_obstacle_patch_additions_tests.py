import argparse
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
PATCH_BOTTOM_LEFT = [800, 0]
PATCH_TOP_RIGHT = [850, 50]
SOURCE_PATCH_NAME = "obstacle_patch_1.json"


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


def create_added_obstacle_patch(base_config, resume_config):
	patch_directory = base_config / "patches" / "obstacle"
	source_path = patch_directory / SOURCE_PATCH_NAME
	if not source_path.is_file():
		raise ValueError(f"Base obstacle patch is missing: {source_path}")
	with source_path.open(encoding="utf-8") as file:
		patch_config = json.load(file)

	patch = patch_config["patch"]
	shape = patch["shape"]
	if shape["type"] != "Cubic":
		raise ValueError(f"Expected a cubic source obstacle patch: {source_path}")
	cubic_params = shape["cubicParams"]
	original_top_right = cubic_params["topRightCorner"]
	if PATCH_BOTTOM_LEFT[0] < original_top_right[0]:
		raise ValueError("The added obstacle patch would overlap the existing obstacle patch")

	map_config_path = base_config / "landscape_map_params.json"
	with map_config_path.open(encoding="utf-8") as file:
		map_config = json.load(file)["landscape"]["mapConfig"]["landscapeWideParams"]
	cell_size = float(map_config["minCellSize"])
	map_width = float(map_config["numberOfCellsAxisX"]) * cell_size
	map_height = float(map_config["numberOfCellsAxisY"]) * cell_size
	if PATCH_TOP_RIGHT[0] > map_width or PATCH_TOP_RIGHT[1] > map_height:
		raise ValueError("The added obstacle patch extends beyond the configured landscape")
	coordinates = (*PATCH_BOTTOM_LEFT, *PATCH_TOP_RIGHT)
	if any(coordinate % cell_size != 0 for coordinate in coordinates):
		raise ValueError("The added obstacle patch bounds must align with the configured cell size")
	patch_cell_bounds = tuple(int(coordinate / cell_size) for coordinate in coordinates)

	new_patch_config = deepcopy(patch_config)
	new_patch_config["patch"]["shape"]["cubicParams"]["bottomLeftCorner"] = PATCH_BOTTOM_LEFT
	new_patch_config["patch"]["shape"]["cubicParams"]["topRightCorner"] = PATCH_TOP_RIGHT
	new_patch_path = resume_config / "patches" / "obstacle" / "obstacle_patch_added.json"
	with new_patch_path.open("w", encoding="utf-8") as patch_file:
		json.dump(new_patch_config, patch_file, indent=2)
		patch_file.write("\n")
	return patch_cell_bounds


def prepare_resume_config(args, analyzer, checkpoint_generation_output, config_name, include_patch):
	resume_config = args.work_dir / config_name
	resume_config.mkdir()
	shutil.copy2(args.change_config / "simulation_params.json", resume_config / "simulation_params.json")
	shutil.copy2(args.base_config / "landscape_life_params.json", resume_config / "landscape_life_params.json")
	for config_directory in RESUME_CONFIG_DIRECTORIES:
		(resume_config / config_directory).mkdir(parents=True, exist_ok=True)

	patch_cell_bounds = None
	if include_patch:
		patch_cell_bounds = create_added_obstacle_patch(args.base_config, resume_config)

	analyzer.stage_checkpoint_for_resume(
		checkpoint_generation_output,
		args.checkpoint_format,
		resume_config,
	)
	return resume_config, patch_cell_bounds


def run_obstacle_patch_additions(args, analyzer):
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

	baseline_config, _ = prepare_resume_config(
		args,
		analyzer,
		checkpoint_generation_output,
		"baseline_config",
		False,
	)
	changed_config, patch_cell_bounds = prepare_resume_config(
		args,
		analyzer,
		checkpoint_generation_output,
		"changed_config",
		True,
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
	analyzer.assert_obstacle_patch_added_in_region(
		baseline_output,
		changed_output,
		*patch_cell_bounds,
	)

	for path in (checkpoint_generation_output, baseline_config, changed_config, baseline_output, changed_output):
		clear_path(path)
	print(f"[PASS] {args.checkpoint_format}: obstacle patch additions", flush=True)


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
		parser.error(f"Obstacle patch addition configuration does not exist: {args.change_config}")
	if not (args.change_config / "simulation_params.json").is_file():
		parser.error(f"Obstacle patch test simulation parameters are missing: {args.change_config}")
	if args.parallel < 1:
		parser.error("--parallel must be at least one")

	try:
		analyzer = create_output_analyzer(args.output_analyzer)
	except ValueError as error:
		print(f"Functional-test setup error: {error}", file=sys.stderr)
		return 2

	try:
		run_obstacle_patch_additions(args, analyzer)
	except (AssertionError, KeyError, OSError, ValueError, subprocess.SubprocessError) as error:
		print(
			f"[FAIL] {args.checkpoint_format}: obstacle patch additions: {error}",
			file=sys.stderr,
		)
		configurations = {
			"base_config": args.base_config,
			"obstacle_patch_additions_config": args.change_config,
			"baseline_resume_config": args.work_dir / "baseline_config",
			"changed_resume_config": args.work_dir / "changed_config",
		}
		outputs = {
			"checkpoint_generation_output": args.work_dir / "checkpoint_generation_output",
			"baseline_output": args.work_dir / "baseline_output",
			"changed_output": args.work_dir / "changed_output",
		}
		details = {
			"test": "obstacle_patch_additions",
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
				f"obstacle_patch_additions_{args.checkpoint_format}",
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
