import json
import os
import re
import shutil
from datetime import datetime, timezone
from pathlib import Path


def preserve_failure_artifacts(
	artifact_root,
	test_name,
	configurations,
	error,
	details,
	stdout=None,
	stderr=None,
	outputs=None,
):
	safe_test_name = re.sub(r"[^A-Za-z0-9_.-]+", "_", test_name).strip("_.") or "functional_test"
	run_id = f"{datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')}_{os.getpid()}"
	artifact_dir = artifact_root / safe_test_name / run_id
	artifact_dir.mkdir(parents=True, exist_ok=False)

	reproduction_command = details.get("command")
	config_used = details.get("config_used")
	if config_used is None and reproduction_command is not None:
		input_config_index = reproduction_command.index("--input_config") + 1
		config_used = reproduction_command[input_config_index]
	if config_used is not None:
		config_used = Path(config_used)

	saved_configurations = {}
	for name, source in configurations.items():
		source = Path(source)
		if not source.exists():
			continue
		if config_used is not None and source.resolve() == config_used.resolve():
			saved_as = "config_used"
		else:
			destination = artifact_dir / "configurations" / name
			destination.parent.mkdir(parents=True, exist_ok=True)
			if source.is_dir():
				shutil.copytree(source, destination, symlinks=True)
			else:
				shutil.copy2(source, destination)
			saved_as = str(destination.relative_to(artifact_dir))
		saved_configurations[name] = {
			"source": str(source.resolve()),
			"saved_as": saved_as,
		}

	saved_config_used = None
	if config_used is not None and config_used.exists():
		config_used_destination = artifact_dir / "config_used"
		shutil.copytree(config_used, config_used_destination, symlinks=True)
		saved_config_used = {
			"source": str(config_used.resolve()),
			"saved_as": "config_used",
		}

	saved_outputs = {}
	for name, source in (outputs or {}).items():
		source = Path(source)
		if not source.exists():
			continue
		destination = artifact_dir / "outputs" / name
		destination.parent.mkdir(parents=True, exist_ok=True)
		if source.is_dir():
			shutil.copytree(source, destination, symlinks=True)
		else:
			shutil.copy2(source, destination)
		saved_outputs[name] = {
			"source": str(source.resolve()),
			"saved_as": str(destination.relative_to(artifact_dir)),
		}

	if reproduction_command is not None:
		reproduction_command = list(reproduction_command)
		input_config_index = reproduction_command.index("--input_config") + 1
		if saved_config_used is not None:
			reproduction_command[input_config_index] = str(config_used_destination.resolve())

		debug_output = artifact_dir / "debug_output"
		debug_output.mkdir()
		output_folder_index = reproduction_command.index("--output_folder") + 1
		reproduction_command[output_folder_index] = str(debug_output.resolve())

	if stdout is not None:
		(artifact_dir / "stdout.txt").write_text(stdout, encoding="utf-8")
	if stderr is not None:
		(artifact_dir / "stderr.txt").write_text(stderr, encoding="utf-8")

	manifest = {
		"created_at_utc": datetime.now(timezone.utc).isoformat(),
		"test": test_name,
		"error": str(error),
		"details": details,
		"reproduction_command": reproduction_command,
		"config_used": saved_config_used,
		"configurations": saved_configurations,
		"outputs": saved_outputs,
		"stdout_file": "stdout.txt" if stdout is not None else None,
		"stderr_file": "stderr.txt" if stderr is not None else None,
	}
	with (artifact_dir / "failure.json").open("w", encoding="utf-8") as manifest_file:
		json.dump(manifest, manifest_file, indent=2)
		manifest_file.write("\n")

	return artifact_dir
