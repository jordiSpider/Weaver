import argparse
import shutil
import subprocess
import sys
from pathlib import Path

from failure_artifacts import preserve_failure_artifacts
from output_analyzers import create_output_analyzer


CHECKPOINT_FORMATS = ("text", "binary")
TEST_PHASES = ("generate", "deserialize", "compare")
RESUME_MODES = {
	"text": "FromTextCheckpoint",
	"binary": "FromBinaryCheckpoint",
}
RESUME_CONFIG_FILES = ("simulation_params.json", "landscape_life_params.json")
RESUME_CONFIG_DIRECTORIES = (
	"resources",
	"animals",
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


def run_generation(args, analyzer):
	args.work_dir.mkdir(parents=True, exist_ok=True)
	generation_output = args.work_dir / "generation_output"
	resume_config = args.work_dir / "resume_config"
	resume_output = args.work_dir / "resume_output"
	for path in (generation_output, resume_config, resume_output):
		clear_path(path)

	run_weaver(args.executable, "FromConfig", args.config_path, generation_output, args.parallel)
	analyzer.assert_checkpoint_formats(generation_output, {args.checkpoint_format})

	resume_config.mkdir()
	for config_file in RESUME_CONFIG_FILES:
		shutil.copy2(args.config_path / config_file, resume_config / config_file)
	for config_directory in RESUME_CONFIG_DIRECTORIES:
		(resume_config / config_directory).mkdir(parents=True, exist_ok=True)
	analyzer.stage_checkpoint_for_resume(
		generation_output, args.checkpoint_format, resume_config
	)

	print(
		f"[PASS] {args.checkpoint_format}/{args.config_path.name}: generate checkpoint",
		flush=True,
	)


def run_deserialization(args):
	resume_config = args.work_dir / "resume_config"
	if not resume_config.is_dir():
		raise FileNotFoundError(
			f"Resume configuration is missing; the checkpoint generation test did not prepare {resume_config}"
		)

	resume_output = args.work_dir / "resume_output"
	clear_path(resume_output)
	run_weaver(
		args.executable,
		RESUME_MODES[args.checkpoint_format],
		resume_config,
		resume_output,
		args.parallel,
	)

	print(
		f"[PASS] {args.checkpoint_format}/{args.config_path.name}: deserialize checkpoint",
		flush=True,
	)


def run_comparison(args, analyzer):
	resume_output = args.work_dir / "resume_output"
	analyzer.assert_checkpoint_round_trip_equal(
		args.work_dir / "generation_output",
		resume_output,
		args.checkpoint_format,
	)

	cleanup_paths = [args.work_dir / "generation_output", args.work_dir / "resume_config"]
	if not args.preserve_resume_output:
		cleanup_paths.append(resume_output)
	for path in cleanup_paths:
		clear_path(path)
	print(
		f"[PASS] {args.checkpoint_format}/{args.config_path.name}: compare checkpoint state",
		flush=True,
	)


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--executable", required=True, type=Path)
	parser.add_argument("--config-path", required=True, type=Path)
	parser.add_argument("--checkpoint-format", required=True, choices=CHECKPOINT_FORMATS)
	parser.add_argument("--phase", required=True, choices=TEST_PHASES)
	parser.add_argument("--work-dir", required=True, type=Path)
	parser.add_argument("--parallel", required=True, type=int)
	parser.add_argument("--output-analyzer", default="filesystem")
	parser.add_argument("--failure-artifact-dir", type=Path)
	parser.add_argument("--preserve-resume-output", action="store_true")
	args = parser.parse_args()
	if args.failure_artifact_dir is None:
		args.failure_artifact_dir = args.work_dir.parent / "functional_failures"

	if not args.executable.is_file():
		parser.error(f"WeaverCLI executable does not exist: {args.executable}")
	if not args.config_path.is_dir():
		parser.error(f"Test configuration does not exist: {args.config_path}")
	if args.parallel < 1:
		parser.error("--parallel must be at least one")

	try:
		analyzer = create_output_analyzer(args.output_analyzer)
	except ValueError as error:
		print(f"Serialization functional-test setup error: {error}", file=sys.stderr)
		return 2

	try:
		if args.phase == "generate":
			run_generation(args, analyzer)
		elif args.phase == "deserialize":
			run_deserialization(args)
		else:
			run_comparison(args, analyzer)
	except (AssertionError, OSError, ValueError, subprocess.SubprocessError) as error:
		print(
			f"[FAIL] {args.checkpoint_format}/{args.config_path.name}: "
			f"{args.phase} checkpoint: {error}",
			file=sys.stderr,
		)
		configurations = {"source_config": args.config_path}
		if args.phase != "generate":
			configurations["resume_config"] = args.work_dir / "resume_config"
		outputs = {
			"generation_output": args.work_dir / "generation_output",
			"resume_output": args.work_dir / "resume_output",
		}
		details = {
			"phase": args.phase,
			"checkpoint_format": args.checkpoint_format,
			"executable": str(args.executable.resolve()),
			"parallel": args.parallel,
			"config_used": str(
				args.config_path if args.phase == "generate" else args.work_dir / "resume_config"
			),
		}
		stdout = None
		stderr = None
		if isinstance(error, WeaverExecutionError):
			details["command"] = error.command
			stdout = error.stdout
			stderr = error.stderr
		try:
			artifact_dir = preserve_failure_artifacts(
				args.failure_artifact_dir,
				f"serialization_{args.checkpoint_format}_{args.config_path.name}_{args.phase}",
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