import argparse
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
	result = subprocess.run(
		command,
		capture_output=True,
		text=True,
	)
	if result.returncode != 0:
		raise WeaverExecutionError(command, result)


def load_population_additions(base_config, change_config):
	existing_species = set()
	for species_file in (base_config / "animals").glob("*.json"):
		with species_file.open(encoding="utf-8") as file:
			species_config = json.load(file)
		existing_species.add(species_config["animal"]["name"])

	population_changes = {}
	for addition_file in (change_config / "population_changes" / "additions").glob("*.json"):
		with addition_file.open(encoding="utf-8") as file:
			addition = json.load(file)
		species_name = addition["species"]
		if species_name not in existing_species:
			raise ValueError(
				f"Population addition '{addition_file}' targets species '{species_name}', "
				"which is not present in the checkpoint configuration"
			)
		instar_additions = addition["individualsPerInstar"]
		species_changes = population_changes.setdefault(species_name, [0] * len(instar_additions))
		if len(species_changes) != len(instar_additions):
			raise ValueError(f"Population additions for '{species_name}' have inconsistent instar counts")
		for instar, count in enumerate(instar_additions):
			species_changes[instar] += count
	return population_changes


def prepare_resume_config(base_config, change_config, resume_config, analyzer, checkpoint_output, checkpoint_format, include_changes):
	resume_config.mkdir()
	shutil.copy2(change_config / "simulation_params.json", resume_config / "simulation_params.json")
	shutil.copy2(base_config / "landscape_life_params.json", resume_config / "landscape_life_params.json")
	for config_directory in RESUME_CONFIG_DIRECTORIES:
		(resume_config / config_directory).mkdir(parents=True, exist_ok=True)
	if include_changes:
		for addition_file in (change_config / "population_changes" / "additions").glob("*.json"):
			shutil.copy2(addition_file, resume_config / "population_changes" / "additions" / addition_file.name)
	analyzer.stage_checkpoint_for_resume(checkpoint_output, checkpoint_format, resume_config)


def run_population_change(args, analyzer):
	args.work_dir.mkdir(parents=True, exist_ok=True)
	baseline_config = args.work_dir / "baseline_config"
	changed_config = args.work_dir / "changed_config"
	baseline_output = args.work_dir / "baseline_output"
	changed_output = args.work_dir / "changed_output"
	for path in (baseline_config, changed_config, baseline_output, changed_output):
		clear_path(path)

	expected_changes = load_population_additions(args.base_config, args.change_config)
	analyzer.assert_checkpoint_formats(args.checkpoint_output, {args.checkpoint_format})

	prepare_resume_config(
		args.base_config,
		args.change_config,
		baseline_config,
		analyzer,
		args.checkpoint_output,
		args.checkpoint_format,
		False,
	)
	prepare_resume_config(
		args.base_config,
		args.change_config,
		changed_config,
		analyzer,
		args.checkpoint_output,
		args.checkpoint_format,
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
	analyzer.assert_population_changes(baseline_output, changed_output, expected_changes)

	for path in (baseline_config, changed_config, baseline_output, changed_output):
		clear_path(path)
	clear_path(args.checkpoint_output)
	print(f"[PASS] {args.checkpoint_format}: population addition change", flush=True)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--executable", required=True, type=Path)
	parser.add_argument("--base-config", required=True, type=Path)
	parser.add_argument("--checkpoint-output", required=True, type=Path)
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
	if not args.checkpoint_output.is_dir():
		parser.error(f"Deserialization checkpoint output does not exist: {args.checkpoint_output}")
	if not args.change_config.is_dir():
		parser.error(f"Population change configuration does not exist: {args.change_config}")
	if args.parallel < 1:
		parser.error("--parallel must be at least one")

	try:
		analyzer = create_output_analyzer(args.output_analyzer)
	except ValueError as error:
		print(f"Functional-test setup error: {error}", file=sys.stderr)
		return 2

	try:
		run_population_change(args, analyzer)
	except (AssertionError, KeyError, OSError, ValueError, subprocess.SubprocessError) as error:
		print(
			f"[FAIL] {args.checkpoint_format}: population change: {error}",
			file=sys.stderr,
		)
		configurations = {
			"base_config": args.base_config,
			"population_change_config": args.change_config,
			"baseline_resume_config": args.work_dir / "baseline_config",
			"changed_resume_config": args.work_dir / "changed_config",
		}
		outputs = {
			"baseline_output": args.work_dir / "baseline_output",
			"changed_output": args.work_dir / "changed_output",
		}
		details = {
			"test": "population_change_addition",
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
				f"population_change_{args.checkpoint_format}",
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
